#pragma once

#include "themes/DesignTokens.hpp"

#include <QString>
#include <QVariant>
#include <QWidget>

class QLabel;
class QPushButton;
class QToolButton;
class QFrame;
class QBoxLayout;

namespace entro::ui {

/// Shorthand for the design tokens.
inline const DesignTokens &T() { return DesignTokens::instance(); }

/// Sets a dynamic property used by QSS selectors and re-polishes the widget.
void setStyleProperty(QWidget *widget, const char *name, const QVariant &value);

/// QLabel with a typographic role from the stylesheet ("title", "caption", "mono", ...).
QLabel *makeLabel(const QString &text, const char *role = nullptr, QWidget *parent = nullptr);

/// Button variants: "" (default), "primary", "danger", "ghost". The icon color follows the variant.
QPushButton *makeButton(const QString &text, const char *variant = "", const QString &iconName = QString(),
                        QWidget *parent = nullptr);

/// Compact icon-only tool button with an accessible name and tooltip.
QToolButton *makeIconButton(const QString &iconName, const QString &toolTip, const QString &colorKey = QStringLiteral("textSecondary"),
                            QWidget *parent = nullptr);

/// Bordered surface container ("card" in the stylesheet) with standard padding.
QFrame *makeCard(QWidget *parent = nullptr);

QFrame *makeSeparator(Qt::Orientation orientation, QWidget *parent = nullptr);

/// Paints one themed SVG icon; follows theme changes automatically.
class IconLabel : public QWidget {
    Q_OBJECT
public:
    explicit IconLabel(const QString &iconName, const QString &colorKey, int logicalSize = 0, QWidget *parent = nullptr);
    void setIcon(const QString &iconName, const QString &colorKey);
    QSize sizeHint() const override { return {m_size, m_size}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QString m_name;
    QString m_colorKey;
    int m_size;
};

/// Entrogic logo, drawn from the SVG variant that matches the active theme.
class BrandLogo : public QWidget {
    Q_OBJECT
public:
    enum class Kind { Symbol, Full };
    explicit BrandLogo(Kind kind, int logicalHeight, QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QString resourcePath() const;
    Kind m_kind;
    int m_height;
};

/// Centered icon + title + hint, shown when a list has nothing in it.
QWidget *makeEmptyState(const QString &iconName, const QString &title, const QString &hint, QWidget *action = nullptr,
                        QWidget *parent = nullptr);

} // namespace entro::ui
