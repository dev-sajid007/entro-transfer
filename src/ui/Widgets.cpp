#include "Widgets.hpp"

#include "Icons.hpp"
#include "themes/ThemeManager.hpp"

#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QSvgRenderer>
#include <QToolButton>
#include <QVBoxLayout>

namespace entro::ui {

void setStyleProperty(QWidget *widget, const char *name, const QVariant &value)
{
    if (widget->property(name) == value)
        return;
    widget->setProperty(name, value);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

QLabel *makeLabel(const QString &text, const char *role, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    if (role)
        label->setProperty("role", QLatin1String(role));
    return label;
}

QPushButton *makeButton(const QString &text, const char *variant, const QString &iconName, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    const QLatin1String v(variant);
    if (!v.isEmpty())
        button->setProperty("variant", v);
    button->setAutoDefault(false);
    button->setCursor(Qt::PointingHandCursor);
    if (!iconName.isEmpty()) {
        const QString key = v == QLatin1String("primary") ? QStringLiteral("onAccent")
                          : v == QLatin1String("danger") ? QStringLiteral("danger")
                                                         : QStringLiteral("text");
        button->setIcon(Icons::get(iconName, key));
        button->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
    }
    return button;
}

QToolButton *makeIconButton(const QString &iconName, const QString &toolTip, const QString &colorKey, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setIcon(Icons::get(iconName, colorKey));
    button->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
    button->setToolTip(toolTip);
    button->setAccessibleName(toolTip);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QFrame *makeCard(QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setProperty("card", true);
    return card;
}

QFrame *makeSeparator(Qt::Orientation orientation, QWidget *parent)
{
    auto *line = new QFrame(parent);
    line->setFrameShape(orientation == Qt::Horizontal ? QFrame::HLine : QFrame::VLine);
    line->setFrameShadow(QFrame::Plain);
    line->setLineWidth(T().size(QStringLiteral("border")));
    return line;
}

IconLabel::IconLabel(const QString &iconName, const QString &colorKey, int logicalSize, QWidget *parent)
    : QWidget(parent), m_name(iconName), m_colorKey(colorKey),
      m_size(logicalSize > 0 ? logicalSize : T().size(QStringLiteral("icon")))
{
    setFixedSize(m_size, m_size);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void IconLabel::setIcon(const QString &iconName, const QString &colorKey)
{
    m_name = iconName;
    m_colorKey = colorKey;
    update();
}

void IconLabel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    Icons::get(m_name, m_colorKey).paint(&painter, rect());
}

BrandLogo::BrandLogo(Kind kind, int logicalHeight, QWidget *parent) : QWidget(parent), m_kind(kind), m_height(logicalHeight)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAccessibleName(tr("Entrogic logo"));
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

QString BrandLogo::resourcePath() const
{
    // "-dark" assets are drawn for dark backgrounds, "-light" for light ones.
    const QString variant = DesignTokens::themeName(ThemeManager::instance().effectiveTheme());
    return QStringLiteral(":/branding/%1-%2.svg").arg(m_kind == Kind::Symbol ? QStringLiteral("symbol") : QStringLiteral("logo"), variant);
}

QSize BrandLogo::sizeHint() const
{
    QSvgRenderer renderer(resourcePath());
    const QSizeF natural = renderer.defaultSize();
    if (natural.isEmpty())
        return {m_height, m_height};
    return {qRound(m_height * natural.width() / natural.height()), m_height};
}

void BrandLogo::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QSvgRenderer renderer(resourcePath());
    renderer.setAspectRatioMode(Qt::KeepAspectRatio);
    renderer.render(&painter, rect());
}

QWidget *makeEmptyState(const QString &iconName, const QString &title, const QString &hint, QWidget *action, QWidget *parent)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("EmptyState"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(T().space(6), T().space(6), T().space(6), T().space(6));
    layout->setSpacing(T().space(2));
    layout->addStretch();
    layout->addWidget(new IconLabel(iconName, QStringLiteral("textMuted"), T().space(6)), 0, Qt::AlignHCenter);
    layout->addSpacing(T().space(1));
    auto *titleLabel = makeLabel(title, "heading");
    titleLabel->setAlignment(Qt::AlignHCenter);
    layout->addWidget(titleLabel);
    auto *hintLabel = makeLabel(hint, "secondary");
    hintLabel->setAlignment(Qt::AlignHCenter);
    hintLabel->setWordWrap(true);
    layout->addWidget(hintLabel);
    if (action) {
        layout->addSpacing(T().space(2));
        layout->addWidget(action, 0, Qt::AlignHCenter);
    }
    layout->addStretch();
    return frame;
}

} // namespace entro::ui
