// SPDX-License-Identifier: Apache-2.0

#ifndef JETTY_TAIL_ORBIT_HH_
#define JETTY_TAIL_ORBIT_HH_

#include <chrono>
#include <mutex>
#include <QObject>
#include <QString>
#include <gz/math/Vector2.hh>
#include <gz/transport/Node.hh>

namespace gz::msgs
{
class CameraTrack;
}

// Adjust the stock camera tracker's target-relative offset in response to
// camera gestures. Both the entity tree and the 3D view share this controller.
class TailOrbit : public QObject
{
  public: static void Initialize();
  public: static void Start(const QString &target);
  public: static void Stop();

  private: explicit TailOrbit(QObject *window);
  private: bool eventFilter(QObject *object, QEvent *event) override;
  private: void FindStartupTarget();
  private: void OnTrackStatus(const gz::msgs::CameraTrack &message);
  private: void Activate(const std::string &target);
  private: void Deactivate();
  private: void PublishOffset();

  // Camera gestures and scene queries run on the rendering thread. Menu
  // selections run on the Qt thread.
  private: std::mutex mutex;
  private: bool startupPending{true};
  private: bool awaitingLegacyFollow{false};
  private: std::chrono::steady_clock::time_point nextStartupScan{};
  private: std::string target;
  private: gz::math::Vector2i lastPointer;
  private: double yaw{0.0};
  private: double pitch{0.0};
  private: double radius{0.0};
  private: gz::transport::Node node;
  private: gz::transport::Node::Publisher publisher;
};

#endif
