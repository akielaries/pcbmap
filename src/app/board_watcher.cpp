#include "app/board_watcher.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>

BoardWatcher::BoardWatcher(QObject* parent) : QObject(parent) {
  quiet_.setSingleShot(true);
  quiet_.setInterval(300);
  connect(&quiet_, &QTimer::timeout, this, &BoardWatcher::settle);
  connect(&watcher_, &QFileSystemWatcher::fileChanged, this, [this] { quiet_.start(); });
  connect(&watcher_, &QFileSystemWatcher::directoryChanged, this, [this] { quiet_.start(); });
}

void BoardWatcher::watch(const QStringList& files) {
  if (files == files_) {
    return;
  }
  if (!watcher_.files().isEmpty()) {
    watcher_.removePaths(watcher_.files());
  }
  if (!watcher_.directories().isEmpty()) {
    watcher_.removePaths(watcher_.directories());
  }
  files_ = files;
  hashes_.clear();
  for (const QString& file : files_) {
    watcher_.addPath(file);
    watcher_.addPath(QFileInfo(file).absolutePath());
    hashes_[file] = hash_of(file);
  }
}

void BoardWatcher::settle() {
  bool any = false;
  for (const QString& file : files_) {
    // a replaced file drops out of the watch list; put it back
    if (!watcher_.files().contains(file) && QFileInfo::exists(file)) {
      watcher_.addPath(file);
    }
    QByteArray now = hash_of(file);
    // a board that is briefly missing is mid-save and not news. kicad's autosave file
    // going away is: the edits were saved or thrown away, so the saved board counts again
    bool may_vanish = QFileInfo(file).fileName().startsWith("_autosave-");
    if ((!now.isEmpty() || may_vanish) && now != hashes_.value(file)) {
      hashes_[file] = now;
      any = true;
    }
  }
  if (any) {
    emit changed();
  }
}

QByteArray BoardWatcher::hash_of(const QString& file) {
  QFile f(file);
  if (!f.open(QIODevice::ReadOnly)) {
    return {};
  }
  QCryptographicHash hash(QCryptographicHash::Md5);
  hash.addData(&f);
  return hash.result();
}
