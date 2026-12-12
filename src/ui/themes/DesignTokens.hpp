#pragma once

#include <QColor>
#include <QFont>
#include <QHash>
#include <QString>
#include <QStringList>

namespace entro::ui {

enum class Theme { Light, Dark };

/// Read-only access to the design tokens defined in assets/themes/tokens.json.
///
/// This is the only place in the application that knows concrete colors,
/// spacing, radii, sizes and typography. Widgets, delegates and stylesheets
/// must obtain every visual value from here (directly or through ThemeManager).
class DesignTokens {
public:
    /// Tokens embedded in the Qt resource system (:/themes/tokens.json).
    static const DesignTokens &instance();

    /// Parses a tokens document. On failure returns an invalid object and sets \a error.
    static DesignTokens fromJson(const QByteArray &json, QString *error = nullptr);

    bool isValid() const { return m_valid; }

    /// Semantic color for a theme, e.g. color(Theme::Dark, "accent").
    QColor color(Theme theme, const QString &key) const;
    /// Raw brand color, e.g. brand("accent").
    QColor brand(const QString &key) const;
    QStringList colorKeys(Theme theme) const;
    QStringList brandKeys() const { return m_brand.keys(); }

    /// Spacing scale step (0..6) in logical pixels.
    int space(int step) const { return metric(QStringLiteral("space.%1").arg(step)); }
    int radius(const QString &key) const { return metric(QStringLiteral("radius.") + key); }
    int size(const QString &key) const { return metric(QStringLiteral("size.") + key); }
    int fontSize(const QString &key) const { return metric(QStringLiteral("font.size.") + key); }
    int fontWeight(const QString &key) const { return metric(QStringLiteral("font.weight.") + key); }
    /// Any numeric token by its full dotted name, e.g. "size.toolbar". Returns 0 if unknown.
    int metric(const QString &dottedKey) const { return m_metrics.value(dottedKey, 0); }
    bool hasMetric(const QString &dottedKey) const { return m_metrics.contains(dottedKey); }

    QStringList fontFamilies() const { return m_fontFamilies; }
    QStringList monoFamilies() const { return m_monoFamilies; }
    /// Application base font: first available family, "md" size, regular weight.
    QFont baseFont() const;
    QFont font(const QString &sizeKey, const QString &weightKey) const;

    /// Every token as "group.key" -> stylesheet-ready text ("#E31B23", "8px", "600", ...).
    /// Used to resolve {{group.key}} placeholders in QSS.
    QHash<QString, QString> flattened(Theme theme) const;

    /// WCAG 2.x contrast ratio between two opaque colors (1.0 .. 21.0).
    static double contrastRatio(const QColor &a, const QColor &b);

    static QString themeName(Theme theme) { return theme == Theme::Dark ? QStringLiteral("dark") : QStringLiteral("light"); }

private:
    bool m_valid = false;
    QHash<QString, QColor> m_brand;
    QHash<QString, QColor> m_dark;
    QHash<QString, QColor> m_light;
    QHash<QString, int> m_metrics;
    QStringList m_fontFamilies;
    QStringList m_monoFamilies;
};

} // namespace entro::ui
