#pragma once

#include <QMatrix4x4>
#include <QPointF>
#include <QSize>
#include <optional>
#include <vector>

/// where the layer quads sit in the world, for drawing and for picking alike
struct StackGeometry {
  float width = 0.0f, height = 0.0f;  ///< board size in mm
  std::vector<float> z;               ///< height of each layer
  std::vector<bool> visible;
};

struct ProbeHit {
  int layer = 0;
  float u = 0.0f, v = 0.0f;  ///< 0..1 across the board from its top-left corner
};

/// the layer under the mouse: the visible one nearest the eye along the view ray
std::optional<ProbeHit> pick_layer(const StackGeometry& stack, const QMatrix4x4& view_projection,
                                   QSize viewport, QPointF mouse);
