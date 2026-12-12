#include "ui/Icons.hpp"
#include "ui/themes/DesignTokens.hpp"
#include "ui/themes/ThemeManager.hpp"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QPixmap>
#include <QFileInfo>
#include <QSvgRenderer>
#include <QTest>

using namespace entro::ui;

class ThemeTest : public QObject {
    Q_OBJECT

private:
    static QString readSource(const QString &relative)
    {
        QFile file(QStringLiteral(ENTRO_SOURCE_DIR "/") + relative);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

private slots:
    void brandColorsMatchSpecification()
    {
        const DesignTokens &t = DesignTokens::instance();
        QCOMPARE(t.brand(QStringLiteral("accent")), QColor(0xE3, 0x1B, 0x23));
        QCOMPARE(t.brand(QStringLiteral("accentHover")), QColor(0xC9, 0x15, 0x1C));
        QCOMPARE(t.brand(QStringLiteral("accentPressed")), QColor(0xA9, 0x10, 0x17));
        QCOMPARE(t.brand(QStringLiteral("black")), QColor(0x08, 0x08, 0x08));
        QCOMPARE(t.brand(QStringLiteral("white")), QColor(0xFF, 0xFF, 0xFF));
        QCOMPARE(t.brand(QStringLiteral("success")), QColor(0x22, 0xC5, 0x5E));
        QCOMPARE(t.brand(QStringLiteral("warning")), QColor(0xF5, 0x9E, 0x0B));

        QCOMPARE(t.color(Theme::Dark, QStringLiteral("bg")), QColor(0x10, 0x10, 0x10));
        QCOMPARE(t.color(Theme::Dark, QStringLiteral("surface")), QColor(0x18, 0x18, 0x18));
        QCOMPARE(t.color(Theme::Dark, QStringLiteral("elevated")), QColor(0x23, 0x23, 0x23));
        QCOMPARE(t.color(Theme::Dark, QStringLiteral("border")), QColor(0x30, 0x30, 0x30));
        QCOMPARE(t.color(Theme::Light, QStringLiteral("bg")), QColor(0xFF, 0xFF, 0xFF));
        QCOMPARE(t.color(Theme::Light, QStringLiteral("surface")), QColor(0xF5, 0xF5, 0xF5));
        QCOMPARE(t.color(Theme::Light, QStringLiteral("border")), QColor(0xE5, 0xE5, 0xE5));
        QCOMPARE(t.color(Theme::Light, QStringLiteral("textSecondary")), QColor(0x73, 0x73, 0x73));
        for (Theme theme : {Theme::Dark, Theme::Light})
            QCOMPARE(t.color(theme, QStringLiteral("accent")), t.brand(QStringLiteral("accent")));
    }

    void bothThemesDefineTheSameColors()
    {
        const DesignTokens &t = DesignTokens::instance();
        QStringList dark = t.colorKeys(Theme::Dark), light = t.colorKeys(Theme::Light);
        dark.sort();
        light.sort();
        QCOMPARE(dark, light);
        QVERIFY(dark.size() > 20);
    }

    void scalesAreWithinTheDesignRules()
    {
        const DesignTokens &t = DesignTokens::instance();
        for (const char *key : {"sm", "md", "lg"}) {
            const int r = t.radius(QLatin1String(key));
            QVERIFY2(r >= 4 && r <= 8, key);
        }
        for (int step = 0; step <= 6; ++step)
            QCOMPARE(t.space(step) % 4, 0);
        QCOMPARE(t.fontFamilies().first(), QStringLiteral("Inter"));
        QCOMPARE(t.baseFont().pixelSize(), t.fontSize(QStringLiteral("md")));
    }

    void textContrastMeetsWcagAA()
    {
        const DesignTokens &t = DesignTokens::instance();
        const struct {
            const char *fg, *bg;
            double minimum;
        } pairs[] = {
            {"text", "bg", 7.0},          {"text", "surface", 7.0},     {"text", "elevated", 7.0},
            {"text", "accentSubtle", 7.0}, {"textSecondary", "bg", 4.5}, {"textSecondary", "header", 4.5},
            {"textSecondary", "sidebar", 4.5}, {"textSecondary", "elevated", 4.5},
            {"onAccent", "accent", 4.5},   {"onAccent", "accentHover", 4.5}, {"onAccent", "accentPressed", 4.5},
            {"danger", "bg", 4.5},         {"danger", "surface", 4.5},   {"successText", "bg", 4.5},
            {"warningText", "bg", 4.5},    {"tooltipText", "tooltipBg", 7.0}, {"text", "sidebar", 7.0},
        };
        for (Theme theme : {Theme::Dark, Theme::Light}) {
            for (const auto &pair : pairs) {
                const double ratio = DesignTokens::contrastRatio(t.color(theme, QLatin1String(pair.fg)),
                                                                 t.color(theme, QLatin1String(pair.bg)));
                QVERIFY2(ratio >= pair.minimum,
                         qPrintable(QStringLiteral("%1 on %2 (%3) is %4:1, needs %5:1")
                                        .arg(QLatin1String(pair.fg), QLatin1String(pair.bg), DesignTokens::themeName(theme))
                                        .arg(ratio, 0, 'f', 2)
                                        .arg(pair.minimum)));
            }
        }
    }

    void invalidTokenDocumentsAreRejected()
    {
        QString error;
        QVERIFY(!DesignTokens::fromJson("not json", &error).isValid());
        QVERIFY(!error.isEmpty());
        QVERIFY(!DesignTokens::fromJson("{\"brand\":{\"accent\":\"#E31B23\"},\"color\":{\"dark\":{\"bg\":\"nope\"},\"light\":{\"bg\":\"#fff\"}}}", &error).isValid());
        QVERIFY(error.contains(QStringLiteral("color.dark.bg")));
        QVERIFY(!DesignTokens::fromJson("{\"brand\":{\"accent\":\"#E31B23\"},\"color\":{\"dark\":{\"bg\":\"#000\",\"x\":\"#000\"},\"light\":{\"bg\":\"#fff\"}}}", &error).isValid());
        QVERIFY(error.contains(QStringLiteral("missing")));
    }

    void stylesheetsContainNoHardcodedValues()
    {
        static const QRegularExpression comments(QStringLiteral("/[*].*?[*]/"), QRegularExpression::DotMatchesEverythingOption);
        static const QRegularExpression hex(QStringLiteral(R"(#[0-9A-Fa-f]{3,8}\b)"));
        static const QRegularExpression colorFn(QStringLiteral(R"(\b(rgba?|hsla?|hsva?)\s*\()"));
        static const QRegularExpression px(QStringLiteral(R"(\b[1-9]\d*(px|pt|em)\b)"));
        for (const char *name : {"base.qss", "dark.qss", "light.qss"}) {
            QString qss = readSource(QStringLiteral("assets/themes/") + QLatin1String(name));
            QVERIFY2(!qss.isEmpty(), name);
            qss.remove(comments);
            QVERIFY2(!hex.match(qss).hasMatch(), qPrintable(QStringLiteral("%1: literal color %2").arg(QLatin1String(name), hex.match(qss).captured(0))));
            QVERIFY2(!colorFn.match(qss).hasMatch(), name);
            QVERIFY2(!px.match(qss).hasMatch(), qPrintable(QStringLiteral("%1: literal size %2").arg(QLatin1String(name), px.match(qss).captured(0))));
        }
    }

    void sourcesContainNoHardcodedColors()
    {
        // Widgets must take colors from the tokens. Only the token/theme layer may parse color text.
        static const QRegularExpression literal(QStringLiteral("\"#[0-9A-Fa-f]{6}\"|QColor\\(\\s*\\d|QColor\\(\\s*\"|Qt::(red|green|blue|white|black|gray|darkGray|lightGray|yellow|cyan)\\b|setStyleSheet\\("));
        const QDir ui(QStringLiteral(ENTRO_SOURCE_DIR "/src/ui"));
        int checked = 0;
        for (const QString &file : ui.entryList({QStringLiteral("*.cpp"), QStringLiteral("*.hpp")}, QDir::Files)) {
            const QString source = readSource(QStringLiteral("src/ui/") + file);
            const auto match = literal.match(source);
            QVERIFY2(!match.hasMatch(), qPrintable(QStringLiteral("%1 hardcodes \"%2\"").arg(file, match.captured(0))));
            ++checked;
        }
        QVERIFY(checked >= 12);
    }

    void stylesheetResolvesCompletely()
    {
        const ThemeManager &manager = ThemeManager::instance();
        for (Theme theme : {Theme::Dark, Theme::Light}) {
            const QString sheet = manager.buildStyleSheet(theme);
            QVERIFY(sheet.size() > 4000);
            QVERIFY2(!sheet.contains(QStringLiteral("{{")), "unresolved placeholder");
            QVERIFY(sheet.contains(QStringLiteral("#E31B23")));
            const QString bg = DesignTokens::instance().color(theme, QStringLiteral("bg")).name().toUpper();
            QVERIFY(sheet.contains(bg));
            // Every generated icon file referenced by the sheet exists and is a valid SVG.
            static const QRegularExpression url(QStringLiteral(R"(url\(([^)]+)\))"));
            auto it = url.globalMatch(sheet);
            int icons = 0;
            while (it.hasNext()) {
                const QString path = it.next().captured(1);
                QVERIFY2(QSvgRenderer(path).isValid(), qPrintable(path));
                ++icons;
            }
            QVERIFY(icons >= 6);
        }
    }

    void placeholderResolution()
    {
        QStringList unresolved;
        const QString out = ThemeManager::resolvePlaceholders(QStringLiteral("a {{x.y}} b {{nope}} {{x.y}}"),
                                                              {{QStringLiteral("x.y"), QStringLiteral("1px")}}, &unresolved);
        QCOMPARE(out, QStringLiteral("a 1px b {{nope}} 1px"));
        QCOMPARE(unresolved, QStringList{QStringLiteral("nope")});
    }

    void paletteFollowsTokens()
    {
        const ThemeManager &manager = ThemeManager::instance();
        const DesignTokens &t = DesignTokens::instance();
        for (Theme theme : {Theme::Dark, Theme::Light}) {
            const QPalette p = manager.buildPalette(theme);
            QCOMPARE(p.color(QPalette::Window), t.color(theme, QStringLiteral("bg")));
            QCOMPARE(p.color(QPalette::WindowText), t.color(theme, QStringLiteral("text")));
            QCOMPARE(p.color(QPalette::Highlight), t.color(theme, QStringLiteral("accentSubtle")));
            QCOMPARE(p.color(QPalette::Accent), t.brand(QStringLiteral("accent")));
            QCOMPARE(p.color(QPalette::Disabled, QPalette::Text), t.color(theme, QStringLiteral("textDisabled")));
        }
    }

    void modeSwitchingAndPersistence()
    {
        ThemeManager &manager = ThemeManager::instance();
        manager.initialize(*qApp);
        QCOMPARE(manager.mode(), ThemeMode::Dark); // default on first run
        QCOMPARE(manager.effectiveTheme(), Theme::Dark);
        QCOMPARE(qApp->palette().color(QPalette::Window), QColor(0x10, 0x10, 0x10));

        int themeSignals = 0;
        connect(&manager, &ThemeManager::themeChanged, this, [&] { ++themeSignals; });
        const int revision = manager.revision();
        manager.setMode(ThemeMode::Light);
        QCOMPARE(manager.effectiveTheme(), Theme::Light);
        QCOMPARE(themeSignals, 1);
        QCOMPARE(manager.revision(), revision + 1);
        QCOMPARE(qApp->palette().color(QPalette::Window), QColor(0xFF, 0xFF, 0xFF));
        QVERIFY(qApp->styleSheet().contains(QStringLiteral("#F5F5F5")));
        QCOMPARE(QSettings().value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("light"));

        manager.setMode(ThemeMode::System); // resolves to Light or Dark, never crashes
        QVERIFY(manager.effectiveTheme() == Theme::Light || manager.effectiveTheme() == Theme::Dark);
        QCOMPARE(QSettings().value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("system"));
        manager.setMode(ThemeMode::Dark);
        QCOMPARE(manager.effectiveTheme(), Theme::Dark);

        QCOMPARE(ThemeManager::modeFromString(QStringLiteral("SYSTEM")), ThemeMode::System);
        QCOMPARE(ThemeManager::modeFromString(QStringLiteral("garbage")), ThemeMode::Dark);
    }

    void brandingAssetsAreEmbeddedAndValid()
    {
        for (const char *path : {":/branding/logo-light.svg", ":/branding/logo-dark.svg", ":/branding/symbol-light.svg",
                                 ":/branding/symbol-dark.svg", ":/branding/app-icon.svg"}) {
            QSvgRenderer renderer{QString::fromLatin1(path)};
            QVERIFY2(renderer.isValid(), path);
            QVERIFY(!renderer.defaultSize().isEmpty());
        }
        QVERIFY(!QPixmap(QStringLiteral(":/branding/app-icon.png")).isNull());
        QVERIFY(QFile::exists(QStringLiteral(ENTRO_SOURCE_DIR "/assets/branding/app-icon.ico")));
        // The logo files carry the brand red and the right ink for their background.
        QVERIFY(readSource(QStringLiteral("assets/branding/logo-dark.svg")).contains(QStringLiteral("#FFFFFF")));
        QVERIFY(readSource(QStringLiteral("assets/branding/logo-light.svg")).contains(QStringLiteral("#080808")));
        QVERIFY(readSource(QStringLiteral("assets/branding/logo-light.svg")).contains(QStringLiteral("#E31B23")));
    }

    void iconsRenderInTheThemeColor()
    {
        ThemeManager::instance().setMode(ThemeMode::Dark);
        const QDir icons(QStringLiteral(":/icons"));
        const QStringList files = icons.entryList({QStringLiteral("*.svg")});
        QVERIFY(files.size() >= 25);
        for (const QString &file : files) {
            const QString name = QFileInfo(file).completeBaseName();
            const QImage image = Icons::pixmap(name, QStringLiteral("accent"), 32, 1.0).toImage();
            bool painted = false;
            for (int y = 0; y < image.height() && !painted; ++y) {
                for (int x = 0; x < image.width() && !painted; ++x) {
                    const QColor pixel = image.pixelColor(x, y);
                    painted = pixel.alpha() == 255 && pixel.red() > 200 && pixel.green() < 60;
                }
            }
            QVERIFY2(painted, qPrintable(name));
        }
    }
};

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Entrogic-Test"));
    QApplication::setApplicationName(QStringLiteral("EntroTransfer-ThemeTest"));
    QTemporaryDir settingsDir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    ThemeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_theme.moc"
