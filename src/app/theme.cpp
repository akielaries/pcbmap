#include "app/theme.h"

const std::vector<Theme>& themes() {
  // the maps are tuned to glow on a dark surface, so every theme stays on the dark
  // side of the middle; they differ in how dark and how blue
  static const std::vector<Theme> all = {
      {"Slate", "#262e39", "#303a47", "#414d5c", "#eef1f5", "#aab4c0", "#f9b24b", "#465467", "#28303b"},
      {"Steel", "#343e4b", "#404b5a", "#546172", "#f2f4f7", "#b8c1cc", "#f9b24b", "#6a788b", "#3a4452"},
      {"Graphite", "#2a2c30", "#36393e", "#484c52", "#eeeeef", "#aeb1b6", "#f9b24b", "#4b4f55", "#2b2d31"},
      {"Midnight", "#0c0f13", "#141920", "#27303b", "#e8ecf1", "#93a0ae", "#f9b24b", "#0c0f13", "#0c0f13"},
  };
  return all;
}

const Theme& theme_named(const QString& name) {
  for (const Theme& t : themes()) {
    if (t.name == name) {
      return t;
    }
  }
  return themes().front();
}

QString style_sheet(const Theme& t) {
  QString sheet = R"(
    QWidget { background: %window; color: %text; font-size: 13px; }
    QLabel[muted="true"] { color: %muted; font-size: 12px; }
    QPushButton { background: %raised; color: %muted; border: 1px solid %line; padding: 6px 12px; }
    QPushButton:checked { color: %text; border-bottom: 2px solid %accent; }
    QPushButton:disabled { color: %line; }
    QToolTip { background: %raised; color: %text; border: 1px solid %line; }
    QCheckBox { color: %muted; }
    QStatusBar { color: %muted; border-top: 1px solid %line; }
    QMenuBar { border-bottom: 1px solid %line; }
    QMenuBar::item { padding: 4px 10px; background: transparent; }
    QMenuBar::item:selected, QMenu::item:selected { background: %raised; }
    QMenu { border: 1px solid %line; }
    QMenu::item { padding: 5px 22px; }
    QMenu::item:disabled { color: %line; }
    QMenu::separator { height: 1px; background: %line; margin: 4px 0; }
    QToolBar { border: none; border-bottom: 1px solid %line; padding: 2px 8px; spacing: 2px; }
    QToolBar::separator { width: 1px; background: %line; margin: 4px 6px; }
    QToolButton { border: 1px solid transparent; padding: 3px; }
    QToolButton:hover { background: %raised; border: 1px solid %line; }
    QTableWidget { background: %raised; gridline-color: %line; border: 1px solid %line; }
    QTableWidget::item:selected { background: %line; }
    QHeaderView::section { background: %window; color: %muted; border: none; border-bottom: 1px solid %line; padding: 5px; }
    QTextBrowser { color: %muted; font-size: 12px; }
    QLineEdit { background: %raised; border: 1px solid %line; padding: 4px 6px; }
    QComboBox, QDoubleSpinBox { background: %raised; border: 1px solid %line; padding: 3px 6px; }
  )";
  sheet.replace("%window", t.window.name());
  sheet.replace("%raised", t.raised.name());
  sheet.replace("%line", t.line.name());
  sheet.replace("%text", t.text.name());
  sheet.replace("%muted", t.muted.name());
  sheet.replace("%accent", t.accent.name());
  return sheet;
}
