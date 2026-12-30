#pragma once

#include <QMainWindow>
#include <memory>

#include "analysis/analysis.h"
#include "app/app_settings.h"

class ControlsPanel;
class InputsDialog;
class LegendPanel;
class QMenu;
class QTimer;
class QToolBar;
class Session;
class StackView;

class MainWindow : public QMainWindow {
  Q_OBJECT

 public:
  explicit MainWindow(QWidget* parent = nullptr);

  void open(const QString& path);
  /// reopens the board from last time, if there was one
  void open_last();
  /// pick a map by its id (heat, current, drop, xtalk) once results are in
  void prefer_mode(const QString& id) { wanted_mode_ = id; }
  /// scripted runs (screenshots) leave the stored settings alone
  void keep_settings(bool on) { keep_settings_ = on; }
  StackView* view() const { return view_; }
  /// where in a ranged supply to solve; the slider in the controls bar does the same
  void set_supply_volt(double volt);
  /// opens the part inputs table (also used for the documentation screenshots)
  InputsDialog* inputs();

 signals:
  void shown_result(int count);  ///< count-th time results reached the screen

 protected:
  void closeEvent(QCloseEvent* e) override;

 private:
  void show_analysis(std::shared_ptr<const pm::Analysis> analysis);
  void set_mode(int index);
  void apply_settings();
  void store_view();
  void log_result(double total_ms);

  // main_window_menus.cpp
  void build_menus();
  void fill_recent_menu();
  void fill_map_menu();

  // main_window_toolbar.cpp
  void build_toolbar();

  // main_window_actions.cpp
  void copy_image();
  void set_theme(const QString& name);
  void choose_file();
  void export_image();
  void export_report();
  void export_settings();
  void import_inputs();
  void show_inputs();
  void note_changes(const pm::Analysis& before, const pm::Analysis& after);
  void show_preferences();
  void show_controls();
  void show_about();
  QString export_name(const QString& suffix) const;
  void write_text(const QString& title, const QString& filter, const QString& suffix, const std::string& text);

  Session* session_;
  StackView* view_;
  ControlsPanel* controls_;
  LegendPanel* legend_;
  QMenu* recent_menu_ = nullptr;
  QMenu* map_menu_ = nullptr;
  QMenu* theme_menu_ = nullptr;
  QToolBar* toolbar_ = nullptr;
  InputsDialog* inputs_ = nullptr;
  QStringList change_log_;  ///< html blocks, newest first
  AppSettings settings_;
  std::shared_ptr<const pm::Analysis> analysis_;
  QString wanted_mode_;
  QTimer* store_soon_ = nullptr;  ///< writes the settings a moment after the last change
  bool keep_settings_ = true;
  double supply_volt_ = 0.0;  ///< chosen with the slider; 0: the low end of the range
  int updates_ = 0;
};
