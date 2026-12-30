#include "app/probe.h"

#include <QVector3D>
#include <QVector4D>
#include <cmath>

std::optional<ProbeHit> pick_layer(const StackGeometry& stack, const QMatrix4x4& view_projection,
                                   QSize viewport, QPointF mouse) {
  bool ok = false;
  QMatrix4x4 inverse = view_projection.inverted(&ok);
  if (!ok) {
    return std::nullopt;
  }
  // the mouse position as a ray from the near to the far clipping plane
  float nx = 2.0f * static_cast<float>(mouse.x()) / static_cast<float>(viewport.width()) - 1.0f;
  float ny = 1.0f - 2.0f * static_cast<float>(mouse.y()) / static_cast<float>(viewport.height());
  QVector3D from = (inverse * QVector4D(nx, ny, -1.0f, 1.0f)).toVector3DAffine();
  QVector3D to = (inverse * QVector4D(nx, ny, 1.0f, 1.0f)).toVector3DAffine();
  QVector3D dir = to - from;
  if (std::abs(dir.z()) < 1e-9f) {
    return std::nullopt;
  }

  std::optional<ProbeHit> best;
  float best_t = 2.0f;
  for (size_t k = 0; k < stack.z.size(); ++k) {
    if (!stack.visible[k]) {
      continue;
    }
    float t = (stack.z[k] - from.z()) / dir.z();
    QVector3D p = from + dir * t;
    float u = p.x() / stack.width + 0.5f;
    float v = 0.5f - p.y() / stack.height;
    if (t > 0.0f && t < best_t && u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
      best = ProbeHit{static_cast<int>(k), u, v};
      best_t = t;
    }
  }
  return best;
}
