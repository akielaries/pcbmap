#pragma once

#include <QDialog>
#include <vector>

#include "analysis/analysis.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTableWidgetItem;

/// a table of the board's parts where the numbers kicad cannot know are typed in:
/// watts, amps, the supply voltage, fuse resistance
///
/// every edit is written to the board's inputs file straight away. the session watches
/// that file, so the maps follow without the dialog having to know about solving
class InputsDialog : public QDialog {
  Q_OBJECT

 public:
  explicit InputsDialog(QWidget* parent);

  /// board_path is empty when a json config is open; it carries its own numbers, so
  /// the table is shown read-only
  void show_parts(const std::vector<pm::PartRow>& parts, const QString& board_path);

 private:
  void rebuild();
  void cell_edited(QTableWidgetItem* item);
  void apply_filter();
  void guess();
  pm::PartInput& input_for(const std::string& ref);

  QLabel* intro_;
  QLineEdit* filter_;
  QCheckBox* all_;
  QPushButton* guess_;
  QTableWidget* table_;
  std::vector<pm::PartRow> parts_;
  std::vector<pm::PartInput> inputs_;  ///< what has been typed here, as stored in the file
  QString board_path_;
};
