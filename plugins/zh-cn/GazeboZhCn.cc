// SPDX-License-Identifier: Apache-2.0

#include <cstdlib>
#include <cstring>
#include <memory>

#include <QChildEvent>
#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibraryInfo>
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

bool isInternalMirrorLabel(const QMetaObject *_meta)
{
  // QQuickIconLabel, QQuickMnemonicLabel, and QQuickPopupItem mirror their
  // parent control's text/title; writing them directly causes redundant churn.
  const char *name = _meta->className();
  return std::strcmp(name, "QQuickIconLabel") == 0 ||
         std::strcmp(name, "QQuickMnemonicLabel") == 0 ||
         std::strcmp(name, "QQuickPopupItem") == 0;
}

bool isEditableTextControl(const QMetaObject *_meta)
{
  return classNameMatches(_meta, "QQuickTextInput") ||
         classNameMatches(_meta, "QQuickTextEdit") ||
         classNameMatches(_meta, "QQuickTextField") ||
         classNameMatches(_meta, "QQuickTextArea") ||
         classNameMatches(_meta, "QQuickSpinBox") ||
         classNameMatches(_meta, "QQuickComboBox");
}

bool isSafeShortControl(const QMetaObject *_meta)
{
  return classNameMatches(_meta, "QQuickAbstractButton") ||
         classNameMatches(_meta, "QQuickMenuItem") ||
         classNameMatches(_meta, "QQuickAction") ||
         classNameMatches(_meta, "QQuickToolTip") ||
         classNameMatches(_meta, "QQuickToolTipAttached") ||
         classNameMatches(_meta, "QQuickPopup") ||
         classNameMatches(_meta, "QQuickAbstractDialog") ||
         classNameMatches(_meta, "QQuickGroupBox") ||
         classNameMatches(_meta, "QWindow");
}

bool isInsideEntityTreeDataRow(const QObject *_obj, const QMetaObject *_meta)
{
  if (isSafeShortControl(_meta))
    return false;

  const QObject *cur = _obj;
  for (int depth = 0; depth < 16 && cur != nullptr; ++depth)
  {
    if (cur->metaObject() &&
        (classNameMatches(cur->metaObject(), "QQuickPopup") ||
         classNameMatches(cur->metaObject(), "QQuickMenu")))
    {
      return false;
    }
    if (classNameStartsWith(cur, "EntityTree_QMLTYPE"))
      return true;

    const auto *item = qobject_cast<const QQuickItem *>(cur);
    cur = (item && item->parentItem())
              ? static_cast<const QObject *>(item->parentItem())
              : cur->parent();
  }
  return false;
}

bool isDynamicToggleTooltip(const QString &_text)
{
  static const QSet<QString> kDynamicTooltips = {
    QStringLiteral("Run the simulation"),
    QStringLiteral("Pause the simulation"),
    QStringLiteral("Lock entity"),
    QStringLiteral("Unlock entity"),
    QStringLiteral("Pause updates"),
    QStringLiteral("Resume updates"),
    QStringLiteral("Stop echoing"),
    QStringLiteral("Start echoing"),
    QStringLiteral("Stop publishing"),
    QStringLiteral("Start publishing"),
    QStringLiteral("Record Video"),
    QStringLiteral("End Video and Save"),
    QStringLiteral("Unlock model selection"),
    QStringLiteral("Unlock target selection"),
  };
  return kDynamicTooltips.contains(_text.trimmed());
}

bool hasAsciiLetters(const QString &_text)
{
  for (QChar c : _text)
  {
    if ((c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ||
        (c >= QLatin1Char('a') && c <= QLatin1Char('z')))
      return true;
  }
  return false;
}
}  // namespace

class RuntimeUiTranslator : public QObject
{
  public: explicit RuntimeUiTranslator(QObject *_parent = nullptr)
    : QObject(_parent)
  {
    this->setObjectName(QStringLiteral("GazeboZhCnRuntimeTranslator"));
    const char *auditEnv = std::getenv("GAZEBO_ZH_AUDIT");
    this->auditMode = (auditEnv != nullptr && std::strcmp(auditEnv, "1") == 0);
    this->loadDictionary();

    this->debounceTimer = new QTimer(this);
    this->debounceTimer->setSingleShot(true);
    this->debounceTimer->setInterval(120);
    QObject::connect(this->debounceTimer, &QTimer::timeout, this,
                     [this]() { this->sweepAll(); });

    // One-shot delayed sweep to catch asynchronously loaded startup plugins
    // without running a continuous polling loop.
    QTimer::singleShot(800, this, [this]() { this->sweepAll(); });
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
    if (this->inGuard)
      return QObject::eventFilter(_watched, _event);

    const QEvent::Type type = _event->type();
    if (type == QEvent::Show)
    {
      if (qobject_cast<QWindow *>(_watched) ||
          classNameMatches(_watched->metaObject(), "QQuickPopup"))
      {
        this->scheduleSweep();
      }
    }
    else if (type == QEvent::ChildAdded)
    {
      const auto *ce = static_cast<const QChildEvent *>(_event);
      QObject *child = ce->child();
      if (child && !this->hookedObjects.contains(child) &&
          (qobject_cast<QQuickItem *>(child) ||
           classNameMatches(child->metaObject(), "QQuickPopup")))
      {
        this->scheduleSweep();
      }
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

  private: QString lookupCore(const QString &_text, bool _allowShortControl) const
  {
    auto exactIt = this->exactMap.constFind(_text);
    if (exactIt != this->exactMap.constEnd())
      return exactIt.value();

    if (_allowShortControl)
    {
      auto ctrlIt = this->controlMap.constFind(_text);
      if (ctrlIt != this->controlMap.constEnd())
        return ctrlIt.value();
    }

    static const QRegularExpression kEntityRe(QStringLiteral("^Entity (\\d+)$"));
    if (auto m = kEntityRe.match(_text); m.hasMatch())
      return QStringLiteral("实体 ") + m.captured(1);

    static const QRegularExpression kEntityIdRe(QStringLiteral("^Entity Id: (.*)$"));
    if (auto m = kEntityIdRe.match(_text); m.hasMatch())
      return QStringLiteral("实体 ID：") + m.captured(1);

    static const QRegularExpression kTapeRe(QStringLiteral("^Distance \\(m\\): (.*)$"));
    if (auto m = kTapeRe.match(_text); m.hasMatch())
      return QStringLiteral("距离 (m)：") + m.captured(1);

    static const QRegularExpression kPlotRe(QStringLiteral("^Plot (\\d+)$"));
    if (auto m = kPlotRe.match(_text); m.hasMatch())
      return QStringLiteral("图表 ") + m.captured(1);

    static const QRegularExpression kEntityPrefixRe(QStringLiteral("^entity: (.*)$"));
    if (auto m = kEntityPrefixRe.match(_text); m.hasMatch())
      return QStringLiteral("实体：") + m.captured(1);

    static const QRegularExpression kTypePrefixRe(QStringLiteral("^Type: (.*)$"));
    if (auto m = kTypePrefixRe.match(_text); m.hasMatch())
      return QStringLiteral("类型：") + m.captured(1);

    if (_text.contains(QStringLiteral("Type name: ")) ||
        _text.contains(QStringLiteral("Type Id: ")))
    {
      QString out = _text;
      out.replace(QStringLiteral("Type name: "), QStringLiteral("类型名称："));
      out.replace(QStringLiteral("Type Id: "), QStringLiteral("类型 ID："));
      return out;
    }

    static const QRegularExpression kOwnerPrefixRe(QStringLiteral("^Owner: (.*)$"));
    if (auto m = kOwnerPrefixRe.match(_text); m.hasMatch())
      return QStringLiteral("作者：") + m.captured(1);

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

    static const QString kServicePrefix = QStringLiteral("<b>Service</b>: /");
    if (_text.startsWith(kServicePrefix))
    {
      QString out = _text;
      out.replace(QStringLiteral("<b>Service</b>: /"), QStringLiteral("<b>服务</b>：/"));
      out.replace(QStringLiteral("<br><b>Pose topic</b>: /"),
                  QStringLiteral("<br><b>位姿话题</b>：/"));
      return out;
    }

    static const QString kServicesProvided = QStringLiteral("Services provided:<br>");
    if (_text.startsWith(kServicesProvided))
    {
      QString out = _text;
      out.replace(QStringLiteral("Services provided:<br>"),
                  QStringLiteral("提供的服务：<br>"));
      out.replace(QStringLiteral("Topics provided:<br>"),
                  QStringLiteral("提供的话题：<br>"));
      out.replace(QStringLiteral("Topics subscribed:<br>"),
                  QStringLiteral("订阅的话题：<br>"));
      return out;
    }

    if (_text.contains(QStringLiteral("Gazebo Sim, version ")))
    {
      QString out = _text;
      out.replace(QStringLiteral("Gazebo Sim, version "),
                  QStringLiteral("Gazebo Sim，版本 "));
      return out;
    }

    static const QString kTeleopKeysPrefix = QStringLiteral("Hold keys:</br><ul>");
    if (_text.startsWith(kTeleopKeysPrefix))
    {
      QString out = _text;
      out.replace(QStringLiteral("Hold keys:</br><ul>"),
                  QStringLiteral("按住按键：</br><ul>"));
      out.replace(QStringLiteral(": Forward</li>"), QStringLiteral("：前进</li>"));
      out.replace(QStringLiteral(": Backward</li>"), QStringLiteral("：后退</li>"));
      out.replace(QStringLiteral(": Back</li>"), QStringLiteral("：后退</li>"));
      out.replace(QStringLiteral(": Left</li>"), QStringLiteral("：左转</li>"));
      out.replace(QStringLiteral(": Right</li>"), QStringLiteral("：右转</li>"));
      out.replace(QStringLiteral(": Up</li>"), QStringLiteral("：上升</li>"));
      out.replace(QStringLiteral(": Down</li>"), QStringLiteral("：下降</li>"));
      return out;
    }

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

  private: QString lookupString(const QString &_text, bool _allowShortControl) const
  {
    if (_text.isEmpty())
      return {};

    QString direct = this->lookupCore(_text, _allowShortControl);
    if (!direct.isEmpty())
      return direct;

    int leadLen = 0;
    while (leadLen < _text.size() && _text.at(leadLen) == QLatin1Char(' '))
      ++leadLen;
    int trailLen = 0;
    while (trailLen < (_text.size() - leadLen) &&
           _text.at(_text.size() - 1 - trailLen) == QLatin1Char(' '))
      ++trailLen;

    if (leadLen > 0 || trailLen > 0)
    {
      const QString core = _text.mid(leadLen, _text.size() - leadLen - trailLen);
      QString coreTrans = this->lookupCore(core, _allowShortControl);
      if (!coreTrans.isEmpty())
        return _text.left(leadLen) + coreTrans + _text.right(trailLen);
    }

    return {};
  }

  private: void tryTranslateProperty(QObject *_obj,
                                     const QMetaObject *_meta,
                                     const char *_propName,
                                     bool _allowShortControl)
  {
    const int idx = _meta->indexOfProperty(_propName);
    if (idx < 0)
      return;
    const QMetaProperty prop = _meta->property(idx);
    if (!prop.isReadable() || !prop.isWritable() ||
        prop.metaType().id() != QMetaType::QString)
      return;

    const QString current = prop.read(_obj).toString();
    if (current.isEmpty())
      return;

    const QString translated = this->lookupString(current, _allowShortControl);
    if (!translated.isEmpty() && translated != current)
    {
      prop.write(_obj, translated);
      ++this->translatedCount;
    }
    else if (this->auditMode && hasAsciiLetters(current))
    {
      const QString key =
          QString::fromLatin1(_meta->className()) + QLatin1Char(':') +
          QString::fromLatin1(_propName) + QLatin1Char('=') + current;
      if (!this->auditedStrings.contains(key))
      {
        this->auditedStrings.insert(key);
        gzdbg << "GazeboZhCn[AUDIT] " << key.toStdString() << "\n";
      }
    }
  }

  private: void registerHooked(QObject *_obj)
  {
    this->hookedObjects.insert(_obj);
    QObject::connect(_obj, &QObject::destroyed, this,
                     [this](QObject *_dead) { this->hookedObjects.remove(_dead); });
  }

  private: void handleToolTipAttached(QObject *_attached, bool _onVisibleEvent)
  {
    if (!_attached)
      return;

    const QMetaObject *meta = _attached->metaObject();

    // Only access the lazy `toolTip` popup property when the tooltip actually
    // becomes visible (avoid eagerly instantiating popups during startup).
    if (_onVisibleEvent && _attached->property("visible").toBool())
    {
      const int ttIdx = meta->indexOfProperty("toolTip");
      if (ttIdx >= 0)
      {
        if (QObject *popup =
                meta->property(ttIdx).read(_attached).value<QObject *>())
        {
          this->translateObject(popup);
        }
      }
    }

    const int textIdx = meta->indexOfProperty("text");
    if (textIdx >= 0)
    {
      const QMetaProperty prop = meta->property(textIdx);
      if (prop.isReadable() && prop.isWritable() &&
          prop.metaType().id() == QMetaType::QString)
      {
        const QString current = prop.read(_attached).toString();
        if (!current.isEmpty() && !isDynamicToggleTooltip(current))
        {
          const QString translated = this->lookupString(current, true);
          if (!translated.isEmpty() && translated != current)
          {
            prop.write(_attached, translated);
            ++this->translatedCount;
          }
        }
      }
    }

    if (!this->hookedObjects.contains(_attached))
    {
      this->registerHooked(_attached);
      if (meta->indexOfSignal("visibleChanged()") >= 0)
      {
        QObject::connect(_attached, SIGNAL(visibleChanged()),
                         this, SLOT(onToolTipAttachedVisible()));
      }
      if (meta->indexOfSignal("textChanged()") >= 0)
      {
        QObject::connect(_attached, SIGNAL(textChanged()),
                         this, SLOT(onToolTipAttachedText()));
      }
    }
  }

  private: void translateObject(QObject *_obj)
  {
    if (!_obj)
      return;

    const QMetaObject *meta = _obj->metaObject();
    if (!meta || isInternalMirrorLabel(meta))
      return;

    if (std::strcmp(meta->className(), "QQuickToolTipAttached") == 0)
    {
      this->handleToolTipAttached(_obj, false);
      return;
    }

    const bool editable = isEditableTextControl(meta);
    const bool inEntityRow = isInsideEntityTreeDataRow(_obj, meta);
    const bool allowShort =
        isSafeShortControl(meta) ||
        (!inEntityRow &&
         (classNameMatches(meta, "QQuickText") ||
          classNameMatches(meta, "QQuickLabel")));

    if (!editable)
    {
      this->tryTranslateProperty(_obj, meta, "text", !inEntityRow && allowShort);
    }

    this->tryTranslateProperty(_obj, meta, "placeholderText", true);
    this->tryTranslateProperty(_obj, meta, "title", true);

    this->hookObjectSignals(_obj, meta);
  }

  private: void hookObjectSignals(QObject *_obj, const QMetaObject *_meta)
  {
    if (this->hookedObjects.contains(_obj))
      return;

    const bool isTooltip = classNameMatches(_meta, "QQuickToolTip");
    const bool isPopup = classNameMatches(_meta, "QQuickPopup");
    const bool isDelegate = classNameMatches(_meta, "QQuickItemDelegate") ||
                            classNameMatches(_meta, "QQuickMenuItem") ||
                            classNameMatches(_meta, "QQuickText") ||
                            classNameMatches(_meta, "QQuickLabel");
    const bool hasTitle = _meta->indexOfSignal("titleChanged()") >= 0;
    const bool hasText = _meta->indexOfSignal("textChanged()") >= 0 ||
                         _meta->indexOfSignal("textChanged(QString)") >= 0;

    if (!isTooltip && !isPopup && !isDelegate && !hasTitle)
      return;

    this->registerHooked(_obj);

    if (hasText && !isEditableTextControl(_meta))
    {
      if (_meta->indexOfSignal("textChanged()") >= 0)
      {
        QObject::connect(_obj, SIGNAL(textChanged()),
                         this, SLOT(onWatchedChanged()));
      }
      else if (_meta->indexOfSignal("textChanged(QString)") >= 0)
      {
        QObject::connect(_obj, SIGNAL(textChanged(QString)),
                         this, SLOT(onWatchedChanged()));
      }
    }
    if (isTooltip)
    {
      if (_meta->indexOfSignal("visibleChanged()") >= 0)
      {
        QObject::connect(_obj, SIGNAL(visibleChanged()),
                         this, SLOT(onWatchedChanged()));
      }
      if (_meta->indexOfSignal("aboutToShow()") >= 0)
      {
        QObject::connect(_obj, SIGNAL(aboutToShow()),
                         this, SLOT(onWatchedChanged()));
      }
    }
    if (isPopup && !isTooltip)
    {
      if (_meta->indexOfSignal("aboutToShow()") >= 0)
      {
        QObject::connect(_obj, SIGNAL(aboutToShow()),
                         this, SLOT(onPopupShown()));
      }
      if (_meta->indexOfSignal("opened()") >= 0)
      {
        QObject::connect(_obj, SIGNAL(opened()),
                         this, SLOT(onPopupShown()));
      }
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

    const QMetaObject *meta = _obj->metaObject();
    if (meta &&
        (classNameMatches(meta, "QQuickPopup") ||
         classNameMatches(meta, "QQuickDialog")) &&
        !classNameMatches(meta, "QQuickToolTip"))
    {
      for (const char *subProp : {"contentItem", "header", "footer"})
      {
        const int idx = meta->indexOfProperty(subProp);
        if (idx >= 0)
        {
          if (QObject *sub = meta->property(idx).read(_obj).value<QObject *>())
            this->walkObject(sub, _visited);
        }
      }
    }

    const auto children = _obj->children();
    for (QObject *child : children)
      this->walkObject(child, _visited);
  }

  public: void sweepAll()
  {
    if (!this->loaded() || this->inGuard)
      return;

    this->inGuard = true;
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
    this->inGuard = false;

    if (this->translatedCount > this->lastLoggedCount)
    {
      gzdbg << "GazeboZhCn: runtime UI translations applied: "
            << this->translatedCount << "\n";
      this->lastLoggedCount = this->translatedCount;
    }
  }

  private Q_SLOTS: void onWatchedChanged()
  {
    if (this->inGuard)
      return;
    if (QObject *src = this->sender())
    {
      this->inGuard = true;
      this->translateObject(src);
      this->inGuard = false;
    }
  }

  private Q_SLOTS: void onToolTipAttachedVisible()
  {
    if (this->inGuard)
      return;
    if (QObject *src = this->sender())
    {
      this->inGuard = true;
      this->handleToolTipAttached(src, true);
      this->inGuard = false;
    }
  }

  private Q_SLOTS: void onToolTipAttachedText()
  {
    if (this->inGuard)
      return;
    if (QObject *src = this->sender())
    {
      this->inGuard = true;
      this->handleToolTipAttached(src, false);
      this->inGuard = false;
    }
  }

  private Q_SLOTS: void onPopupShown()
  {
    if (this->inGuard)
      return;
    if (QObject *src = this->sender())
    {
      this->inGuard = true;
      QSet<const QObject *> visited;
      this->walkObject(src, visited);
      this->inGuard = false;
    }
  }

  private:
    Q_OBJECT
    QHash<QString, QString> exactMap;
    QHash<QString, QString> controlMap;
    QSet<const QObject *> hookedObjects;
    QSet<QString> auditedStrings;
    QTimer *debounceTimer{nullptr};
    bool inGuard{false};
    bool auditMode{false};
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
