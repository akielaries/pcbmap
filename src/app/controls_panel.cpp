#include "app/controls_panel.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>

namespace {

void clear(QLayout* layout) {
  while (QLayoutItem* item = layout->takeAt(0)) {
    delete item->widget();
    delete item;
  }
}

}  // namespace

ControlsPanel::ControlsPanel(QWidget* parent) : QWidget(parent) {
  row_ = new QHBoxLayout(this);
  row_->setContentsMargins(14, 8, 14, 8);
  row_->setSpacing(18);

  mode_row_ = new QHBoxLayout;
  mode_row_->setSpacing(0);
  row_->addLayout(mode_row_);
  modes_ = new QButtonGroup(this);
  connect(modes_, &QButtonGroup::idClicked, this, &ControlsPanel::mode_chosen);

  add_slider("spread layers", 44, &ControlsPanel::spread_changed);
  add_slider("copper", 45, &ControlsPanel::copper_changed);
  add_slider("glow", 55, &ControlsPanel::glow_changed);

  // input voltage, in tenths of a volt; only there for boards whose supply is a range
  supply_label_ = new QLabel;
  supply_ = new QSlider(Qt::Horizontal);
  supply_->setFixedWidth(110);
  supply_->setFocusPolicy(Qt::NoFocus);
  supply_->setTracking(false);  // solve when the slider is let go, not on the way
  supply_->setToolTip("input voltage to solve the supply maps at; parts that take constant power draw more "
                      "current at the low end");
  connect(supply_, &QSlider::sliderMoved, this,
          [this](int v) { supply_label_->setText(QString("supply %1 V").arg(v / 10.0, 0, 'f', 1)); });
  connect(supply_, &QSlider::valueChanged, this, [this](int v) {
    supply_label_->setText(QString("supply %1 V").arg(v / 10.0, 0, 'f', 1));
    emit supply_chosen(v / 10.0);
  });
  row_->addWidget(supply_label_);
  row_->addWidget(supply_);
  supply_label_->hide();
  supply_->hide();

  flip_ = new QPushButton("view from back");
  flip_->setCheckable(true);
  flip_->setToolTip("look at the board from the back side (F)");
  flip_->setFocusPolicy(Qt::NoFocus);
  connect(flip_, &QPushButton::toggled, this, &ControlsPanel::flip_toggled);
  row_->addWidget(flip_);

  layer_row_ = new QHBoxLayout;
  layer_row_->setSpacing(10);
  row_->addLayout(layer_row_);
  row_->addStretch(1);
}

void ControlsPanel::add_slider(const QString& label, int value, void (ControlsPanel::*changed)(float)) {
  auto* slider = new QSlider(Qt::Horizontal);
  slider->setRange(0, 100);
  slider->setValue(value);
  slider->setFixedWidth(110);
  // keep the keyboard with the 3d view so the hotkeys always work
  slider->setFocusPolicy(Qt::NoFocus);
  connect(slider, &QSlider::valueChanged, this, [this, changed](int v) { emit(this->*changed)(v / 100.0f); });
  row_->addWidget(new QLabel(label));
  row_->addWidget(slider);
  sliders_ << slider;
}

void ControlsPanel::set_amounts(int spread, int copper, int glow) {
  sliders_[0]->setValue(spread);
  sliders_[1]->setValue(copper);
  sliders_[2]->setValue(glow);
}

int ControlsPanel::spread() const { return sliders_[0]->value(); }
int ControlsPanel::copper() const { return sliders_[1]->value(); }
int ControlsPanel::glow() const { return sliders_[2]->value(); }

void ControlsPanel::set_supply(double low, double high, double now) {
  bool ranged = high > low;
  supply_label_->setVisible(ranged);
  supply_->setVisible(ranged);
  if (ranged) {
    QSignalBlocker quiet(supply_);
    supply_->setRange(qRound(low * 10), qRound(high * 10));
    supply_->setValue(qRound(now * 10));
    supply_label_->setText(QString("supply %1 V").arg(now, 0, 'f', 1));
  }
}

void ControlsPanel::nudge_spread(int steps) {
  sliders_[0]->setValue(sliders_[0]->value() + steps * 4);
}

void ControlsPanel::toggle_layer(int layer) {
  if (QLayoutItem* item = layer_row_->itemAt(layer)) {
    if (auto* box = qobject_cast<QCheckBox*>(item->widget())) {
      box->toggle();
    }
  }
}

void ControlsPanel::set_modes(const QStringList& labels, int current,
                              const QList<QPair<QString, QString>>& missing) {
  if (labels != mode_labels_ || missing != missing_) {
    mode_labels_ = labels;
    missing_ = missing;
    for (QAbstractButton* b : modes_->buttons()) {
      modes_->removeButton(b);
    }
    clear(mode_row_);
    for (int k = 0; k < labels.size(); ++k) {
      auto* button = new QPushButton(labels[k]);
      button->setCheckable(true);
      button->setFocusPolicy(Qt::NoFocus);
      button->setToolTip(QString("key %1").arg(k + 1));
      button->setProperty("map", true);
      modes_->addButton(button, k);
      mode_row_->addWidget(button);
    }
    for (const auto& [label, reason] : missing) {
      auto* button = new QPushButton(label);
      button->setEnabled(false);
      button->setToolTip(reason);
      mode_row_->addWidget(button);
    }
  }
  set_mode(current);
}

void ControlsPanel::set_mode(int index) {
  if (QAbstractButton* b = modes_->button(index)) {
    b->setChecked(true);
  }
}

void ControlsPanel::set_layers(const QStringList& names) {
  if (names == layer_names_) {
    return;
  }
  layer_names_ = names;
  clear(layer_row_);
  for (int k = 0; k < names.size(); ++k) {
    auto* box = new QCheckBox(names[k]);
    box->setToolTip(QString("show or hide this layer (Alt+%1)").arg(k + 1));
    box->setChecked(true);
    box->setFocusPolicy(Qt::NoFocus);
    connect(box, &QCheckBox::toggled, this, [this, k](bool on) { emit layer_toggled(k, on); });
    layer_row_->addWidget(box);
  }
}

void ControlsPanel::set_flipped(bool on) {
  flip_->setChecked(on);
}
