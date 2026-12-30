#pragma once

#include <QColor>
#include <QIcon>

/// the toolbar pictures
/// they are drawn in code rather than shipped as image files, so they follow the theme's
/// colours and stay sharp on any screen
enum class IconKind {
  open, reload, copy, save_image, preferences, inputs,
  zoom_in, zoom_out, zoom_fit,
  turn_x_cw, turn_x_ccw, turn_y_cw, turn_y_ccw, turn_z_cw, turn_z_ccw,
  flip, left, right, up, down,
};

QIcon make_icon(IconKind kind, const QColor& ink, const QColor& accent);
