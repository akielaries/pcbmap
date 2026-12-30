#pragma once

#include <QByteArray>
#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QTimer>

/// tells us when one of the watched files has really changed on disk
//
/// kicad saves by writing a new file and renaming it over the old one, which makes a
/// plain file watch lose track. so the folders are watched too, events are allowed to
/// settle for a moment, and a content hash decides whether anything actually changed
class BoardWatcher : public QObject {
  Q_OBJECT

 public:
  explicit BoardWatcher(QObject* parent = nullptr);

  /// replaces the set of watched files
  void watch(const QStringList& files);

 signals:
  void changed();

 private:
  void settle();
  static QByteArray hash_of(const QString& file);

  QFileSystemWatcher watcher_;
  QTimer quiet_;
  QStringList files_;
  QHash<QString, QByteArray> hashes_;
};
