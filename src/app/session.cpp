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
            // the board and its pcbmap file: editing a part's watts should refresh the
            // maps just like a board save does. the file may not exist yet, the folder
            // watch notices when the inputs table first writes it
            QStringList files{board_path, QString::fromStdString(pm::inputs_path(board_path.toStdString()))};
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
