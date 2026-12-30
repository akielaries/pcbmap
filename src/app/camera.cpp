#include "app/camera.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kFovDeg = 30.0f;
const float kHalfFovTan = std::tan(kFovDeg * 3.14159265f / 360.0f);
constexpr float kBallSize = 0.8f;  // same virtual trackball radius kicad uses

QQuaternion about(float x, float y, float z, float degrees) {
  return QQuaternion::fromAxisAndAngle(x, y, z, degrees);
}

}  // namespace

Camera::Camera() {
  pose_ = home_pose();
}

void Camera::set_board(float width_mm, float height_mm) {
  board_w_ = width_mm;
  board_h_ = height_mm;
}

void Camera::set_viewport(int width_px, int height_px) {
  view_w_ = std::max(1, width_px);
  view_h_ = std::max(1, height_px);
}

float Camera::distance(float zoom) const {
  // far enough that the board fills about two thirds of the window at zoom 1
  float aspect = static_cast<float>(view_w_) / static_cast<float>(view_h_);
  float for_width = board_w_ / (0.66f * 2.0f * kHalfFovTan * aspect);
  float for_height = board_h_ / (0.56f * 2.0f * kHalfFovTan);
  return std::max(for_width, for_height) / zoom;
}

float Camera::mm_per_pixel() const {
  return 2.0f * distance(pose_.zoom) * kHalfFovTan / static_cast<float>(view_h_);
}

QMatrix4x4 Camera::view() const {
  QMatrix4x4 m;
  m.translate(pose_.shift.x(), pose_.shift.y(), -distance(pose_.zoom));
  m.rotate(pose_.turn);
  m.translate(-pose_.pivot);
  return m;
}

QMatrix4x4 Camera::projection() const {
  QMatrix4x4 m;
  float d = distance(pose_.zoom);
  m.perspective(kFovDeg, static_cast<float>(view_w_) / static_cast<float>(view_h_), d * 0.05f, d * 20.0f);
  return m;
}

bool Camera::flipped() const {
  // the board's front normal, as the eye sees it, points away
  return pose_.turn.rotatedVector(QVector3D(0.0f, 0.0f, 1.0f)).z() < 0.0f;
}

QVector3D Camera::on_ball(QPointF px) const {
  // the mouse position on a virtual ball in front of the view: a sphere near the
  // middle that flattens into a funnel toward the edges, so a drag never runs off it
  float x = (2.0f * static_cast<float>(px.x()) - static_cast<float>(view_w_)) / static_cast<float>(view_w_);
  float y = (static_cast<float>(view_h_) - 2.0f * static_cast<float>(px.y())) / static_cast<float>(view_h_);
  float d = std::hypot(x, y);
  float z = d < kBallSize * 0.70710678f ? std::sqrt(kBallSize * kBallSize - d * d)
                                        : kBallSize * kBallSize / 2.0f / d;
  return {x, y, z};
}

void Camera::drag_turn(QPointF from_px, QPointF to_px) {
  QVector3D a = on_ball(from_px), b = on_ball(to_px);
  QVector3D axis = QVector3D::crossProduct(a, b);
  if (axis.lengthSquared() < 1e-12f) {
    return;
  }
  float t = std::clamp((a - b).length() / (2.0f * kBallSize), -1.0f, 1.0f);
  float degrees = 2.0f * std::asin(t) * 180.0f / 3.14159265f;
  // applied in front of the existing turn, so the board follows the hand whatever
  // way it is already facing
  pose_.turn = (QQuaternion::fromAxisAndAngle(axis.normalized(), degrees) * pose_.turn).normalized();
}

void Camera::drag_pan(QPointF delta_px) {
  pan_by(static_cast<float>(delta_px.x()), static_cast<float>(delta_px.y()));
}

void Camera::pan_by(float dx_px, float dy_px) {
  float scale = mm_per_pixel();
  pose_.shift += QVector2D(dx_px * scale, -dy_px * scale);
}

void Camera::zoom_by(float factor) {
  pose_.zoom = std::clamp(pose_.zoom * factor, 0.2f, 30.0f);
}

CameraPose Camera::home_pose() const {
  // tilted so the layers can be seen behind each other; kicad's own home is top-down,
  // which would hide every layer but the first
  CameraPose p;
  p.turn = about(1, 0, 0, -58.0f) * about(0, 0, 1, -24.0f);
  return p;
}

CameraPose Camera::flipped_pose() const {
  CameraPose p = pose_;
  p.turn = pose_.turn * about(0, 1, 0, 180.0f);
  return p;
}

CameraPose Camera::axis_pose(float about_x, float about_z, bool from_back) const {
  CameraPose p;
  p.turn = about(1, 0, 0, about_x) * about(0, 0, 1, about_z);
  if (from_back) {
    p.turn = p.turn * about(0, 1, 0, 180.0f);
  }
  return p;
}

CameraPose Camera::turned_pose(char axis, float degrees) const {
  CameraPose p = pose_;
  if (axis == 'x') {
    p.turn = about(1, 0, 0, degrees) * pose_.turn;
  } else if (axis == 'y') {
    p.turn = about(0, 1, 0, degrees) * pose_.turn;
  } else {
    p.turn = pose_.turn * about(0, 0, 1, degrees);
  }
  return p;
}

CameraPose Camera::panned_pose(float dx_px, float dy_px) const {
  CameraPose p = pose_;
  float scale = mm_per_pixel();
  p.shift += QVector2D(dx_px * scale, -dy_px * scale);
  return p;
}

CameraPose Camera::zoomed_pose(float factor) const {
  CameraPose p = pose_;
  p.zoom = std::clamp(p.zoom * factor, 0.2f, 30.0f);
  return p;
}

CameraPose Camera::pivot_pose(QVector3D point) const {
  CameraPose p = pose_;
  p.pivot = point;
  p.shift = {0.0f, 0.0f};
  return p;
}

void Camera::glide_to(const CameraPose& target, float seconds, bool smooth) {
  from_ = pose_;
  to_ = target;
  duration_ = std::max(seconds, 1e-3f);
  smooth_ = smooth;
  progress_ = 0.0f;
  gliding_ = true;
}

bool Camera::advance(float dt) {
  if (!gliding_) {
    return false;
  }
  progress_ = std::min(1.0f, progress_ + dt / duration_);
  // ease in and out the way kicad does: slow start, slow stop
  float t = smooth_ ? progress_ * progress_ * (3.0f - 2.0f * progress_) : progress_;
  pose_.turn = QQuaternion::slerp(from_.turn, to_.turn, t).normalized();
  pose_.pivot = from_.pivot + (to_.pivot - from_.pivot) * t;
  pose_.shift = from_.shift + (to_.shift - from_.shift) * t;
  pose_.zoom = from_.zoom + (to_.zoom - from_.zoom) * t;
  gliding_ = progress_ < 1.0f;
  return gliding_;
}
