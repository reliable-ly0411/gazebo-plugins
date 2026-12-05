// SPDX-License-Identifier: Apache-2.0

#include <memory>

#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QTranslator>
#include <gz/common/Console.hh>
#include <gz/gui/Application.hh>
#include <gz/gui/Plugin.hh>
#include <gz/plugin/Register.hh>

namespace gazebo_plugins
{
class GazeboZhCn : public gz::gui::Plugin
{
  protected: void LoadConfig(const tinyxml2::XMLElement *) override
  {
    auto *application = gz::gui::App();
    // Keep the translator available after Gazebo removes the temporary card.
    if (application->findChild<QTranslator *>("GazeboZhCnTranslator",
        Qt::FindDirectChildrenOnly))
      return;

    auto translator = std::make_unique<QTranslator>(application);
    translator->setObjectName("GazeboZhCnTranslator");
    if (!translator->load(":/GazeboZhCn/gazebo_zh_CN.qm") ||
        !QCoreApplication::installTranslator(translator.get()))
    {
      gzerr << "GazeboZhCn: could not install the Chinese catalog\n";
      return;
    }

    translator.release();
    application->Engine()->retranslate();
    gzmsg << "GazeboZhCn: installed zh_CN catalog\n";
  }
};
}

GZ_ADD_PLUGIN(gazebo_plugins::GazeboZhCn, gz::gui::Plugin)
