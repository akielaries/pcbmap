#pragma once

#include <QObject>
#include <QString>
#include <memory>
#include <thread>

#include "analysis/analysis.h"

/// the preferences a solve starts from; a board's pcbmap file may override them
struct SolveOptions {
  double cell_mm = 0.5;
  double ambient_c = 25.0;
  double air_w_m2k = 11.0;
  double supply_volt = 0.0;  ///< for a supply given as a range; 0: its lowest
  bool follow_autosave = true;  ///< pick up kicad's autosave, so unsaved edits show
};

/// reads the board and runs the analysis off the ui thread
/// asking again while a run is in flight queues exactly one more run afterwards, so a
/// burst of saves ends with the newest board on screen and no pile-up
class SolveWorker : public QObject {
  Q_OBJECT

 public:
  explicit SolveWorker(QObject* parent = nullptr);
  ~SolveWorker() override;

  /// path is a .kicad_pcb, or the .kicad_pro or .pcbmap.json beside one
  void request(const QString& path, const SolveOptions& options);
  bool busy() const { return busy_; }

 signals:
  void started();
  /// board_path is the board that was read, so it can be watched
  void finished(std::shared_ptr<const pm::Analysis> analysis, const QString& board_path);
  void failed(const QString& message);

 private:
  void start();

  std::thread thread_;
  QString path_;
  SolveOptions options_;
  bool busy_ = false;
  bool again_ = false;
};
