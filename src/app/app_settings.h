#pragma once

#include <QByteArray>
#include <QStringList>

/// what the app remembers between runs (stored with QSettings, per user)
struct AppSettings {
  /// used for boards opened without a json config; a config's own values win
  double cell_mm = 0.5;
  double ambient_c = 25.0;
  double air_w_m2k = 11.0;  ///< cooling per face; 11 is still air

  QString theme = "Slate";    ///< see app/theme.h
  bool reverse_zoom = false;  ///< wheel direction
  bool follow_autosave = true;  ///< show unsaved edits from kicad's autosave file
  int spread = 44, copper = 45, glow = 55;  ///< the three view sliders, 0..100

  QStringList recent;  ///< most recent first
  QByteArray window_geometry;

  static AppSettings load();
  void save() const;
  /// puts a file at the top of the recent list
  void remember(const QString& file);
};
