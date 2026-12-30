// the menu bar, with the same headings as kicad's 3d viewer: file, edit, view, preferences, help
// view entries show the key that does the same thing; the keys themselves are handled
// by the 3d view, so there is one place that defines what each one does

#include <QApplication>
#include <QFileInfo>
#include <QMenuBar>

#include "app/main_window.h"
#include "app/session.h"
#include "app/stack_view.h"
#include "app/theme.h"

void MainWindow::build_menus() {
  QMenu* file = menuBar()->addMenu("&File");
  file->addAction("&Open...", QKeySequence::Open, this, &MainWindow::choose_file);
  recent_menu_ = file->addMenu("Open &Recent");
  file->addAction("Re&load\tF5", session_, &Session::reload);
  file->addSeparator();
  file->addAction("I&mport Inputs...", this, &MainWindow::import_inputs);
  file->addAction("Export &Image...", QKeySequence("Ctrl+E"), this, &MainWindow::export_image);
  file->addAction("Export Re&port...", this, &MainWindow::export_report);
  file->addAction("Export &Settings as JSON...", this, &MainWindow::export_settings);
  file->addSeparator();
  file->addAction("&Quit", QKeySequence::Quit, qApp, &QApplication::quit);
  fill_recent_menu();

  QMenu* edit = menuBar()->addMenu("&Edit");
  edit->addAction("Part &Inputs...", QKeySequence("Ctrl+I"), this, &MainWindow::show_inputs);
  edit->addSeparator();
  edit->addAction("&Copy 3D Image", QKeySequence::Copy, this, &MainWindow::copy_image);

  QMenu* view = menuBar()->addMenu("&View");
  map_menu_ = view->addMenu("&Map");
  auto key = [&](const QString& text, int k, bool shift = false) {
    view->addAction(text, this, [this, k, shift] { view_->press(k, shift); });
  };
  key("&Flip Board\tF", Qt::Key_F);
  key("&Home View\tHome", Qt::Key_Home);
  view->addSeparator();
  key("&Top\tZ", Qt::Key_Z);
  key("&Bottom\tShift+Z", Qt::Key_Z, true);
  key("F&ront\tY", Qt::Key_Y);
  key("Bac&k\tShift+Y", Qt::Key_Y, true);
  key("Ri&ght\tX", Qt::Key_X);
  key("&Left\tShift+X", Qt::Key_X, true);
  view->addSeparator();
  key("Zoom &In\t+", Qt::Key_Plus);
  key("Zoom &Out\t-", Qt::Key_Minus);

  QMenu* prefs = menuBar()->addMenu("&Preferences");
  prefs->addAction("&Preferences...", QKeySequence("Ctrl+,"), this, &MainWindow::show_preferences);
  theme_menu_ = prefs->addMenu("&Colours");
  for (const Theme& t : themes()) {
    theme_menu_->addAction(t.name, this, [this, name = t.name] { set_theme(name); });
  }

  QMenu* help = menuBar()->addMenu("&Help");
  help->addAction("&Controls", QKeySequence::HelpContents, this, &MainWindow::show_controls);
  help->addAction("&About pcbmap", this, &MainWindow::show_about);
}

void MainWindow::fill_recent_menu() {
  recent_menu_->clear();
  for (const QString& file : settings_.recent) {
    recent_menu_->addAction(QFileInfo(file).fileName(), this, [this, file] { open(file); })->setToolTip(file);
  }
  recent_menu_->setToolTipsVisible(true);
  recent_menu_->setEnabled(!settings_.recent.isEmpty());
}

void MainWindow::fill_map_menu() {
  map_menu_->clear();
  for (size_t k = 0; analysis_ && k < analysis_->maps.size(); ++k) {
    QString label = QString::fromStdString(analysis_->maps[k].label);
    int index = static_cast<int>(k);
    map_menu_->addAction(QString("%1\t%2").arg(label).arg(k + 1), this, [this, index] { set_mode(index); });
  }
  map_menu_->setEnabled(!map_menu_->isEmpty());
}
