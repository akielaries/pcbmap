#include "app/icons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <cmath>

namespace {

// everything is drawn on a 24 x 24 grid and rendered at twice that for sharp screens

void arrow_head(QPainter& p, QPointF tip, double degrees, double size = 4.0) {
  // degrees: the way the arrow points, 0 is right, 90 is down
  double a = degrees * 3.14159265 / 180.0;
  QPointF back(-std::cos(a) * size, -std::sin(a) * size);
  QPointF side(-std::sin(a) * size * 0.6, std::cos(a) * size * 0.6);
  QPainterPath head;
  head.moveTo(tip);
  head.lineTo(tip + back + side);
  head.lineTo(tip + back - side);
  head.closeSubpath();
  p.save();
  p.setBrush(p.pen().color());
  p.drawPath(head);
  p.restore();
}

void straight_arrow(QPainter& p, QPointF from, QPointF to) {
  double degrees = std::atan2(to.y() - from.y(), to.x() - from.x()) * 180.0 / 3.14159265;
  p.drawLine(from, to);
  arrow_head(p, to, degrees, 6.0);
}

// three quarters of a circle with an arrow on its end; mirrored for the other direction
void turning_arrow(QPainter& p, bool clockwise, double radius = 8.0) {
  p.save();
  if (!clockwise) {
    p.translate(24, 0);
    p.scale(-1, 1);
  }
  QRectF ring(12 - radius, 12 - radius, 2 * radius, 2 * radius);
  p.drawArc(ring, 150 * 16, -270 * 16);
  arrow_head(p, QPointF(12 - radius * 0.5, 12 + radius * 0.866), 210.0);
  p.restore();
}

void magnifier(QPainter& p) {
  p.drawEllipse(QPointF(10, 10), 6.5, 6.5);
  p.drawLine(QPointF(15, 15), QPointF(21, 21));
}

void letter(QPainter& p, char c, const QColor& color) {
  QFont font = p.font();
  font.setPixelSize(10);
  font.setBold(true);
  p.setFont(font);
  p.setPen(color);
  p.drawText(QRectF(0, 0, 24, 24), Qt::AlignCenter, QString(QChar(c)));
}

void draw(QPainter& p, IconKind kind, const QColor& accent) {
  switch (kind) {
    case IconKind::open: {
      QPolygonF folder({{3, 6}, {9, 6}, {11, 8}, {21, 8}, {21, 19}, {3, 19}});
      p.drawPolygon(folder);
      break;
    }
    case IconKind::reload:
      turning_arrow(p, true);
      break;
    case IconKind::copy:
      p.drawRect(QRectF(4, 4, 11, 13));
      p.drawRect(QRectF(9, 8, 11, 13));
      break;
    case IconKind::save_image:
      straight_arrow(p, {12, 3}, {12, 14});
      p.drawPolyline(QPolygonF({{4, 14}, {4, 20}, {20, 20}, {20, 14}}));
      break;
    case IconKind::preferences:
      // three sliders
      for (int k = 0; k < 3; ++k) {
        double y = 6 + k * 6;
        double knob = k == 1 ? 8 : 15;
        p.drawLine(QPointF(3, y), QPointF(21, y));
        p.save();
        p.setBrush(accent);
        p.setPen(accent);
        p.drawEllipse(QPointF(knob, y), 2.2, 2.2);
        p.restore();
      }
      break;
    case IconKind::inputs:
      // a small table with one filled cell
      p.drawRect(QRectF(3, 5, 18, 14));
      p.drawLine(QPointF(3, 10), QPointF(21, 10));
      p.drawLine(QPointF(11, 5), QPointF(11, 19));
      p.fillRect(QRectF(13, 12, 6, 5), accent);
      break;
    case IconKind::zoom_in:
      magnifier(p);
      p.drawLine(QPointF(7, 10), QPointF(13, 10));
      p.drawLine(QPointF(10, 7), QPointF(10, 13));
      break;
    case IconKind::zoom_out:
      magnifier(p);
      p.drawLine(QPointF(7, 10), QPointF(13, 10));
      break;
    case IconKind::zoom_fit:
      magnifier(p);
      p.drawRect(QRectF(7.5, 7.5, 5, 5));
      break;
    case IconKind::turn_x_cw:
    case IconKind::turn_x_ccw:
      turning_arrow(p, kind == IconKind::turn_x_cw);
      letter(p, 'X', accent);
      break;
    case IconKind::turn_y_cw:
    case IconKind::turn_y_ccw:
      turning_arrow(p, kind == IconKind::turn_y_cw);
      letter(p, 'Y', accent);
      break;
    case IconKind::turn_z_cw:
    case IconKind::turn_z_ccw:
      turning_arrow(p, kind == IconKind::turn_z_cw);
      letter(p, 'Z', accent);
      break;
    case IconKind::flip: {
      // a board with an arrow swinging over its edge
      p.drawPolygon(QPolygonF({{3, 15}, {9, 9}, {21, 9}, {15, 15}}));
      p.save();
      p.setPen(QPen(accent, 1.8, Qt::SolidLine, Qt::RoundCap));
      p.drawArc(QRectF(6, 3, 12, 16), 30 * 16, 120 * 16);
      arrow_head(p, QPointF(17.2, 7.0), 60.0);
      p.restore();
      p.drawLine(QPointF(3, 19), QPointF(15, 19));
      break;
    }
    case IconKind::left:
      straight_arrow(p, {20, 12}, {5, 12});
      break;
    case IconKind::right:
      straight_arrow(p, {4, 12}, {19, 12});
      break;
    case IconKind::up:
      straight_arrow(p, {12, 20}, {12, 5});
      break;
    case IconKind::down:
      straight_arrow(p, {12, 4}, {12, 19});
      break;
  }
}

}  // namespace

QIcon make_icon(IconKind kind, const QColor& ink, const QColor& accent) {
  QPixmap pixmap(48, 48);
  pixmap.setDevicePixelRatio(2.0);
  pixmap.fill(Qt::transparent);
  QPainter p(&pixmap);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(ink, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  draw(p, kind, accent);
  return QIcon(pixmap);
}
