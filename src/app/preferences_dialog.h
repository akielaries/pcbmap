#pragma once

#include <QDialog>

#include "app/app_settings.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;

/// the few knobs worth exposing: solver grid, cooling assumptions, wheel direction
class PreferencesDialog : public QDialog {
  Q_OBJECT

 public:
  PreferencesDialog(const AppSettings& current, QWidget* parent);

  /// copies the dialog's values into settings; other fields are left alone
  void apply_to(AppSettings& settings) const;

 private:
  QComboBox* theme_;
  QComboBox* cell_;
  QDoubleSpinBox* ambient_;
  QDoubleSpinBox* air_;
  QCheckBox* reverse_zoom_;
  QCheckBox* follow_autosave_;
};
