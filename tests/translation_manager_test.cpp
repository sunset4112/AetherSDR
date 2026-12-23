#include "gui/TranslationManager.h"

#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>
#include <QtTest/QtTest>

using AetherSDR::TranslationManager;

class TranslationManagerTest : public QObject {
    Q_OBJECT

private slots:
    void settingRoundTripAndAliases()
    {
        QCOMPARE(TranslationManager::languageToSetting(TranslationManager::Language::Auto),
                 QStringLiteral("auto"));
        QCOMPARE(TranslationManager::languageToSetting(TranslationManager::Language::English),
                 QStringLiteral("en"));
        QCOMPARE(TranslationManager::languageToSetting(TranslationManager::Language::SimplifiedChinese),
                 QStringLiteral("zh_CN"));

        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("zh")),
                 TranslationManager::Language::SimplifiedChinese);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("zh_CN")),
                 TranslationManager::Language::SimplifiedChinese);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("zh-CN")),
                 TranslationManager::Language::SimplifiedChinese);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("zh_Hans")),
                 TranslationManager::Language::SimplifiedChinese);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("en")),
                 TranslationManager::Language::English);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("en_US")),
                 TranslationManager::Language::English);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("auto")),
                 TranslationManager::Language::Auto);
        QCOMPARE(TranslationManager::languageFromSetting(QStringLiteral("unknown")),
                 TranslationManager::Language::Auto);
    }

    void resolveLocalePrecedence()
    {
        const QLocale zhCN(QLocale::Chinese, QLocale::China);
        const QLocale zhHans(QStringLiteral("zh-Hans"));
        const QLocale zhSG(QLocale::Chinese, QLocale::Singapore);
        const QLocale zhTW(QLocale::Chinese, QLocale::Taiwan);
        const QLocale enUS(QLocale::English, QLocale::UnitedStates);
        const QLocale frFR(QLocale::French, QLocale::France);

        // Auto mode follows system locale
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("auto"), QString(), zhCN),
                 QStringLiteral("zh_CN"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("auto"), QString(), zhHans),
                 QStringLiteral("zh_CN"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("auto"), QString(), zhSG),
                 QStringLiteral("zh_CN"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("auto"), QString(), zhTW),
                 QStringLiteral("zh_CN"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("auto"), QString(), enUS),
                 QStringLiteral("en"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("auto"), QString(), frFR),
                 QStringLiteral("en"));

        // Explicit setting overrides system locale
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("en"), QString(), zhCN),
                 QStringLiteral("en"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("zh_CN"), QString(), enUS),
                 QStringLiteral("zh_CN"));

        // Environment override beats stored setting
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("en"), QStringLiteral("zh_CN"), enUS),
                 QStringLiteral("zh_CN"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("zh_CN"), QStringLiteral("en"), zhCN),
                 QStringLiteral("en"));
        QCOMPARE(TranslationManager::resolveLocaleCode(QStringLiteral("en"), QStringLiteral("auto"), zhCN),
                 QStringLiteral("zh_CN"));
    }

    void embeddedChineseCatalogLoadsAndTranslates()
    {
        QTranslator tr;
        QVERIFY2(tr.load(QStringLiteral(":/i18n/aethersdr_zh_CN.qm")),
                 "Failed to load embedded :/i18n/aethersdr_zh_CN.qm");
        QVERIFY(!tr.isEmpty());

        auto hasCjk = [](const QString& text) {
            for (const QChar ch : text) {
                if (ch.unicode() >= 0x4E00 && ch.unicode() <= 0x9FFF) {
                    return true;
                }
            }
            return false;
        };

        struct SpotCheck {
            const char* context;
            const char* source;
        };
        const SpotCheck checks[] = {
            {"AetherSDR::MainWindow", "&File"},
            {"AetherSDR::MainWindow", "&Settings"},
            {"AetherSDR::MainWindow", "Radio Setup..."},
            {"AetherSDR::MainWindow", "System Default"},
            {"AetherSDR::MainWindow", "Network diagnostics"},
            {"AetherSDR::MainWindow", "LINK TIMING"},
            {"AetherSDR::MainWindow", "Current RTT"},
            {"AetherSDR::MainWindow", "PACKET INTEGRITY"},
            {"AetherSDR::MainWindow", "Double-click to open full diagnostics"},
            {"AetherSDR::ConnectionPanel", "Connect to Radio"},
            {"AetherSDR::RadioSetupDialog", "Not supported by this radio"},
            {"AetherSDR::RadioSetupDialog", "Radio Setup"},
            {"AetherSDR::RadioSetupDialog", "RADIO"},
            {"AetherSDR::RadioSetupDialog", "RECEIVE & TRANSMIT"},
            {"AetherSDR::RadioSetupDialog", "Transmit"},
            {"AetherSDR::RadioSetupDialog", "TX Delay:"},
            {"AetherSDR::RadioSetupDialog", "Active Low"},
            {"AetherSDR::TxApplet", "RF Power:"},
            {"AetherSDR::RxApplet", "STEP:"},
        };
        for (const auto& check : checks) {
            const QString translated = tr.translate(check.context, check.source);
            QVERIFY2(!translated.isEmpty(),
                     qPrintable(QStringLiteral("Empty translation for %1::%2")
                                    .arg(QLatin1String(check.context), QLatin1String(check.source))));
            QVERIFY2(hasCjk(translated),
                     qPrintable(QStringLiteral("Expected CJK characters in %1::%2 -> %3")
                                    .arg(QLatin1String(check.context), QLatin1String(check.source), translated)));
        }
    }

    void installSwitchesBetweenChineseAndEnglish()
    {
        auto* app = QCoreApplication::instance();
        QVERIFY(app != nullptr);

        auto& mgr = TranslationManager::instance();
        QVERIFY(mgr.installLocale(app, QStringLiteral("zh_CN")));
        QVERIFY(mgr.isChineseActive());
        QCOMPARE(mgr.activeLocaleCode(), QStringLiteral("zh_CN"));

        const QString translatedSettings =
            QCoreApplication::translate("AetherSDR::MainWindow", "&Settings");
        QVERIFY(translatedSettings != QStringLiteral("&Settings"));

        QVERIFY(mgr.installLocale(app, QStringLiteral("en")));
        QVERIFY(!mgr.isChineseActive());
        QCOMPARE(mgr.activeLocaleCode(), QStringLiteral("en"));
        QCOMPARE(QCoreApplication::translate("AetherSDR::MainWindow", "&Settings"),
                 QStringLiteral("&Settings"));
    }
};

QTEST_MAIN(TranslationManagerTest)
#include "translation_manager_test.moc"
