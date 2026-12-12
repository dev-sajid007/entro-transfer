#include "ThemeManager.hpp"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QStyleHints>

namespace entro::ui {

namespace {

const QLatin1String kSettingsKey("appearance/theme");

QString readResource(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("ThemeManager: cannot read %s", qPrintable(path));
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

} // namespace

ThemeManager::ThemeManager(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<entro::ui::ThemeMode>();
    qRegisterMetaType<entro::ui::Theme>();
}

ThemeManager &ThemeManager::instance()
{
    static ThemeManager manager;
    return manager;
}

void ThemeManager::initialize(QApplication &app)
{
    m_app = &app;
    // Fusion gives identical metrics on Windows and Linux; palette and QSS do the rest.
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    loadBundledFonts();
    app.setFont(tokens().baseFont());

    m_mode = modeFromString(QSettings().value(kSettingsKey).toString(), ThemeMode::Dark);

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_mode == ThemeMode::System)
            apply();
    });
    apply();
}

Theme ThemeManager::effectiveTheme() const
{
    switch (m_mode) {
    case ThemeMode::Light:
        return Theme::Light;
    case ThemeMode::Dark:
        return Theme::Dark;
    case ThemeMode::System:
        break;
    }
    // Unknown (no platform hint) falls back to the default dark theme.
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Light ? Theme::Light : Theme::Dark;
}

void ThemeManager::setMode(ThemeMode mode)
{
    if (mode == m_mode)
        return;
    m_mode = mode;
    QSettings().setValue(kSettingsKey, modeToString(mode));
    emit modeChanged(mode);
    apply();
}

void ThemeManager::apply()
{
    if (!m_app)
        return;
    const Theme theme = effectiveTheme();
    const bool dark = theme == Theme::Dark;
    if (m_applied && dark == m_lastWasDark)
        return;
    m_applied = true;
    m_lastWasDark = dark;
    ++m_revision;
    m_app->setPalette(buildPalette(theme));
    m_app->setStyleSheet(buildStyleSheet(theme));
    emit themeChanged(theme);
}

QPalette ThemeManager::buildPalette(Theme theme) const
{
    const DesignTokens &t = tokens();
    auto c = [&](const char *key) { return t.color(theme, QLatin1String(key)); };

    QPalette p;
    p.setColor(QPalette::Window, c("bg"));
    p.setColor(QPalette::WindowText, c("text"));
    p.setColor(QPalette::Base, c("inputBg"));
    p.setColor(QPalette::AlternateBase, c("surface"));
    p.setColor(QPalette::Text, c("text"));
    p.setColor(QPalette::Button, c("surface"));
    p.setColor(QPalette::ButtonText, c("text"));
    p.setColor(QPalette::BrightText, c("onAccent"));
    p.setColor(QPalette::PlaceholderText, c("textMuted"));
    p.setColor(QPalette::ToolTipBase, c("tooltipBg"));
    p.setColor(QPalette::ToolTipText, c("tooltipText"));
    // Item selection is a subtle red tint; text keeps its normal color.
    p.setColor(QPalette::Highlight, c("accentSubtle"));
    p.setColor(QPalette::HighlightedText, c("text"));
    p.setColor(QPalette::Accent, c("accent"));
    p.setColor(QPalette::Link, c("danger"));
    p.setColor(QPalette::LinkVisited, c("danger"));
    p.setColor(QPalette::Light, c("elevated"));
    p.setColor(QPalette::Midlight, c("hover"));
    p.setColor(QPalette::Mid, c("border"));
    p.setColor(QPalette::Dark, c("borderStrong"));
    p.setColor(QPalette::Shadow, c("border"));

    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, c("textDisabled"));
    p.setColor(QPalette::Disabled, QPalette::Base, c("surface"));
    p.setColor(QPalette::Disabled, QPalette::Highlight, c("hover"));
    return p;
}

QString ThemeManager::buildStyleSheet(Theme theme) const
{
    const DesignTokens &t = tokens();
    QString sheet = readResource(QStringLiteral(":/themes/base.qss")) + QLatin1Char('\n')
                  + readResource(QStringLiteral(":/themes/%1.qss").arg(DesignTokens::themeName(theme)));

    // {{icon.<name>.<colorKey>}} -> path of a tinted SVG in the cache directory.
    static const QRegularExpression iconRe(QStringLiteral(R"(\{\{icon\.([a-z0-9-]+)\.([A-Za-z]+)\}\})"));
    QHash<QString, QString> values = t.flattened(theme);
    auto it = iconRe.globalMatch(sheet);
    while (it.hasNext()) {
        const auto match = it.next();
        const QString key = QStringLiteral("icon.%1.%2").arg(match.captured(1), match.captured(2));
        if (!values.contains(key))
            values.insert(key, iconFileFor(match.captured(1), t.color(theme, match.captured(2))));
    }

    QStringList unresolved;
    sheet = resolvePlaceholders(sheet, values, &unresolved);
    for (const QString &name : std::as_const(unresolved))
        qWarning("ThemeManager: unresolved stylesheet token {{%s}}", qPrintable(name));
    return sheet;
}

QString ThemeManager::resolvePlaceholders(const QString &text, const QHash<QString, QString> &values,
                                          QStringList *unresolved)
{
    static const QRegularExpression re(QStringLiteral(R"(\{\{([A-Za-z0-9_.-]+)\}\})"));
    QString out;
    out.reserve(text.size());
    qsizetype last = 0;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const auto match = it.next();
        out += QStringView(text).mid(last, match.capturedStart() - last);
        const QString name = match.captured(1);
        const auto found = values.constFind(name);
        if (found != values.constEnd()) {
            out += *found;
        } else {
            out += match.captured(0);
            if (unresolved && !unresolved->contains(name))
                unresolved->append(name);
        }
        last = match.capturedEnd();
    }
    out += QStringView(text).mid(last);
    return out;
}

QByteArray ThemeManager::tintedIconSvg(const QString &name, const QColor &color)
{
    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("ThemeManager: unknown icon \"%s\"", qPrintable(name));
        return {};
    }
    QByteArray svg = file.readAll();
    // Source icons are drawn in pure black; that is the only color they contain.
    svg.replace("#000000", color.name(QColor::HexRgb).toLatin1());
    return svg;
}

QString ThemeManager::iconFileFor(const QString &name, const QColor &color) const
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (base.isEmpty())
        base = QDir::tempPath() + QStringLiteral("/entrotransfer");
    const QDir dir(base + QStringLiteral("/theme-icons"));
    dir.mkpath(QStringLiteral("."));
    const QString path = dir.filePath(QStringLiteral("%1-%2.svg").arg(name, color.name(QColor::HexRgb).mid(1)));
    if (!QFile::exists(path)) {
        QFile out(path);
        if (out.open(QIODevice::WriteOnly))
            out.write(tintedIconSvg(name, color));
    }
    return QDir::fromNativeSeparators(path);
}

void ThemeManager::loadBundledFonts()
{
    const QDir fonts(QStringLiteral(":/fonts"));
    for (const QString &file : fonts.entryList({QStringLiteral("*.ttf"), QStringLiteral("*.otf")}, QDir::Files)) {
        if (QFontDatabase::addApplicationFont(fonts.filePath(file)) < 0)
            qWarning("ThemeManager: could not load bundled font %s", qPrintable(file));
    }
}

QString ThemeManager::modeToString(ThemeMode mode)
{
    switch (mode) {
    case ThemeMode::Light:
        return QStringLiteral("light");
    case ThemeMode::System:
        return QStringLiteral("system");
    case ThemeMode::Dark:
        break;
    }
    return QStringLiteral("dark");
}

ThemeMode ThemeManager::modeFromString(const QString &text, ThemeMode fallback)
{
    const QString t = text.trimmed().toLower();
    if (t == QLatin1String("light"))
        return ThemeMode::Light;
    if (t == QLatin1String("dark"))
        return ThemeMode::Dark;
    if (t == QLatin1String("system"))
        return ThemeMode::System;
    return fallback;
}

} // namespace entro::ui
