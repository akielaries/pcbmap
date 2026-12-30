// the icon bar under the menus, laid out like the one in kicad's 3d viewer:
// file things, zoom, turning about each axis, flip, moving

#include <QToolBar>

#include "app/icons.h"
#include "app/main_window.h"
#include "app/session.h"
#include "app/stack_view.h"
#include "app/theme.h"

void MainWindow::build_toolbar() {
  // rebuilt from scratch whenever the theme changes, since the icons carry its colours
  if (!toolbar_) {
    toolbar_ = addToolBar("Tools");
    toolbar_->setMovable(false);
    toolbar_->setIconSize(QSize(24, 24));
  }
  toolbar_->clear();
  const Theme& theme = theme_named(settings_.theme);
  auto add = [&](IconKind kind, const QString& tip, auto&& action) {
    QAction* a = toolbar_->addAction(make_icon(kind, theme.text, theme.accent), tip, this, action);
    a->setToolTip(tip);
  };
  auto key = [this](int k, bool shift = false) { return [this, k, shift] { view_->press(k, shift); }; };
  auto turn = [this](char axis, float degrees) { return [this, axis, degrees] { view_->turn(axis, degrees); }; };

  add(IconKind::open, "Open a board (Ctrl+O)", [this] { choose_file(); });
  add(IconKind::reload, "Reload the board (F5)", [this] { session_->reload(); });
  add(IconKind::copy, "Copy the 3D image to the clipboard (Ctrl+C)", [this] { copy_image(); });
  add(IconKind::save_image, "Export image (Ctrl+E)", [this] { export_image(); });
  toolbar_->addSeparator();
  add(IconKind::zoom_in, "Zoom in (+)", key(Qt::Key_Plus));
  add(IconKind::zoom_out, "Zoom out (-)", key(Qt::Key_Minus));
  add(IconKind::zoom_fit, "Back to the starting view (Home)", key(Qt::Key_Home));
  toolbar_->addSeparator();
  add(IconKind::turn_x_cw, "Turn about X, clockwise", turn('x', -10.0f));
  add(IconKind::turn_x_ccw, "Turn about X, counterclockwise", turn('x', 10.0f));
  toolbar_->addSeparator();
  add(IconKind::turn_y_cw, "Turn about Y, clockwise", turn('y', -10.0f));
  add(IconKind::turn_y_ccw, "Turn about Y, counterclockwise", turn('y', 10.0f));
  toolbar_->addSeparator();
  add(IconKind::turn_z_cw, "Turn about Z, clockwise (Shift+R)", turn('z', -10.0f));
  add(IconKind::turn_z_ccw, "Turn about Z, counterclockwise (R)", turn('z', 10.0f));
  toolbar_->addSeparator();
  add(IconKind::flip, "Flip the board over (F)", key(Qt::Key_F));
  toolbar_->addSeparator();
  add(IconKind::left, "Move left (Left)", key(Qt::Key_Left));
  add(IconKind::right, "Move right (Right)", key(Qt::Key_Right));
  add(IconKind::up, "Move up (Up)", key(Qt::Key_Up));
  add(IconKind::down, "Move down (Down)", key(Qt::Key_Down));
  toolbar_->addSeparator();
  add(IconKind::inputs, "Part inputs: watts, amps, supply (Ctrl+I)", [this] { show_inputs(); });
  add(IconKind::preferences, "Preferences (Ctrl+,)", [this] { show_preferences(); });
}
