#include "app/session.h"

#include <QFileInfo>

Session::Session(QObject* parent) : QObject(parent) {
  connect(&watcher_, &BoardWatcher::changed, this, [this] {
    qInfo("a watched file changed on disk");
    reload();
  });
  connect(&worker_, &SolveWorker::started, this, &Session::working);
  connect(&worker_, &SolveWorker::failed, this, &Session::failed);
  connect(&worker_, &SolveWorker::finished, this,
          [this](std::shared_ptr<const pm::Analysis> analysis, const QString& board_path) {
            // watch the config as well as the board it names: editing a load or a
            // part's watts should refresh the maps just like a board save does
            QStringList files{path_};
            if (QFileInfo(board_path) != QFileInfo(path_)) {
              files << board_path;
            }
            // and the inputs file beside a board opened directly; it may not exist yet,
            // the folder watch notices when the inputs table first writes it
            if (analysis->config.from_board) {
              files << QString::fromStdString(pm::inputs_path(board_path.toStdString()));
            }
            // kicad's autosave of the board appears a few seconds after an unsaved edit
            files << QString::fromStdString(pm::autosave_path(board_path.toStdString()));
            if (files != watched_) {
              watched_ = files;
              qInfo().noquote() << "watching:" << files.join(", ");
            }
            watcher_.watch(files);
            emit ready(std::move(analysis));
          });
}

void Session::open(const QString& path) {
  path_ = QFileInfo(path).absoluteFilePath();
  watcher_.watch({path_});
  reload();
}

void Session::reload() {
  if (!path_.isEmpty()) {
    worker_.request(path_, options_);
  }
}

void Session::set_options(const SolveOptions& options) {
  options_ = options;
  reload();
}
