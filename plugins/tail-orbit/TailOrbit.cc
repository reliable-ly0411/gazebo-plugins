// SPDX-License-Identifier: Apache-2.0

#include "TailOrbit.hh"

#include <algorithm>
#include <cmath>
#include <regex>
#include <QGuiApplication>
#include <QMetaObject>
#include <QPointer>
#include <gz/gui/Application.hh>
#include <gz/gui/GuiEvents.hh>
#include <gz/gui/MainWindow.hh>
#include <gz/msgs/cameratrack.pb.h>
#include <gz/rendering/Node.hh>
#include <gz/rendering/RenderingIface.hh>
#include <gz/rendering/Scene.hh>

namespace
{
QPointer<TailOrbit> orbit;
}

TailOrbit::TailOrbit(QObject *window)
    : QObject(window),
      publisher(this->node.Advertise<gz::msgs::CameraTrack>("/gui/track"))
{
  this->node.Subscribe("/gui/currently_tracked", &TailOrbit::OnTrackStatus, this);
  window->installEventFilter(this);
}

void TailOrbit::Initialize()
{
  if (orbit)
    return;

  if (auto *window = gz::gui::App()->findChild<gz::gui::MainWindow *>())
    orbit = new TailOrbit(window);
}

void TailOrbit::Start(const QString &target)
{
  if (target.isEmpty())
    return;

  TailOrbit::Initialize();
  if (!orbit)
    return;

  std::lock_guard<std::mutex> lock(orbit->mutex);
  orbit->Deactivate();
  orbit->Activate(target.toStdString());
}

void TailOrbit::Stop()
{
  if (!orbit)
    return;

  std::lock_guard<std::mutex> lock(orbit->mutex);
  orbit->Deactivate();
}

void TailOrbit::Activate(const std::string &target)
{
  this->target = target;
  this->yaw = 0.0;
  this->pitch = std::atan2(1.5, 4.0);
  this->radius = std::hypot(4.0, 1.5);
  this->PublishOffset();
}

void TailOrbit::Deactivate()
{
  this->startupPending = false;
  this->awaitingLegacyFollow = false;
  this->target.clear();
}

void TailOrbit::FindStartupTarget()
{
  const auto now = std::chrono::steady_clock::now();
  if (!this->startupPending || now < this->nextStartupScan)
    return;

  this->nextStartupScan = now + std::chrono::milliseconds(250);
  if (!this->publisher.HasConnections())
    return;

  const auto scene = gz::rendering::sceneFromFirstRenderEngine();
  if (!scene)
    return;

  // PX4 names spawned models <airframe>_<instance>.
  static const std::regex advancedPlane{"advanced_plane_[0-9]+"};
  const auto count = scene->NodeCount();
  for (unsigned int index = 0; index < count; ++index)
  {
    const auto node = scene->NodeByIndex(index);
    if (node && std::regex_match(node->Name(), advancedPlane))
    {
      this->startupPending = false;
      this->awaitingLegacyFollow = true;
      this->Activate(node->Name());
      return;
    }
  }
}

void TailOrbit::OnTrackStatus(const gz::msgs::CameraTrack &message)
{
  // PX4 v1.18 can publish its legacy startup offset after the model appears.
  // Reapply the current orbit after the stock tracker has accepted that offset.
  const auto &offset = message.follow_offset();
  if (message.track_mode() != gz::msgs::CameraTrack::FOLLOW ||
      offset.x() != -2.0 || offset.y() != -2.0 || offset.z() != 2.0 ||
      message.follow_pgain() != 1.0)
    return;

  QMetaObject::invokeMethod(this, [this, name = message.follow_target().name()]
  {
    std::lock_guard<std::mutex> lock(this->mutex);
    if (this->awaitingLegacyFollow && this->target == name)
    {
      this->awaitingLegacyFollow = false;
      this->PublishOffset();
    }
  }, Qt::QueuedConnection);
}

void TailOrbit::PublishOffset()
{
  gz::msgs::CameraTrack message;
  message.set_track_mode(gz::msgs::CameraTrack::FOLLOW);
  message.mutable_follow_target()->set_name(this->target);
  auto *offset = message.mutable_follow_offset();
  const double horizontal = this->radius * std::cos(this->pitch);
  offset->set_x(-horizontal * std::cos(this->yaw));
  offset->set_y(horizontal * std::sin(this->yaw));
  offset->set_z(this->radius * std::sin(this->pitch));
  message.set_follow_pgain(1.0);
  message.set_track_pgain(1.0);
  this->publisher.Publish(message);
}

bool TailOrbit::eventFilter(QObject *object, QEvent *event)
{
  namespace events = gz::gui::events;
  using gz::common::MouseEvent;
  std::lock_guard<std::mutex> lock(this->mutex);
  if (event->type() == events::Render::kType)
  {
    this->FindStartupTarget();
    return false;
  }
  if (event->type() == events::KeyReleaseOnScene::kType &&
      static_cast<events::KeyReleaseOnScene *>(event)->Key().Key() == Qt::Key_Escape)
  {
    this->Deactivate();  // The stock camera tracker also sees Esc.
    return false;
  }
  if (this->target.empty())
    return false;

  if (event->type() == events::MousePressOnScene::kType)
  {
    this->lastPointer = static_cast<events::MousePressOnScene *>(event)->Mouse().Pos();
  }
  else if (event->type() == events::DragOnScene::kType)
  {
    const auto mouse = static_cast<events::DragOnScene *>(event)->Mouse();
    const auto delta = mouse.Pos() - this->lastPointer;
    this->lastPointer = mouse.Pos();

    if ((mouse.Buttons() & MouseEvent::MIDDLE) ||
        ((mouse.Buttons() & MouseEvent::LEFT) &&
         QGuiApplication::queryKeyboardModifiers().testFlag(Qt::ShiftModifier)))
    {
      this->yaw = std::remainder(this->yaw + delta.X() * 0.009, 2.0 * std::acos(-1.0));
      this->pitch = std::clamp(this->pitch + delta.Y() * 0.009, -1.45, 1.45);
      this->PublishOffset();
      return true;
    }
    if (mouse.Buttons() & MouseEvent::RIGHT)
    {
      this->radius = std::clamp(this->radius * std::exp(delta.Y() * 0.008), 1.5, 40.0);
      this->PublishOffset();
      return true;
    }
  }
  else if (event->type() == events::ScrollOnScene::kType)
  {
    const auto scroll = static_cast<events::ScrollOnScene *>(event)->Mouse().Scroll();
    this->radius = std::clamp(this->radius * std::exp(scroll.Y() * 0.12), 1.5, 40.0);
    this->PublishOffset();
    return true;
  }
  return QObject::eventFilter(object, event);
}
