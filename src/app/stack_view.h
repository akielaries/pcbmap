#pragma once

#include <QOpenGLBuffer>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTimer>
#include <memory>

#include "analysis/analysis.h"
#include "app/camera.h"
#include "app/label_overlay.h"
#include "app/layer_textures.h"
#include "app/probe.h"
#include "app/theme.h"

/// the 3d picture: every copper layer as a sheet, stacked, lit by the chosen map
class StackView : public QOpenGLWidget, protected QOpenGLExtraFunctions {
  Q_OBJECT

 public:
  explicit StackView(QWidget* parent = nullptr);
  ~StackView() override;

  /// swaps in new results; the camera and all view settings stay as they are
  void set_analysis(std::shared_ptr<const pm::Analysis> analysis);

  int mode() const { return mode_; }

  /// runs the action bound to a key, as if it had been typed into the view (for menus)
  void press(int key, bool shift = false);
  /// turns the board a step about the screen's x or y axis, or about its own z
  void turn(char axis, float degrees);
  void set_wheel_reversed(bool on) { wheel_reversed_ = on; }
  /// jumps closer or further at once, without the glide (for scripted screenshots)
  void zoom_now(float factor);
  void set_theme(const Theme& theme);

 public slots:
  void set_mode(int index);
  void set_spread(float amount);  ///< 0..1, how far the layers are pulled apart
  void set_copper(float amount);  ///< 0..1, brightness of the bare copper
  void set_glow(float amount);    ///< 0..1
  void set_flipped(bool on);
  void set_layer_visible(int layer, bool on);

 signals:
  void flipped_changed(bool on);
  void mode_requested(int index);   ///< number keys
  void spread_nudged(int steps);           ///< alt + wheel
  void layer_toggle_requested(int layer);  ///< alt + number
  void reload_requested();          ///< F5
  void probed(const QString& text); ///< what is under the mouse, empty when nothing

 protected:
  void initializeGL() override;
  void resizeGL(int w, int h) override;
  void paintGL() override;

  void mousePressEvent(QMouseEvent* e) override;
  void mouseMoveEvent(QMouseEvent* e) override;
  void mouseReleaseEvent(QMouseEvent* e) override;
  void wheelEvent(QWheelEvent* e) override;
  void leaveEvent(QEvent* e) override;
  void keyPressEvent(QKeyEvent* e) override;

 private:
  StackGeometry geometry() const;
  void draw_layer(int layer, const QMatrix4x4& mvp, const StackGeometry& stack);
  void place_labels(const QMatrix4x4& mvp, const StackGeometry& stack);
  void probe_at(QPointF mouse);
  void set_pivot_at(QPointF mouse);
  /// starts an animated camera move and the frame timer that plays it
  void glide(const CameraPose& target, float seconds, bool smooth);
  void next_frame();
  void camera_changed();

  std::shared_ptr<const pm::Analysis> analysis_;
  bool textures_stale_ = false;
  LayerTextures textures_;
  QOpenGLShaderProgram program_;
  QOpenGLShaderProgram backdrop_;
  Theme theme_ = themes().front();
  QOpenGLVertexArrayObject quad_;
  QOpenGLBuffer quad_vertices_;

  LabelOverlay* labels_ = nullptr;
  Camera camera_;
  int mode_ = 0;
  float spread_ = 0.44f, copper_ = 0.45f, glow_ = 0.55f;
  std::vector<bool> layer_on_;
  QPointF last_mouse_, press_mouse_;
  QTimer frames_;              ///< ticks while a glide is playing
  QElapsedTimer frame_clock_;
  bool reported_flipped_ = false;
  bool wheel_reversed_ = false;
};
