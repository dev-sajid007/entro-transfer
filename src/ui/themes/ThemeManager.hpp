#pragma once

#include "DesignTokens.hpp"

#include <QColor>
#include <QHash>
#include <QObject>
#include <QPalette>
#include <QString>
#include <QStringList>

class QApplication;

namespace entro::ui {

enum class ThemeMode { Light, Dark, System };

/// Central owner of the application's appearance.
///
/// Builds the QPalette and the application stylesheet from DesignTokens,
/// follows the OS color scheme in System mode, persists the user's choice and
/// notifies custom-painted widgets through themeChanged().
class ThemeManager : public QObject {
    Q_OBJECT
public:
    static ThemeManager &instance();

    /// Loads bundled fonts, restores the saved mode (Dark by default) and applies it.
    void initialize(QApplication &app);

    ThemeMode mode() const { return m_mode; }
    /// Light or Dark after resolving System against the OS color scheme.
    Theme effectiveTheme() const;
    /// Incremented every time the effective theme changes; useful as a cache key.
    int revision() const { return m_revision; }

    const DesignTokens &tokens() const { return DesignTokens::instance(); }
    /// Semantic color for the theme currently in effect.
    QColor color(const QString &key) const { return tokens().color(effectiveTheme(), key); }

    QPalette buildPalette(Theme theme) const;
    QString buildStyleSheet(Theme theme) const;

    /// Replaces {{group.key}} placeholders. Unknown names are appended to \a unresolved.
    static QString resolvePlaceholders(const QString &text, const QHash<QString, QString> &values,
                                       QStringList *unresolved = nullptr);

    /// Raw SVG source of an icon from :/icons, recolored to \a color.
    static QByteArray tintedIconSvg(const QString &name, const QColor &color);

    static QString modeToString(ThemeMode mode);
    static ThemeMode modeFromString(const QString &text, ThemeMode fallback = ThemeMode::Dark);

public slots:
    void setMode(entro::ui::ThemeMode mode);

signals:
    void modeChanged(entro::ui::ThemeMode mode);
    void themeChanged(entro::ui::Theme theme);

private:
    explicit ThemeManager(QObject *parent = nullptr);
    void apply();
    void loadBundledFonts();
    /// Writes a tinted icon to the cache directory and returns its path for use in QSS url().
    QString iconFileFor(const QString &name, const QColor &color) const;

    ThemeMode m_mode = ThemeMode::Dark;
    QApplication *m_app = nullptr;
    int m_revision = 0;
    bool m_lastWasDark = true;
    bool m_applied = false;
};

} // namespace entro::ui

Q_DECLARE_METATYPE(entro::ui::ThemeMode)
Q_DECLARE_METATYPE(entro::ui::Theme)
