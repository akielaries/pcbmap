#pragma once

#include <QMatrix4x4>
#include <QPointF>
#include <QQuaternion>
#include <QVector2D>
#include <QVector3D>

/// where the camera is: enough to rebuild the view, and simple to blend between two
struct CameraPose {
  QQuaternion turn;     ///< how the board is turned in front of the eye
  QVector3D pivot;      ///< the point on the board the view turns around, mm
  QVector2D shift;      ///< sideways offset of that point from the screen centre, mm
  float zoom = 1.0f;
};

/// a trackball camera modelled on kicad's 3d viewer: free rotation with the mouse, and
/// every jump (flip, axis views, arrow keys) glides from the old pose to the new one
///
/// world units are mm, the board lies in the xy plane with its front facing +z
class Camera {
 public:
  Camera();

  void set_board(float width_mm, float height_mm);
  void set_viewport(int width_px, int height_px);

  QMatrix4x4 view() const;
  QMatrix4x4 projection() const;
  const CameraPose& pose() const { return pose_; }

  /// true when we are looking at the back of the board
  bool flipped() const;

  /// direct moves, for mouse drags and the wheel
  void drag_turn(QPointF from_px, QPointF to_px);
  void drag_pan(QPointF delta_px);
  void pan_by(float dx_px, float dy_px);
  void zoom_by(float factor);

  /// poses to glide to
  CameraPose home_pose() const;
  CameraPose flipped_pose() const;                       ///< the board turned over, like a page
  CameraPose axis_pose(float about_x, float about_z, bool from_back) const;  ///< degrees, kicad's view keys
  /// turned a step: 'z' spins the board in its own plane, 'x' and 'y' tip it about the
  /// screen's horizontal and vertical axis
  CameraPose turned_pose(char axis, float degrees) const;
  CameraPose panned_pose(float dx_px, float dy_px) const;
  CameraPose zoomed_pose(float factor) const;
  CameraPose pivot_pose(QVector3D point) const;          ///< turn around this point, brought to the centre

  /// starts a glide; smooth eases in and out, otherwise the speed is constant
  void glide_to(const CameraPose& target, float seconds, bool smooth);
  /// moves the glide on by dt seconds; false once it has arrived
  bool advance(float dt);
  bool gliding() const { return gliding_; }

 private:
  float distance(float zoom) const;
  float mm_per_pixel() const;
  QVector3D on_ball(QPointF px) const;

  CameraPose pose_;
  CameraPose from_, to_;
  bool gliding_ = false, smooth_ = true;
  float progress_ = 0.0f, duration_ = 0.5f;
  float board_w_ = 100.0f, board_h_ = 100.0f;
  int view_w_ = 1, view_h_ = 1;
};
