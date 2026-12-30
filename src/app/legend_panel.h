#pragma once

#include <QWidget>

#include "analysis/analysis.h"

class QLabel;
class QTextBrowser;
class RampBar;

/// the explanation beside the picture: what the map means in one sentence, its colour
/// scale, the value under the mouse, the headline numbers and what recent edits changed
class LegendPanel : public QWidget {
  Q_OBJECT

 public:
  explicit LegendPanel(QWidget* parent = nullptr);

  void show_map(const pm::Map* map);
  void show_report(const pm::Analysis& analysis);
  void show_probe(const QString& text);
  /// html blocks, one per refresh, newest first
  void show_changes(const QStringList& entries);

 private:
  QLabel* note_;
  RampBar* ramp_;
  QLabel* low_;
  QLabel* mid_;
  QLabel* high_;
  QLabel* unit_;
  QLabel* probe_;
  QLabel* report_;
  QTextBrowser* changes_;
};
