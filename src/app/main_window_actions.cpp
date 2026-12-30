// what the menu entries do: open, the exports, preferences, help

#include <QClipboard>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMessageBox>
#include <QStatusBar>
#include <QTime>

#include "analysis/changes.h"
#include "app/legend_panel.h"
#include "app/inputs_dialog.h"
#include "app/main_window.h"
#include "app/preferences_dialog.h"
#include "app/session.h"
#include "app/stack_view.h"
#include "config/auto_config.h"

void MainWindow::choose_file() {
  QString start = settings_.recent.isEmpty() ? QString() : QFileInfo(settings_.recent.first()).absolutePath();
  QString file = QFileDialog::getOpenFileName(
      this, "Open board", start, "Boards and configs (*.kicad_pcb *.kicad_pro *.json);;All files (*)");
  if (!file.isEmpty()) {
    open(file);
  }
}

QString MainWindow::export_name(const QString& suffix) const {
  // next to the board, named after it and what is on screen: backplane_heat.png
  QFileInfo board(session_->path());
  QString name = board.completeBaseName();
  if (analysis_ && !analysis_->maps.empty() && suffix == ".png") {
    name += "_" + QString::fromStdString(analysis_->maps[view_->mode()].id);
  }
  return board.absolutePath() + "/" + name + suffix;
}

void MainWindow::export_image() {
  if (!analysis_) {
    return;
  }
  QString file = QFileDialog::getSaveFileName(this, "Export image", export_name(".png"), "PNG image (*.png)");
  if (file.isEmpty()) {
    return;
  }
  // the whole window, so the picture carries its legend and numbers with it
  bool ok = grab().save(file);
  statusBar()->showMessage(ok ? "saved " + file : "could not write " + file);
}

void MainWindow::copy_image() {
  // just the 3d picture, like kicad's "copy 3d image"
  QGuiApplication::clipboard()->setImage(view_->grabFramebuffer());
  statusBar()->showMessage("image copied to the clipboard");
}

void MainWindow::set_theme(const QString& name) {
  settings_.theme = name;
  settings_.save();
  apply_settings();
}

void MainWindow::write_text(const QString& title, const QString& filter, const QString& suffix,
                            const std::string& text) {
  QString file = QFileDialog::getSaveFileName(this, title, export_name(suffix), filter);
  if (file.isEmpty()) {
    return;
  }
  QFile out(file);
  bool ok = out.open(QIODevice::WriteOnly | QIODevice::Text) && out.write(text.data(), text.size()) >= 0;
  statusBar()->showMessage(ok ? "saved " + file : "could not write " + file);
}

void MainWindow::export_report() {
  if (analysis_) {
    write_text("Export report", "Text (*.txt)", "_report.txt", pm::format_report(*analysis_));
  }
}

void MainWindow::export_settings() {
  // everything pcbmap worked out from the board, as a config that can be edited
  // and opened instead of the board
  if (analysis_) {
    write_text("Export settings", "JSON config (*.json)", "_config.json", pm::config_to_json(analysis_->config));
  }
}

InputsDialog* MainWindow::inputs() {
  show_inputs();
  return inputs_;
}

void MainWindow::show_inputs() {
  if (!inputs_) {
    inputs_ = new InputsDialog(this);
  }
  if (analysis_) {
    // only a board opened directly takes typed inputs
    bool direct = analysis_->config.from_board;
    inputs_->show_parts(analysis_->part_rows, direct ? QString::fromStdString(analysis_->config.board_path) : QString());
  }
  inputs_->show();
  inputs_->raise();
}

void MainWindow::note_changes(const pm::Analysis& before, const pm::Analysis& after) {
  std::vector<std::string> lines = pm::describe_changes(before, after);
  if (lines.empty()) {
    return;
  }
  QString block = "<b>" + QTime::currentTime().toString("HH:mm:ss") + "</b>";
  qInfo("changes:");
  for (const std::string& line : lines) {
    block += "<br>&nbsp;&nbsp;" + QString::fromStdString(line).toHtmlEscaped();
    qInfo().noquote() << " " << QString::fromStdString(line);
  }
  change_log_.prepend(block + "<br>");
  while (change_log_.size() > 30) {
    change_log_.removeLast();
  }
  legend_->show_changes(change_log_);
  statusBar()->showMessage(QString::fromStdString(lines.front()));
}

void MainWindow::show_preferences() {
  PreferencesDialog dialog(settings_, this);
  if (dialog.exec() == QDialog::Accepted) {
    dialog.apply_to(settings_);
    settings_.save();
    apply_settings();
  }
}

void MainWindow::show_controls() {
  QMessageBox::information(
      this, "Controls",
      "<table cellpadding='3'>"
      "<tr><td>left drag</td><td>turn the stack</td></tr>"
      "<tr><td>middle or right drag</td><td>move it</td></tr>"
      "<tr><td>wheel</td><td>zoom</td></tr>"
      "<tr><td>shift + wheel</td><td>move up / down</td></tr>"
      "<tr><td>ctrl + wheel</td><td>move left / right</td></tr>"
      "<tr><td>middle click, Space</td><td>turn around the point under the mouse</td></tr>"
      "<tr><td>F</td><td>flip the board over</td></tr>"
      "<tr><td>Z, Y, X</td><td>top, front, right view (with shift: the opposite side)</td></tr>"
      "<tr><td>R</td><td>turn the board (with shift: the other way)</td></tr>"
      "<tr><td>arrows, + and -</td><td>move and zoom in steps</td></tr>"
      "<tr><td>Home</td><td>back to the starting view</td></tr>"
      "<tr><td>1 to 9</td><td>pick a map</td></tr>"
      "<tr><td>alt + wheel</td><td>spread the layers apart or together</td></tr>"
      "<tr><td>alt + 1 to 9</td><td>show or hide a layer</td></tr>"
      "<tr><td>F5</td><td>reload the board</td></tr>"
      "</table>");
}

void MainWindow::show_about() {
  QMessageBox::about(this, "About pcbmap",
                     "<b>pcbmap</b><br>Heat, supply and crosstalk maps on the copper of a KiCad board.<br><br>"
                     "A layered model for finding hot spots and comparing layouts, good to about +/-25 percent "
                     "on temperature rise. Not a sign-off tool.");
}
