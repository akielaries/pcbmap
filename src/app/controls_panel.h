#pragma once

#include <QStringList>
#include <QWidget>

class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QSlider;

/// the bar across the top: which map, how the stack is drawn, which layers show
class ControlsPanel : public QWidget {
  Q_OBJECT

 public:
  explicit ControlsPanel(QWidget* parent = nullptr);

  /// rebuilds the mode buttons and layer boxes when a board brings different ones
  /// missing: label and reason pairs, shown as greyed-out buttons that explain themselves
  void set_modes(const QStringList& labels, int current, const QList<QPair<QString, QString>>& missing = {});
  /// keyboard and wheel shortcuts land here so the widgets stay in step
  void nudge_spread(int steps);
  void toggle_layer(int layer);
  void set_layers(const QStringList& names);
  void set_mode(int index);
  void set_flipped(bool on);
  /// shows the input voltage slider when the supply is a range, hides it otherwise
  void set_supply(double low, double high, double now);
  /// slider positions, 0..100 each
  void set_amounts(int spread, int copper, int glow);
  int spread() const;
  int copper() const;
  int glow() const;

 signals:
  void mode_chosen(int index);
  void supply_chosen(double volt);  ///< the slider was let go at this voltage
  void spread_changed(float amount);
  void copper_changed(float amount);
  void glow_changed(float amount);
  void flip_toggled(bool on);
  void layer_toggled(int layer, bool on);

 private:
  void add_slider(const QString& label, int value, void (ControlsPanel::*changed)(float));

  QHBoxLayout* row_ = nullptr;
  QHBoxLayout* mode_row_ = nullptr;
  QHBoxLayout* layer_row_ = nullptr;
  QButtonGroup* modes_ = nullptr;
  QPushButton* flip_ = nullptr;
  QSlider* supply_ = nullptr;
  QLabel* supply_label_ = nullptr;
  QList<QSlider*> sliders_;
  QStringList mode_labels_, layer_names_;
  QList<QPair<QString, QString>> missing_;
};
