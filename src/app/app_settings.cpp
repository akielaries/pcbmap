#include "app/app_settings.h"

#include <QFileInfo>
#include <QSettings>

AppSettings AppSettings::load() {
  QSettings store;
  AppSettings s;
  s.cell_mm = store.value("solve/cell_mm", s.cell_mm).toDouble();
  s.ambient_c = store.value("solve/ambient_c", s.ambient_c).toDouble();
  s.air_w_m2k = store.value("solve/air_w_m2k", s.air_w_m2k).toDouble();
  s.theme = store.value("view/theme", s.theme).toString();
  s.follow_autosave = store.value("solve/follow_autosave", s.follow_autosave).toBool();
  s.reverse_zoom = store.value("view/reverse_zoom", s.reverse_zoom).toBool();
  s.spread = store.value("view/spread", s.spread).toInt();
  s.copper = store.value("view/copper", s.copper).toInt();
  s.glow = store.value("view/glow", s.glow).toInt();
  s.mode = store.value("view/mode").toString();
  // files that are gone, and configs of the old kind, are of no use in the list
  for (const QString& file : store.value("recent").toStringList()) {
    if (QFileInfo::exists(file) && (!file.endsWith(".json") || file.endsWith(".pcbmap.json"))) {
      s.recent << file;
    }
  }
  s.window_geometry = store.value("window/geometry").toByteArray();
  return s;
}

void AppSettings::save() const {
  QSettings store;
  store.setValue("solve/cell_mm", cell_mm);
  store.setValue("solve/ambient_c", ambient_c);
  store.setValue("solve/air_w_m2k", air_w_m2k);
  store.setValue("view/theme", theme);
  store.setValue("solve/follow_autosave", follow_autosave);
  store.setValue("view/reverse_zoom", reverse_zoom);
  store.setValue("view/spread", spread);
  store.setValue("view/copper", copper);
  store.setValue("view/glow", glow);
  store.setValue("view/mode", mode);
  store.setValue("recent", recent);
  store.setValue("window/geometry", window_geometry);
}

void AppSettings::remember(const QString& file) {
  recent.removeAll(file);
  recent.prepend(file);
  while (recent.size() > 8) {
    recent.removeLast();
  }
}
