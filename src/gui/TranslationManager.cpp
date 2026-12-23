#include "TranslationManager.h"

#include "core/AppSettings.h"

#include <QCoreApplication>
#include <QFont>
#include <QLibraryInfo>
#include <QStringList>

namespace AetherSDR {

namespace {

bool loadFirstAvailable(QTranslator& translator, const QStringList& candidates)
{
    for (const QString& path : candidates) {
        if (translator.load(path)) {
            return true;
        }
    }
    return false;
}

} // namespace

TranslationManager& TranslationManager::instance()
{
    static TranslationManager s_instance;
    return s_instance;
}

QString TranslationManager::languageToSetting(Language lang)
{
    switch (lang) {
    case Language::English:
        return QStringLiteral("en");
    case Language::SimplifiedChinese:
        return QStringLiteral("zh_CN");
    case Language::Auto:
    default:
        return QStringLiteral("auto");
    }
}

TranslationManager::Language TranslationManager::languageFromSetting(const QString& value)
{
    const QString normalized = value.trimmed().toLower().replace(QLatin1Char('-'), QLatin1Char('_'));
    if (normalized == QLatin1String("zh")
        || normalized == QLatin1String("zh_cn")
        || normalized == QLatin1String("zh_hans")
        || normalized == QLatin1String("zh_sg")) {
        return Language::SimplifiedChinese;
    }
    if (normalized == QLatin1String("en")
        || normalized.startsWith(QLatin1String("en_"))) {
        return Language::English;
    }
    return Language::Auto;
}

QString TranslationManager::resolveLocaleCode(const QString& configuredSetting,
                                                const QString& envOverride,
                                                const QLocale& systemLocale)
{
    const QString envTrimmed = envOverride.trimmed();
    if (!envTrimmed.isEmpty()) {
        const Language envLang = languageFromSetting(envTrimmed);
        if (envLang == Language::SimplifiedChinese) {
            return QStringLiteral("zh_CN");
        }
        if (envLang == Language::English) {
            return QStringLiteral("en");
        }
        return systemLocale.language() == QLocale::Chinese
            ? QStringLiteral("zh_CN")
            : QStringLiteral("en");
    }

    const Language configured = languageFromSetting(configuredSetting);
    if (configured == Language::SimplifiedChinese) {
        return QStringLiteral("zh_CN");
    }
    if (configured == Language::English) {
        return QStringLiteral("en");
    }
    return systemLocale.language() == QLocale::Chinese
        ? QStringLiteral("zh_CN")
        : QStringLiteral("en");
}

void TranslationManager::installCjkFontFallbacks()
{
    const QStringList uiFallbacks = {
        QStringLiteral("Noto Sans CJK SC"),
        QStringLiteral("Source Han Sans SC"),
        QStringLiteral("PingFang SC"),
        QStringLiteral("Microsoft YaHei UI"),
        QStringLiteral("Microsoft YaHei"),
        QStringLiteral("WenQuanYi Micro Hei"),
        QStringLiteral("Hiragino Sans GB"),
        QStringLiteral("Droid Sans Fallback"),
    };
    const QStringList monoFallbacks = {
        QStringLiteral("Noto Sans Mono CJK SC"),
        QStringLiteral("Noto Sans CJK SC"),
        QStringLiteral("Microsoft YaHei UI"),
        QStringLiteral("PingFang SC"),
        QStringLiteral("WenQuanYi Micro Hei Mono"),
    };

    QFont::insertSubstitutions(QStringLiteral("Inter"), uiFallbacks);
    for (const char* family : {"JetBrains Mono", "DejaVu Sans Mono", "Consolas", "Menlo"}) {
        QFont::insertSubstitutions(QString::fromLatin1(family), monoFallbacks);
    }
}

TranslationManager::Language TranslationManager::configuredLanguage() const
{
    return languageFromSetting(
        AppSettings::instance().value(QLatin1String(kSettingsKey), QStringLiteral("auto")).toString());
}

void TranslationManager::setConfiguredLanguage(Language lang)
{
    AppSettings::instance().setValue(QLatin1String(kSettingsKey), languageToSetting(lang));
    AppSettings::instance().save();
}

void TranslationManager::uninstall(QCoreApplication* app)
{
    if (app) {
        if (m_appTranslator) {
            app->removeTranslator(m_appTranslator.get());
        }
        if (m_qtTranslator) {
            app->removeTranslator(m_qtTranslator.get());
        }
    }
    m_appTranslator.reset();
    m_qtTranslator.reset();
}

bool TranslationManager::install(QCoreApplication* app)
{
    const QString configured =
        AppSettings::instance().value(QLatin1String(kSettingsKey), QStringLiteral("auto")).toString();
    const QString envOverride = qEnvironmentVariable("AETHER_LANGUAGE");
    return installLocale(app, resolveLocaleCode(configured, envOverride, QLocale::system()));
}

bool TranslationManager::installLocale(QCoreApplication* app, const QString& localeCode)
{
    if (!app) {
        return false;
    }
    uninstall(app);

    if (localeCode != QLatin1String("zh_CN")) {
        m_activeLocaleCode = QStringLiteral("en");
        return true;
    }

    m_activeLocaleCode = QStringLiteral("zh_CN");

    const QString appDir = QCoreApplication::applicationDirPath();
    auto qtTr = std::make_unique<QTranslator>();
    const QStringList qtCandidates = {
        QStringLiteral(":/i18n/qtbase_zh_CN.qm"),
        QLibraryInfo::path(QLibraryInfo::TranslationsPath) + QStringLiteral("/qtbase_zh_CN.qm"),
        appDir + QStringLiteral("/translations/qtbase_zh_CN.qm"),
        QStringLiteral("/usr/share/qt6/translations/qtbase_zh_CN.qm"),
    };
    if (loadFirstAvailable(*qtTr, qtCandidates)) {
        app->installTranslator(qtTr.get());
        m_qtTranslator = std::move(qtTr);
    }

    auto appTr = std::make_unique<QTranslator>();
    const QStringList appCandidates = {
        QStringLiteral(":/i18n/aethersdr_zh_CN.qm"),
        appDir + QStringLiteral("/translations/aethersdr_zh_CN.qm"),
    };
    if (loadFirstAvailable(*appTr, appCandidates)) {
        app->installTranslator(appTr.get());
        m_appTranslator = std::move(appTr);
        return true;
    }

    return false;
}

} // namespace AetherSDR
