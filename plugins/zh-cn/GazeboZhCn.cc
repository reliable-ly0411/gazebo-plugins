// SPDX-License-Identifier: Apache-2.0

#include <memory>

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QString>
#include <QTranslator>
#include <gz/common/Console.hh>
#include <gz/gui/Application.hh>
#include <gz/gui/Plugin.hh>
#include <gz/plugin/Register.hh>

namespace gazebo_plugins
{
namespace
{
void installOptionalQtCatalog(QCoreApplication *_application,
                              const QString &_catalogName,
                              const QString &_translationsDir)
{
  const QString objectName = QStringLiteral("GazeboZhCnQt_") + _catalogName;
  if (_application->findChild<QTranslator *>(objectName,
      Qt::FindDirectChildrenOnly))
    return;

  auto translator = std::make_unique<QTranslator>(_application);
  translator->setObjectName(objectName);
  if (!translator->load(_catalogName, _translationsDir) ||
      !QCoreApplication::installTranslator(translator.get()))
  {
    gzdbg << "GazeboZhCn: optional Qt catalog not loaded: "
          << _catalogName.toStdString() << "\n";
    return;
  }

  translator.release();
  gzdbg << "GazeboZhCn: installed optional Qt catalog "
        << _catalogName.toStdString() << "\n";
}
}

class GazeboZhCn : public gz::gui::Plugin
{
  protected: void LoadConfig(const tinyxml2::XMLElement *) override
  {
    auto *application = gz::gui::App();
    // Keep the translator available after Gazebo removes the temporary card.
    if (application->findChild<QTranslator *>("GazeboZhCnTranslator",
        Qt::FindDirectChildrenOnly))
      return;

    const QString translationsDir =
        QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (!translationsDir.isEmpty())
    {
      // Install Qt catalogs first so our plugin catalog takes precedence in
      // Qt's LIFO translator lookup order.
      installOptionalQtCatalog(application, QStringLiteral("qtbase_zh_CN"),
                               translationsDir);
      installOptionalQtCatalog(application,
                               QStringLiteral("qtdeclarative_zh_CN"),
                               translationsDir);
    }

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
