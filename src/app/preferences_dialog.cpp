#include "app/preferences_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>

#include "app/theme.h"

PreferencesDialog::PreferencesDialog(const AppSettings& current, QWidget* parent) : QDialog(parent) {
  setWindowTitle("Preferences");
  auto* form = new QFormLayout(this);

  theme_ = new QComboBox;
  for (const Theme& t : themes()) {
    theme_->addItem(t.name);
  }
  theme_->setCurrentText(theme_named(current.theme).name);
  form->addRow("Colours", theme_);

  cell_ = new QComboBox;
  cell_->addItem("1.0 mm (fastest)", 1.0);
  cell_->addItem("0.5 mm (default)", 0.5);
  cell_->addItem("0.25 mm (finer, about 4x slower)", 0.25);
  int index = cell_->findData(current.cell_mm);
  cell_->setCurrentIndex(index >= 0 ? index : 1);
  form->addRow("Grid cell", cell_);

  ambient_ = new QDoubleSpinBox;
  ambient_->setRange(-40.0, 125.0);
  ambient_->setSuffix(" C");
  ambient_->setValue(current.ambient_c);
  form->addRow("Ambient temperature", ambient_);

  air_ = new QDoubleSpinBox;
  air_->setRange(1.0, 200.0);
  air_->setSuffix(" W/m2K");
  air_->setValue(current.air_w_m2k);
  air_->setToolTip("how well each face sheds heat: about 11 in still air, 25 to 50 with a fan");
  form->addRow("Cooling per face", air_);

  reverse_zoom_ = new QCheckBox("Reverse wheel zoom direction");
  reverse_zoom_->setChecked(current.reverse_zoom);
  form->addRow(reverse_zoom_);

  follow_autosave_ = new QCheckBox("Show unsaved edits (follow KiCad's autosave file)");
  follow_autosave_->setToolTip("KiCad writes _autosave-NAME.kicad_pcb beside the board a few seconds after an "
                               "edit. With this on, the maps update from it without waiting for a save.");
  follow_autosave_->setChecked(current.follow_autosave);
  form->addRow(follow_autosave_);

  auto* hint = new QLabel("Grid and cooling apply to boards opened directly. A JSON config keeps its own values.");
  hint->setProperty("muted", true);
  hint->setWordWrap(true);
  form->addRow(hint);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  form->addRow(buttons);
}

void PreferencesDialog::apply_to(AppSettings& settings) const {
  settings.theme = theme_->currentText();
  settings.cell_mm = cell_->currentData().toDouble();
  settings.ambient_c = ambient_->value();
  settings.air_w_m2k = air_->value();
  settings.reverse_zoom = reverse_zoom_->isChecked();
  settings.follow_autosave = follow_autosave_->isChecked();
}
