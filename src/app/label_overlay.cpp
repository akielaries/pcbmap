#include "app/label_overlay.h"

#include <QPainter>

LabelOverlay::LabelOverlay(QWidget* parent) : QWidget(parent) {
  // look-through and click-through: the view underneath keeps the mouse
  setAttribute(Qt::WA_TransparentForMouseEvents);
  setAttribute(Qt::WA_NoSystemBackground);
  setAttribute(Qt::WA_TranslucentBackground);
}

void LabelOverlay::set_labels(std::vector<Label> labels) {
  labels_ = std::move(labels);
  update();
}

void LabelOverlay::set_color(const QColor& color) {
  color_ = color;
  update();
}

void LabelOverlay::paintEvent(QPaintEvent*) {
  QPainter painter(this);
  painter.setPen(color_);
  for (const Label& label : labels_) {
    // right-aligned, ending just left of the anchor point
    QRectF box(label.at.x() - 208.0, label.at.y() - 10.0, 200.0, 20.0);
    painter.drawText(box, Qt::AlignRight | Qt::AlignVCenter, label.text);
  }
}
