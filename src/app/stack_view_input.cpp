// mouse and keyboard for the stack view
// the moves copy kicad's 3d viewer (its defaults), down to the timing of the glides

#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>

#include "app/stack_view.h"

namespace {

// kicad's camera speeds are 2, 3 and 8 "per second": the glide lasts one over that
constexpr float kViewGlide = 0.5f;
constexpr float kZoomGlide = 1.0f / 3.0f;
constexpr float kStepGlide = 0.125f;

QString format_value(double v) {
  double a = std::abs(v);
  return QString::number(v, 'f', a >= 100.0 ? 0 : a >= 10.0 ? 1 : 2);
}

}  // namespace

void StackView::glide(const CameraPose& target, float seconds, bool smooth) {
  camera_.glide_to(target, seconds, smooth);
  frame_clock_.restart();
  frames_.start();
}

void StackView::next_frame() {
  float dt = static_cast<float>(frame_clock_.restart()) / 1000.0f;
  if (!camera_.advance(dt)) {
    frames_.stop();
  }
  camera_changed();
}

void StackView::camera_changed() {
  // the "view from back" button follows the camera however the board got turned
  if (camera_.flipped() != reported_flipped_) {
    reported_flipped_ = camera_.flipped();
    emit flipped_changed(reported_flipped_);
  }
  update();
}

void StackView::mousePressEvent(QMouseEvent* e) {
  last_mouse_ = e->position();
  press_mouse_ = e->position();
  setFocus();
}

void StackView::mouseMoveEvent(QMouseEvent* e) {
  QPointF from = last_mouse_;
  last_mouse_ = e->position();
  if (camera_.gliding()) {
    return;  // like kicad: the mouse waits until the glide is over
  }
  if (e->buttons() & Qt::LeftButton) {
    camera_.drag_turn(from, e->position());
    camera_changed();
  } else if (e->buttons() & (Qt::MiddleButton | Qt::RightButton)) {
    camera_.drag_pan(e->position() - from);
    camera_changed();
  } else {
    probe_at(e->position());
  }
}

void StackView::mouseReleaseEvent(QMouseEvent* e) {
  // a middle click without a drag picks the point to turn around
  bool clicked = (e->position() - press_mouse_).manhattanLength() < 4.0;
  if (e->button() == Qt::MiddleButton && clicked) {
    set_pivot_at(e->position());
  }
}

void StackView::wheelEvent(QWheelEvent* e) {
  if (camera_.gliding()) {
    return;
  }
  QPoint turn = e->angleDelta();
  // some platforms report shift + wheel as a sideways wheel; treat both the same
  int notches = turn.y() != 0 ? turn.y() : turn.x();
  if (notches == 0) {
    return;
  }
  float step = (notches > 0 ? 1.0f : -1.0f) * 0.08f * static_cast<float>(height());
  if (e->modifiers() & Qt::AltModifier) {
    // our own addition: pull the layers apart or push them together
    emit spread_nudged(notches > 0 ? 1 : -1);
    return;
  }
  if (e->modifiers() & Qt::ShiftModifier) {
    camera_.pan_by(0.0f, step);  // scroll up and down
  } else if (e->modifiers() & Qt::ControlModifier) {
    camera_.pan_by(step, 0.0f);  // scroll left and right
  } else {
    camera_.zoom_by((notches > 0) != wheel_reversed_ ? 1.1f : 1.0f / 1.1f);
  }
  camera_changed();
}

void StackView::leaveEvent(QEvent*) {
  emit probed(QString());
}

void StackView::set_pivot_at(QPointF mouse) {
  if (!analysis_ || camera_.gliding()) {
    return;
  }
  StackGeometry stack = geometry();
  auto hit = pick_layer(stack, camera_.projection() * camera_.view(), size(), mouse);
  if (!hit) {
    return;
  }
  QVector3D point((hit->u - 0.5f) * stack.width, (0.5f - hit->v) * stack.height, stack.z[hit->layer]);
  glide(camera_.pivot_pose(point), kViewGlide, true);
}

void StackView::keyPressEvent(QKeyEvent* e) {
  if (camera_.gliding()) {
    return;
  }
  bool shift = e->modifiers() & Qt::ShiftModifier;
  const float step = 0.12f * static_cast<float>(height());  // arrow keys, in pixels
  switch (e->key()) {
    case Qt::Key_F:
      glide(camera_.flipped_pose(), kViewGlide, true);
      break;
    case Qt::Key_Z:  // top, shift: bottom
      glide(camera_.axis_pose(0.0f, 0.0f, shift), kViewGlide, true);
      break;
    case Qt::Key_Y:  // front edge, shift: back edge
      glide(camera_.axis_pose(-90.0f, shift ? 180.0f : 0.0f, false), kViewGlide, true);
      break;
    case Qt::Key_X:  // right edge, shift: left edge
      glide(camera_.axis_pose(-90.0f, shift ? 90.0f : -90.0f, false), kViewGlide, true);
      break;
    case Qt::Key_R:  // counterclockwise, shift: clockwise
      glide(camera_.turned_pose('z', shift ? -10.0f : 10.0f), kStepGlide, false);
      break;
    case Qt::Key_Home:
      glide(camera_.home_pose(), kViewGlide, true);
      break;
    case Qt::Key_Left:
      glide(camera_.panned_pose(-step, 0.0f), kStepGlide, false);
      break;
    case Qt::Key_Right:
      glide(camera_.panned_pose(step, 0.0f), kStepGlide, false);
      break;
    case Qt::Key_Up:
      glide(camera_.panned_pose(0.0f, -step), kStepGlide, false);
      break;
    case Qt::Key_Down:
      glide(camera_.panned_pose(0.0f, step), kStepGlide, false);
      break;
    case Qt::Key_Plus:
    case Qt::Key_Equal:
      glide(camera_.zoomed_pose(1.26f), kZoomGlide, true);
      break;
    case Qt::Key_Minus:
      glide(camera_.zoomed_pose(1.0f / 1.26f), kZoomGlide, true);
      break;
    case Qt::Key_Space:
      set_pivot_at(last_mouse_);
      break;
    case Qt::Key_F5:
      emit reload_requested();
      break;
    default:
      if (e->key() >= Qt::Key_1 && e->key() <= Qt::Key_9) {
        // plain number: pick a map. with alt: show or hide that layer
        if (e->modifiers() & Qt::AltModifier) {
          emit layer_toggle_requested(e->key() - Qt::Key_1);
        } else {
          emit mode_requested(e->key() - Qt::Key_1);
        }
        break;
      }
      QOpenGLWidget::keyPressEvent(e);
      return;
  }
}

void StackView::press(int key, bool shift) {
  QKeyEvent event(QEvent::KeyPress, key, shift ? Qt::ShiftModifier : Qt::NoModifier);
  keyPressEvent(&event);
}

void StackView::zoom_now(float factor) {
  camera_.zoom_by(factor);
  update();
}

void StackView::turn(char axis, float degrees) {
  if (!camera_.gliding()) {
    glide(camera_.turned_pose(axis, degrees), kStepGlide, false);
  }
}

void StackView::probe_at(QPointF mouse) {
  if (!analysis_) {
    return;
  }
  StackGeometry stack = geometry();
  auto hit = pick_layer(stack, camera_.projection() * camera_.view(), size(), mouse);
  if (!hit) {
    emit probed(QString());
    return;
  }
  const pm::Grid& cells = analysis_->cells;
  // real board coordinates, the same numbers kicad shows in its status bar
  double x = cells.x0 + hit->u * cells.width();
  double y = cells.y0 + hit->v * cells.height();
  QString where = QString("at %1, %2 mm").arg(x, 0, 'f', 1).arg(y, 0, 'f', 1);
  QString what = "nothing here in this view";
  if (!analysis_->maps.empty()) {
    const pm::Map& map = analysis_->maps[mode_];
    const pm::Field& f = map.layers[hit->layer];
    int i = std::min(f.nx - 1, static_cast<int>(hit->u * static_cast<float>(f.nx)));
    int j = std::min(f.ny - 1, static_cast<int>(hit->v * static_cast<float>(f.ny)));
    float v = f.at(i, j);
    if (!std::isnan(v)) {
      what = format_value(v) + " " + QString::fromStdString(map.unit);
    }
  }
  emit probed(QString("<b style='color:#f9b24b'>%1</b> &nbsp; %2 &nbsp; %3")
                  .arg(QString::fromStdString(analysis_->layers[hit->layer]), what, where));
}
