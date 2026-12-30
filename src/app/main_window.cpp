#include "app/main_window.h"

#include <QApplication>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QStatusBar>
#include <QTimer>
#include <QTime>
#include <QVBoxLayout>

#include "app/controls_panel.h"
#include "app/inputs_dialog.h"
#include "app/legend_panel.h"
#include "app/session.h"
#include "app/stack_view.h"
#include "app/theme.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  settings_ = AppSettings::load();
  session_ = new Session(this);
  view_ = new StackView;
  controls_ = new ControlsPanel;
  legend_ = new LegendPanel;

  auto* body = new QHBoxLayout;
  body->setContentsMargins(0, 0, 0, 0);
  body->setSpacing(0);
  body->addWidget(legend_);
  body->addWidget(view_, 1);
  auto* column = new QVBoxLayout;
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(0);
  column->addWidget(controls_);
  column->addLayout(body, 1);
  auto* central = new QWidget;
  central->setLayout(column);
  setCentralWidget(central);
  resize(1500, 900);
  if (!settings_.window_geometry.isEmpty()) {
    restoreGeometry(settings_.window_geometry);
  }

  connect(controls_, &ControlsPanel::mode_chosen, this, &MainWindow::set_mode);
  connect(controls_, &ControlsPanel::spread_changed, view_, &StackView::set_spread);
  connect(controls_, &ControlsPanel::copper_changed, view_, &StackView::set_copper);
  connect(controls_, &ControlsPanel::glow_changed, view_, &StackView::set_glow);
  connect(controls_, &ControlsPanel::supply_chosen, this, &MainWindow::set_supply_volt);
  connect(controls_, &ControlsPanel::flip_toggled, view_, &StackView::set_flipped);
  connect(controls_, &ControlsPanel::layer_toggled, view_, &StackView::set_layer_visible);
  connect(view_, &StackView::flipped_changed, controls_, &ControlsPanel::set_flipped);
  connect(view_, &StackView::mode_requested, this, &MainWindow::set_mode);
  connect(view_, &StackView::spread_nudged, controls_, &ControlsPanel::nudge_spread);
  connect(view_, &StackView::layer_toggle_requested, controls_, &ControlsPanel::toggle_layer);
  connect(view_, &StackView::reload_requested, session_, &Session::reload);
  connect(view_, &StackView::probed, legend_, &LegendPanel::show_probe);

  connect(session_, &Session::ready, this, &MainWindow::show_analysis);
  connect(session_, &Session::working, this, [this] {
    statusBar()->showMessage(analysis_ ? "board changed, updating..." : "reading the board...");
    qInfo().noquote() << (analysis_ ? "solving again" : "solving") << session_->path();
  });
  connect(session_, &Session::failed, this, [this](const QString& message) {
    // keep showing the last good maps; a half-edited config should not blank the view
    statusBar()->showMessage("could not update: " + message);
    qWarning().noquote() << "could not update:" << message;
  });
  // sliders are written out as they move, so nothing is lost when the app is
  // stopped from the terminal instead of closed
  store_soon_ = new QTimer(this);
  store_soon_->setSingleShot(true);
  store_soon_->setInterval(400);
  connect(store_soon_, &QTimer::timeout, this, &MainWindow::store_view);
  for (auto moved : {&ControlsPanel::spread_changed, &ControlsPanel::copper_changed, &ControlsPanel::glow_changed}) {
    connect(controls_, moved, store_soon_, qOverload<>(&QTimer::start));
  }
  wanted_mode_ = settings_.mode;
  build_menus();
  legend_->show_map(nullptr);
  setWindowTitle("pcbmap");
  // after the connections above, so the stored slider positions reach the view
  controls_->set_amounts(settings_.spread, settings_.copper, settings_.glow);
  apply_settings();
}

void MainWindow::apply_settings() {
  const Theme& theme = theme_named(settings_.theme);
  qApp->setStyleSheet(style_sheet(theme));
  view_->set_theme(theme);
  build_toolbar();
  view_->set_wheel_reversed(settings_.reverse_zoom);
  session_->set_options({settings_.cell_mm, settings_.ambient_c, settings_.air_w_m2k, supply_volt_, settings_.follow_autosave});
}

void MainWindow::set_supply_volt(double volt) {
  supply_volt_ = volt;
  session_->set_options({settings_.cell_mm, settings_.ambient_c, settings_.air_w_m2k, supply_volt_, settings_.follow_autosave});
}

void MainWindow::open(const QString& path) {
  QString file = QFileInfo(path).absoluteFilePath();
  setWindowTitle(QFileInfo(file).fileName() + " - pcbmap");
  settings_.remember(file);
  fill_recent_menu();
  session_->open(file);
  view_->setFocus();
}

void MainWindow::open_last() {
  if (!settings_.recent.isEmpty() && QFileInfo::exists(settings_.recent.first())) {
    open(settings_.recent.first());
  }
}

void MainWindow::store_view() {
  if (!keep_settings_) {
    return;
  }
  settings_.spread = controls_->spread();
  settings_.copper = controls_->copper();
  settings_.glow = controls_->glow();
  settings_.window_geometry = saveGeometry();
  settings_.save();
}

void MainWindow::closeEvent(QCloseEvent* e) {
  store_view();
  QMainWindow::closeEvent(e);
}

void MainWindow::show_analysis(std::shared_ptr<const pm::Analysis> analysis) {
  // stay on the map the user is looking at, found by id in case the list changed
  QString keep = wanted_mode_;
  if (keep.isEmpty() && analysis_ && !analysis_->maps.empty()) {
    keep = QString::fromStdString(analysis_->maps[view_->mode()].id);
  }
  wanted_mode_.clear();
  // same board as before: work out what this refresh changed
  if (analysis_ && analysis_->config.board_path == analysis->config.board_path) {
    note_changes(*analysis_, *analysis);
  } else {
    change_log_.clear();
    legend_->show_changes(change_log_);
  }
  analysis_ = std::move(analysis);

  QStringList modes, layers;
  int current = 0;
  for (size_t k = 0; k < analysis_->maps.size(); ++k) {
    modes << QString::fromStdString(analysis_->maps[k].label);
    if (QString::fromStdString(analysis_->maps[k].id) == keep) {
      current = static_cast<int>(k);
    }
  }
  for (const std::string& name : analysis_->layers) {
    layers << QString::fromStdString(name);
  }

  view_->set_analysis(analysis_);
  controls_->set_layers(layers);
  QList<QPair<QString, QString>> missing;
  for (const auto& [label, reason] : analysis_->unavailable) {
    missing.append({QString::fromStdString(label), QString::fromStdString(reason)});
  }
  controls_->set_modes(modes, current, missing);
  if (analysis_->config.dc) {
    const pm::DcConfig& dc = *analysis_->config.dc;
    controls_->set_supply(dc.volt_min, dc.volt_max, dc.volt);
  } else {
    controls_->set_supply(0.0, 0.0, 0.0);
  }
  fill_map_menu();
  set_mode(current);
  legend_->show_report(*analysis_);
  if (inputs_ && inputs_->isVisible()) {
    show_inputs();
  }

  double total_ms = 0.0;
  for (const auto& [stage, ms] : analysis_->report.timings_ms) {
    total_ms += ms;
  }
  QString source = analysis_->unsaved ? "Showing unsaved edits from KiCad's autosave."
                                      : "Maps follow KiCad's autosave and the saved file.";
  statusBar()->showMessage(QString("%1 updated %2 (solved in %3 s). " + source)
                               .arg(QString::fromStdString(analysis_->name), QTime::currentTime().toString("HH:mm:ss"))
                               .arg(total_ms / 1000.0, 0, 'f', 1));
  if (analysis_->unsaved) {
    qInfo("read from kicad's autosave file (unsaved edits)");
  }
  log_result(total_ms);
  emit shown_result(++updates_);
}

void MainWindow::log_result(double total_ms) {
  // the same numbers the side panel shows, so a terminal next to kicad tells the story
  const pm::Report& r = analysis_->report;
  QStringList stages;
  for (const auto& [stage, ms] : r.timings_ms) {
    stages << QString("%1 %2 ms").arg(QString::fromStdString(stage)).arg(ms, 0, 'f', 0);
  }
  QStringList maps;
  for (const pm::Map& map : analysis_->maps) {
    maps << QString::fromStdString(map.id);
  }
  qInfo().noquote() << QString("solved in %1 ms (%2)").arg(total_ms, 0, 'f', 0).arg(stages.join(", "));
  qInfo().noquote() << QString("  grid %1 x %2 cells, %3 layers, maps: %4")
                           .arg(analysis_->cells.nx).arg(analysis_->cells.ny).arg(analysis_->layers.size())
                           .arg(maps.isEmpty() ? "none" : maps.join(" "));
  if (r.heat_in_w > 0.0) {
    qInfo().noquote() << QString("  heat %1 W, hottest +%2 C").arg(r.heat_in_w, 0, 'f', 2).arg(r.peak_rise_c, 0, 'f', 1);
  }
  if (r.has_dc) {
    qInfo().noquote() << QString("  supply %1 A at %2 V, worst drop %3 mV, %4 W in copper")
                             .arg(r.dc_amp, 0, 'f', 2).arg(r.supply_volt, 0, 'f', 1)
                             .arg(r.worst_drop_mv, 0, 'f', 0).arg(r.copper_heat_w, 0, 'f', 2);
  }
  for (const std::string& warning : analysis_->warnings) {
    qWarning().noquote() << "  warning:" << QString::fromStdString(warning);
  }
  for (const std::string& note : analysis_->notes) {
    qInfo().noquote() << "  note:" << QString::fromStdString(note);
  }
}

void MainWindow::set_mode(int index) {
  if (!analysis_ || index < 0 || index >= static_cast<int>(analysis_->maps.size())) {
    legend_->show_map(nullptr);
    return;
  }
  if (index != view_->mode()) {
    qInfo().noquote() << "map:" << QString::fromStdString(analysis_->maps[index].label);
  }
  settings_.mode = QString::fromStdString(analysis_->maps[index].id);
  store_soon_->start();
  view_->set_mode(index);
  controls_->set_mode(index);
  legend_->show_map(&analysis_->maps[index]);
}
