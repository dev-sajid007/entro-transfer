#pragma once

#include <QIcon>
#include <QString>

namespace entro::ui {

/// Theme-aware SVG icons from :/icons.
///
/// The returned QIcon resolves its color from the design tokens every time it
/// is painted, so icons follow theme switches without being recreated, and
/// stay crisp at any device pixel ratio.
namespace Icons {

/// \a colorKey is a semantic color token such as "text", "textSecondary",
/// "onAccent", "danger" or "successText". Disabled mode always uses "textDisabled";
/// checked/selected state uses \a activeColorKey when given.
QIcon get(const QString &name, const QString &colorKey = QStringLiteral("textSecondary"),
          const QString &activeColorKey = QString());

/// Rasterizes an icon once in the current theme (for QLabel pixmaps).
QPixmap pixmap(const QString &name, const QString &colorKey, int logicalSize, qreal devicePixelRatio);

} // namespace Icons
} // namespace entro::ui
