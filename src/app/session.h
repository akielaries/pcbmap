#pragma once

#include <QObject>
#include <QString>
#include <memory>

#include "analysis/analysis.h"
#include "app/board_watcher.h"
#include "app/solve_worker.h"

/// one open board: keeps it analysed and re-analysed as its files change on disk
class Session : public QObject {
  Q_OBJECT

 public:
  explicit Session(QObject* parent = nullptr);

  /// path is a .kicad_pcb, or the .kicad_pro or .pcbmap.json beside one
  void open(const QString& path);
  void reload();
  /// new defaults take effect with the next solve, which this starts
  void set_options(const SolveOptions& options);
  const QString& path() const { return path_; }

 signals:
  void working();
  void ready(std::shared_ptr<const pm::Analysis> analysis);
  void failed(const QString& message);

 private:
  QString path_;
  QStringList watched_;
  SolveOptions options_;
  BoardWatcher watcher_;
  SolveWorker worker_;
};
