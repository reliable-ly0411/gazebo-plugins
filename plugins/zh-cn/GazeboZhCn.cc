// SPDX-License-Identifier: Apache-2.0

#include <cstring>
#include <memory>

#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibraryInfo>
#include <QMetaMethod>
#include <QMetaObject>
#include <QMetaProperty>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QTranslator>
#include <QVariant>
#include <QWindow>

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

bool classNameMatches(const QMetaObject *_meta, const char *_name)
{
  for (const QMetaObject *m = _meta; m != nullptr; m = m->superClass())
  {
    if (std::strcmp(m->className(), _name) == 0)
      return true;
  }
  return false;
}

bool classNameStartsWith(const QObject *_obj, const char *_prefix)
{
  if (!_obj || !_obj->metaObject())
    return false;
  const char *name = _obj->metaObject()->className();
  return std::strncmp(name, _prefix, std::strlen(_prefix)) == 0;
}

bool isEditableTextControl(const QObject *_obj)
{
  const QMetaObject *meta = _obj->metaObject();
  return classNameMatches(meta, "QQuickTextInput") ||
         classNameMatches(meta, "QQuickTextEdit") ||
         classNameMatches(meta, "QQuickTextField") ||
         classNameMatches(meta, "QQuickTextArea") ||
         classNameMatches(meta, "QQuickSpinBox") ||
         classNameMatches(meta, "QQuickComboBox");
}

bool isSafeShortControl(const QObject *_obj)
{
  const QMetaObject *meta = _obj->metaObject();
  return classNameMatches(meta, "QQuickAbstractButton") ||
         classNameMatches(meta, "QQuickMenuItem") ||
         classNameMatches(meta, "QQuickAction") ||
         classNameMatches(meta, "QQuickToolTip") ||
         classNameMatches(meta, "QQuickPopup") ||
         classNameMatches(meta, "QQuickAbstractDialog") ||
         classNameMatches(meta, "QQuickGroupBox") ||
         classNameMatches(meta, "QWindow");
}

bool isInsideEntityTreeDataRow(const QObject *_obj)
{
  // Avoid translating user-defined entity/model/link names in EntityTree rows,
  // while still allowing MenuItem/ToolTip/header text inside EntityTree.
  if (isSafeShortControl(_obj))
    return false;

  bool insideEntityTree = false;
  const QObject *cur = _obj;
  for (int depth = 0; depth < 16 && cur != nullptr; ++depth)
  {
    if (classNameStartsWith(cur, "EntityTree_QMLTYPE"))
    {
      insideEntityTree = true;
      break;
    }
    const auto *item = qobject_cast<const QQuickItem *>(cur);
    cur = (item && item->parentItem()) ? static_cast<const QObject *>(item->parentItem())
                                       : cur->parent();
  }
  return insideEntityTree;
}
}  // namespace

class RuntimeUiTranslator : public QObject
{
  public: explicit RuntimeUiTranslator(QObject *_parent = nullptr)
    : QObject(_parent)
  {
    this->setObjectName(QStringLiteral("GazeboZhCnRuntimeTranslator"));
    this->loadDictionary();

    this->debounceTimer = new QTimer(this);
    this->debounceTimer->setSingleShot(true);
    this->debounceTimer->setInterval(30);
    QObject::connect(this->debounceTimer, &QTimer::timeout, this,
                     [this]() { this->sweepAll(); });

    this->periodicTimer = new QTimer(this);
    this->periodicTimer->setInterval(450);
    QObject::connect(this->periodicTimer, &QTimer::timeout, this,
                     [this]() { this->sweepAll(); });
    this->periodicTimer->start();
  }

  public: bool loaded() const
  {
    return !this->exactMap.isEmpty() || !this->controlMap.isEmpty();
  }

  public: int entryCount() const
  {
    return this->exactMap.size() + this->controlMap.size();
  }

  public: void scheduleSweep()
  {
    if (!this->debounceTimer->isActive())
      this->debounceTimer->start();
  }

  protected: bool eventFilter(QObject *_watched, QEvent *_event) override
  {
    switch (_event->type())
    {
      case QEvent::Show:
      case QEvent::Polish:
      case QEvent::ChildAdded:
      case QEvent::HoverEnter:
      {
        if (_event->type() == QEvent::Show &&
            classNameMatches(_watched->metaObject(), "QQuickToolTip"))
        {
          this->translateObject(_watched);
        }
        if (qobject_cast<QWindow *>(_watched) ||
            qobject_cast<QQuickItem *>(_watched) ||
            classNameMatches(_watched->metaObject(), "QQuickPopup"))
        {
          this->scheduleSweep();
        }
        break;
      }
      default:
        break;
    }
    return QObject::eventFilter(_watched, _event);
  }

  private: void loadDictionary()
  {
    QFile file(QStringLiteral(":/GazeboZhCn/ui_strings_zh_CN.json"));
    if (!file.open(QIODevice::ReadOnly))
    {
      gzerr << "GazeboZhCn: could not open runtime UI dictionary\n";
      return;
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
    {
      gzerr << "GazeboZhCn: failed to parse runtime UI dictionary: "
            << err.errorString().toStdString() << "\n";
      return;
    }
    const QJsonObject root = doc.object();
    const QJsonObject exactObj = root.value(QStringLiteral("exact")).toObject();
    for (auto it = exactObj.constBegin(); it != exactObj.constEnd(); ++it)
    {
      if (it.value().isString())
        this->exactMap.insert(it.key(), it.value().toString());
    }
    const QJsonObject ctrlObj =
        root.value(QStringLiteral("controls_only")).toObject();
    for (auto it = ctrlObj.constBegin(); it != ctrlObj.constEnd(); ++it)
    {
      if (it.value().isString())
        this->controlMap.insert(it.key(), it.value().toString());
    }
  }

  private: QString lookupString(const QString &_text, bool _allowShortControl) const
  {
    if (_text.isEmpty())
      return {};

    auto exactIt = this->exactMap.constFind(_text);
    if (exactIt != this->exactMap.constEnd())
      return exactIt.value();

    if (_allowShortControl)
    {
      auto ctrlIt = this->controlMap.constFind(_text);
      if (ctrlIt != this->controlMap.constEnd())
        return ctrlIt.value();
    }

    // Dynamic hardcoded templates in upstream Gazebo Jetty QML.
    static const QRegularExpression kEntityRe(QStringLiteral("^Entity (\\d+)$"));
    if (auto m = kEntityRe.match(_text); m.hasMatch())
      return QStringLiteral("实体 ") + m.captured(1);

    static const QRegularExpression kTapeRe(QStringLiteral("^ Distance \\(m\\): (.*)$"));
    if (auto m = kTapeRe.match(_text); m.hasMatch())
      return QStringLiteral(" 距离 (m)：") + m.captured(1);

    static const QRegularExpression kPlotRe(QStringLiteral("^Plot (\\d+)$"));
    if (auto m = kPlotRe.match(_text); m.hasMatch())
      return QStringLiteral("图表 ") + m.captured(1);

    static const QString kScreenshotPrefix =
        QStringLiteral("Change directory\nCurrent:");
    if (_text.startsWith(kScreenshotPrefix))
      return QStringLiteral("更改目录\n当前：") + _text.mid(kScreenshotPrefix.size());

    static const QString kLatPrefix = QStringLiteral("<b>Latitude: </b>");
    if (_text.startsWith(kLatPrefix))
      return QStringLiteral("<b>纬度：</b>") + _text.mid(kLatPrefix.size());

    static const QString kLonPrefix = QStringLiteral("<b>Longitude: </b>");
    if (_text.startsWith(kLonPrefix))
      return QStringLiteral("<b>经度：</b>") + _text.mid(kLonPrefix.size());

    static const QString kSettingsSuffix = QStringLiteral(" settings");
    if (_text.endsWith(kSettingsSuffix))
    {
      const QString base = _text.left(_text.size() - kSettingsSuffix.size());
      auto baseIt = this->exactMap.constFind(base);
      if (baseIt != this->exactMap.constEnd())
        return baseIt.value() + QStringLiteral(" 设置");
      return base + QStringLiteral(" 设置");
    }

    return {};
  }

  private: void tryTranslateProperty(QObject *_obj,
                                     const char *_propName,
                                     bool _allowShortControl)
  {
    const QMetaObject *meta = _obj->metaObject();
    const int idx = meta->indexOfProperty(_propName);
    if (idx < 0)
      return;
    const QMetaProperty prop = meta->property(idx);
    if (!prop.isReadable() || !prop.isWritable() ||
        prop.metaType().id() != QMetaType::QString)
      return;

    const QString current = prop.read(_obj).toString();
    const QString translated = this->lookupString(current, _allowShortControl);
    if (!translated.isEmpty() && translated != current)
    {
      prop.write(_obj, translated);
      ++this->translatedCount;
    }
  }

  private: void translateObject(QObject *_obj)
  {
    if (!_obj || this->inGuard)
      return;

    const QMetaObject *meta = _obj->metaObject();
    if (!meta)
      return;

    // Never touch QQuickToolTipAttached properties on buttons so declarative
    // QML bindings (e.g. checked ? "Unlock" : "Lock") remain intact; instead
    // translate on the shared QQuickToolTip popup right when it updates.
    if (std::strcmp(meta->className(), "QQuickToolTipAttached") == 0)
      return;

    this->inGuard = true;

    const bool editable = isEditableTextControl(_obj);
    const bool inEntityRow = isInsideEntityTreeDataRow(_obj);
    const bool allowShort =
        isSafeShortControl(_obj) ||
        (!inEntityRow &&
         (classNameMatches(meta, "QQuickText") ||
          classNameMatches(meta, "QQuickLabel")));

    if (!editable)
    {
      if (!inEntityRow)
      {
        this->tryTranslateProperty(_obj, "text", allowShort);
      }
      else
      {
        // Inside EntityTree data rows, only translate unambiguous exact strings
        // such as the "Entity Tree" header, never short shape names.
        this->tryTranslateProperty(_obj, "text", false);
      }
    }

    this->tryTranslateProperty(_obj, "placeholderText", true);
    this->tryTranslateProperty(_obj, "title", true);

    this->inGuard = false;

    this->hookObjectSignals(_obj);
  }

  private: void hookObjectSignals(QObject *_obj)
  {
    if (_obj->property("_gzZhCnHooked").toBool())
      return;

    const QMetaObject *meta = _obj->metaObject();
    const bool isTooltip = classNameMatches(meta, "QQuickToolTip");
    const bool isDelegate = classNameMatches(meta, "QQuickItemDelegate") ||
                            classNameMatches(meta, "QQuickMenuItem") ||
                            classNameMatches(meta, "QQuickText") ||
                            classNameMatches(meta, "QQuickLabel");
    const bool hasTitle = meta->indexOfSignal("titleChanged()") >= 0;
    const bool hasText = meta->indexOfSignal("textChanged()") >= 0 ||
                         meta->indexOfSignal("textChanged(QString)") >= 0;

    if (!isTooltip && !isDelegate && !hasTitle)
      return;

    _obj->setProperty("_gzZhCnHooked", true);

    if (hasText && !isEditableTextControl(_obj))
    {
      if (meta->indexOfSignal("textChanged()") >= 0)
      {
        QObject::connect(_obj, SIGNAL(textChanged()),
                         this, SLOT(onWatchedChanged()));
      }
      else if (meta->indexOfSignal("textChanged(QString)") >= 0)
      {
        QObject::connect(_obj, SIGNAL(textChanged(QString)),
                         this, SLOT(onWatchedChanged()));
      }
    }
    if (isTooltip && meta->indexOfSignal("visibleChanged()") >= 0)
    {
      QObject::connect(_obj, SIGNAL(visibleChanged()),
                       this, SLOT(onWatchedChanged()));
    }
    if (hasTitle)
    {
      QObject::connect(_obj, SIGNAL(titleChanged()),
                       this, SLOT(onWatchedChanged()));
    }
  }

  private: void walkObject(QObject *_obj, QSet<const QObject *> &_visited)
  {
    if (!_obj || _visited.contains(_obj))
      return;
    _visited.insert(_obj);

    this->translateObject(_obj);

    if (const auto *quickWindow = qobject_cast<const QQuickWindow *>(_obj))
    {
      if (auto *content = quickWindow->contentItem())
        this->walkObject(content, _visited);
    }

    if (const auto *item = qobject_cast<const QQuickItem *>(_obj))
    {
      const auto childItems = item->childItems();
      for (QQuickItem *child : childItems)
        this->walkObject(child, _visited);
    }

    for (const char *subProp : {"contentItem", "popupItem", "header", "footer"})
    {
      const QMetaObject *meta = _obj->metaObject();
      const int idx = meta->indexOfProperty(subProp);
      if (idx >= 0)
      {
        if (QObject *sub = meta->property(idx).read(_obj).value<QObject *>())
          this->walkObject(sub, _visited);
      }
    }

    const auto children = _obj->children();
    for (QObject *child : children)
      this->walkObject(child, _visited);
  }

  public: void sweepAll()
  {
    if (!this->loaded())
      return;

    QSet<const QObject *> visited;
    visited.reserve(512);

    const auto windows = QGuiApplication::allWindows();
    for (QWindow *win : windows)
      this->walkObject(win, visited);

    if (auto *app = gz::gui::App())
    {
      if (auto *engine = app->Engine())
      {
        const auto roots = engine->rootObjects();
        for (QObject *root : roots)
          this->walkObject(root, visited);
      }
    }
    if (this->translatedCount > this->lastLoggedCount)
    {
      gzdbg << "GazeboZhCn: runtime UI translations applied: "
            << this->translatedCount << "\n";
      this->lastLoggedCount = this->translatedCount;
    }
  }

  private Q_SLOTS: void onWatchedChanged()
  {
    if (QObject *src = this->sender())
      this->translateObject(src);
  }

  private:
    Q_OBJECT
    QHash<QString, QString> exactMap;
    QHash<QString, QString> controlMap;
    QTimer *debounceTimer{nullptr};
    QTimer *periodicTimer{nullptr};
    bool inGuard{false};
    int translatedCount{0};
    int lastLoggedCount{0};
};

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

    if (!application->findChild<RuntimeUiTranslator *>(
            QStringLiteral("GazeboZhCnRuntimeTranslator"),
            Qt::FindDirectChildrenOnly))
    {
      auto *runtimeTranslator = new RuntimeUiTranslator(application);
      if (runtimeTranslator->loaded())
      {
        application->installEventFilter(runtimeTranslator);
        runtimeTranslator->scheduleSweep();
        gzmsg << "GazeboZhCn: enabled runtime UI translator ("
              << runtimeTranslator->entryCount() << " entries)\n";
      }
    }
  }
};
}

#include "GazeboZhCn.moc"

GZ_ADD_PLUGIN(gazebo_plugins::GazeboZhCn, gz::gui::Plugin)
