#pragma once

#include <QColor>
#include <QPointF>
#include <QString>
#include <QWidget>
#include <vector>

/// text drawn over the 3d view (the layer names)
/// a plain widget on top of the gl one: mixing qt's painter into the gl drawing itself
/// turned out not to draw anything with a core profile context
class LabelOverlay : public QWidget {
 public:
  struct Label {
    QPointF at;  ///< the text ends just left of this point
    QString text;
  };

  explicit LabelOverlay(QWidget* parent);
  void set_labels(std::vector<Label> labels);
  void set_color(const QColor& color);

 protected:
  void paintEvent(QPaintEvent* e) override;

 private:
  std::vector<Label> labels_;
  QColor color_{"#aab4c0"};
};
