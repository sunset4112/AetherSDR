#pragma once

#include <QLocale>
#include <QString>
#include <QTranslator>
#include <memory>

class QCoreApplication;

namespace AetherSDR {

// Manages UI language selection, Qt translator lifecycle, and CJK font
// fallbacks for AetherSDR. Lives in src/gui/ to respect the engine boundary.
class TranslationManager {
public:
    enum class Language {
        Auto,
        English,
        SimplifiedChinese,
    };

    static constexpr const char* kSettingsKey = "UiLanguage";

    static TranslationManager& instance();

    static QString languageToSetting(Language lang);
    static Language languageFromSetting(const QString& value);

    // Pure locale resolver: non-empty envOverride (AETHER_LANGUAGE) overrides
    // configuredSetting, which overrides systemLocale when Auto.
    // Returns "zh_CN" or "en".
    static QString resolveLocaleCode(const QString& configuredSetting,
                                     const QString& envOverride,
                                     const QLocale& systemLocale);

    // Register cross-platform CJK fallback families for the bundled UI font
    // ("Inter") and common monospace fonts so CJK text renders cleanly
    // without changing ASCII/English layout metrics.
    static void installCjkFontFallbacks();

    Language configuredLanguage() const;
    void setConfiguredLanguage(Language lang);

    QString activeLocaleCode() const { return m_activeLocaleCode; }
    bool isChineseActive() const { return m_activeLocaleCode == QLatin1String("zh_CN"); }

    // Install (or remove) Qt base and AetherSDR translators on `app` based on
    // AETHER_LANGUAGE, AppSettings[kSettingsKey], and QLocale::system().
    // Does not mutate global QLocale::setDefault().
    // Returns true if the target language is active (always true for "en";
    // for "zh_CN", true iff aethersdr_zh_CN.qm loaded successfully).
    bool install(QCoreApplication* app);

    // Install a specific locale explicitly (used by tests and install()).
    bool installLocale(QCoreApplication* app, const QString& localeCode);

private:
    TranslationManager() = default;
    void uninstall(QCoreApplication* app);

    std::unique_ptr<QTranslator> m_qtTranslator;
    std::unique_ptr<QTranslator> m_appTranslator;
    QString m_activeLocaleCode{QStringLiteral("en")};
};

} // namespace AetherSDR
