#include "Icons.hpp"

#include "themes/ThemeManager.hpp"

#include <QIconEngine>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace entro::ui::Icons {

namespace {

void renderSvg(QPainter *painter, const QRectF &rect, const QString &name, const QColor &color)
{
    QSvgRenderer renderer(ThemeManager::tintedIconSvg(name, color));
    if (!renderer.isValid())
        return;
    renderer.setAspectRatioMode(Qt::KeepAspectRatio);
    painter->setRenderHint(QPainter::Antialiasing, true);
    renderer.render(painter, rect);
}

class ThemedIconEngine final : public QIconEngine {
public:
    ThemedIconEngine(QString name, QString colorKey, QString activeKey)
        : m_name(std::move(name)), m_colorKey(std::move(colorKey)), m_activeKey(std::move(activeKey)) {}

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        renderSvg(painter, rect, m_name, ThemeManager::instance().color(keyFor(mode, state)));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        QPixmap pm(size * scale);
        pm.fill(Qt::transparent);
        QPainter painter(&pm);
        paint(&painter, QRect(QPoint(0, 0), pm.size()), mode, state);
        painter.end();
        pm.setDevicePixelRatio(scale);
        return pm;
    }

    QIconEngine *clone() const override { return new ThemedIconEngine(*this); }

private:
    QString keyFor(QIcon::Mode mode, QIcon::State state) const
    {
        if (mode == QIcon::Disabled)
            return QStringLiteral("textDisabled");
        if (!m_activeKey.isEmpty() && (state == QIcon::On || mode == QIcon::Selected))
            return m_activeKey;
        return m_colorKey;
    }

    QString m_name;
    QString m_colorKey;
    QString m_activeKey;
};

} // namespace

QIcon get(const QString &name, const QString &colorKey, const QString &activeColorKey)
{
    return QIcon(new ThemedIconEngine(name, colorKey, activeColorKey));
}

QPixmap pixmap(const QString &name, const QString &colorKey, int logicalSize, qreal devicePixelRatio)
{
    QPixmap pm(QSize(logicalSize, logicalSize) * devicePixelRatio);
    pm.fill(Qt::transparent);
    QPainter painter(&pm);
    renderSvg(&painter, QRectF(QPointF(0, 0), QSizeF(pm.size())), name, ThemeManager::instance().color(colorKey));
    painter.end();
    pm.setDevicePixelRatio(devicePixelRatio);
    return pm;
}

} // namespace entro::ui::Icons
