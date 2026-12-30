#include "app/solve_worker.h"

SolveWorker::SolveWorker(QObject* parent) : QObject(parent) {}

SolveWorker::~SolveWorker() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void SolveWorker::request(const QString& path, const SolveOptions& options) {
  path_ = path;
  options_ = options;
  if (busy_) {
    again_ = true;
    return;
  }
  start();
}

void SolveWorker::start() {
  if (thread_.joinable()) {
    thread_.join();
  }
  busy_ = true;
  again_ = false;
  emit started();
  thread_ = std::thread([this, path = path_.toStdString(), options = options_] {
    std::shared_ptr<const pm::Analysis> result;
    QString board_path, error;
    try {
      pm::Config cfg = pm::config_from_path(path);
      board_path = QString::fromStdString(cfg.board_path);
      cfg.supply_volt = options.supply_volt;
      cfg.follow_autosave = options.follow_autosave;
      cfg.cell_mm = options.cell_mm;
      cfg.air = {options.ambient_c, options.air_w_m2k, options.air_w_m2k};
      // what the board's own file says wins over the preferences
      pm::apply_board_file(cfg, pm::inputs_path(cfg.board_path));
      pm::Board board = pm::open_board(cfg);
      result = std::make_shared<const pm::Analysis>(pm::analyse(board, cfg));
    } catch (const std::exception& e) {
      error = QString::fromUtf8(e.what());
    }
    // hand the result back on the ui thread
    QMetaObject::invokeMethod(this, [this, result, board_path, error] {
      busy_ = false;
      if (result) {
        emit finished(result, board_path);
      } else {
        emit failed(error);
      }
      if (again_) {
        start();
      }
    }, Qt::QueuedConnection);
  });
}
