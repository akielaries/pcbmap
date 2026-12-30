#include "app/stack_view.h"

#include <algorithm>
#include <numeric>

#include "app/shaders.h"

StackView::StackView(QWidget* parent) : QOpenGLWidget(parent) {
  setFocusPolicy(Qt::StrongFocus);
  setMouseTracking(true);
  setMinimumSize(480, 320);
  labels_ = new LabelOverlay(this);
  frames_.setInterval(8);
  connect(&frames_, &QTimer::timeout, this, &StackView::next_frame);
}

StackView::~StackView() {
  makeCurrent();
  textures_.release(*this);
  quad_vertices_.destroy();
  quad_.destroy();
  doneCurrent();
}

void StackView::set_analysis(std::shared_ptr<const pm::Analysis> analysis) {
  analysis_ = std::move(analysis);
  textures_stale_ = true;
  size_t layers = analysis_->layers.size();
  if (layer_on_.size() != layers) {
    layer_on_.assign(layers, true);
  }
  mode_ = std::clamp(mode_, 0, std::max(0, static_cast<int>(analysis_->maps.size()) - 1));
  camera_.set_board(static_cast<float>(analysis_->cells.width()), static_cast<float>(analysis_->cells.height()));
  update();
}

void StackView::set_theme(const Theme& theme) {
  theme_ = theme;
  labels_->set_color(theme.muted);
  update();
}

void StackView::set_mode(int index) {
  mode_ = index;
  update();
}

void StackView::set_spread(float amount) {
  spread_ = amount;
  update();
}

void StackView::set_copper(float amount) {
  copper_ = amount;
  update();
}

void StackView::set_glow(float amount) {
  glow_ = amount;
  update();
}

void StackView::set_flipped(bool on) {
  if (camera_.flipped() != on && !camera_.gliding()) {
    glide(camera_.flipped_pose(), 0.5f, true);
  }
}

void StackView::set_layer_visible(int layer, bool on) {
  if (layer >= 0 && layer < static_cast<int>(layer_on_.size())) {
    layer_on_[layer] = on;
    update();
  }
}

void StackView::initializeGL() {
  initializeOpenGLFunctions();
  program_.addShaderFromSourceCode(QOpenGLShader::Vertex, kLayerVertexShader);
  program_.addShaderFromSourceCode(QOpenGLShader::Fragment, kLayerFragmentShader);
  program_.link();
  backdrop_.addShaderFromSourceCode(QOpenGLShader::Vertex, kBackdropVertexShader);
  backdrop_.addShaderFromSourceCode(QOpenGLShader::Fragment, kBackdropFragmentShader);
  backdrop_.link();

  static const float corners[] = {-0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f};
  quad_.create();
  quad_.bind();
  quad_vertices_.create();
  quad_vertices_.bind();
  quad_vertices_.allocate(corners, sizeof corners);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  quad_.release();
  textures_stale_ = analysis_ != nullptr;
}

void StackView::resizeGL(int w, int h) {
  camera_.set_viewport(w, h);
  labels_->setGeometry(rect());
}

StackGeometry StackView::geometry() const {
  StackGeometry stack;
  if (!analysis_) {
    return stack;
  }
  stack.width = static_cast<float>(analysis_->cells.width());
  stack.height = static_cast<float>(analysis_->cells.height());
  // real boards are far too thin to see between the layers, so the gap is a view
  // setting: up to an eighth of the board width
  float gap = spread_ * 0.126f * stack.width;
  int n = static_cast<int>(analysis_->layers.size());
  for (int k = 0; k < n; ++k) {
    stack.z.push_back((static_cast<float>(n - 1) / 2.0f - static_cast<float>(k)) * gap);
  }
  stack.visible = layer_on_;
  return stack;
}

void StackView::paintGL() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  backdrop_.bind();
  backdrop_.setUniformValue("u_top", theme_.view_top);
  backdrop_.setUniformValue("u_bottom", theme_.view_bottom);
  quad_.bind();
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  quad_.release();
  backdrop_.release();
  if (!analysis_) {
    return;
  }
  if (textures_stale_) {
    textures_.upload(*this, *analysis_);
    textures_stale_ = false;
  }

  StackGeometry stack = geometry();
  QMatrix4x4 view = camera_.view();
  QMatrix4x4 mvp = camera_.projection() * view;

  // the sheets are see-through, so paint the far ones first
  std::vector<int> order(stack.z.size());
  std::iota(order.begin(), order.end(), 0);
  auto depth = [&](int k) { return view.map(QVector3D(0.0f, 0.0f, stack.z[k])).z(); };
  std::sort(order.begin(), order.end(), [&](int a, int b) { return depth(a) < depth(b); });

  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  program_.bind();
  quad_.bind();
  for (int k : order) {
    if (stack.visible[k]) {
      draw_layer(k, mvp, stack);
    }
  }
  quad_.release();
  program_.release();
  place_labels(mvp, stack);
}

void StackView::draw_layer(int layer, const QMatrix4x4& mvp, const StackGeometry& stack) {
  bool has_map = !analysis_->maps.empty();
  program_.setUniformValue("u_mvp", mvp);
  program_.setUniformValue("u_size", stack.width, stack.height);
  program_.setUniformValue("u_z", stack.z[layer]);
  program_.setUniformValue("u_copper_amount", copper_);
  program_.setUniformValue("u_glow", glow_);
  program_.setUniformValue("u_has_map", has_map);
  QSize size = textures_.copper_size();
  program_.setUniformValue("u_texel", 1.0f / static_cast<float>(size.width()),
                           1.0f / static_cast<float>(size.height()));

  QSize picture = textures_.picture_size();
  program_.setUniformValue("u_picture", static_cast<float>(picture.width()), static_cast<float>(picture.height()));

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, textures_.copper(layer));
  program_.setUniformValue("u_copper", 0);
  if (has_map) {
    const pm::Map& map = analysis_->maps[mode_];
    program_.setUniformValue("u_sparse", map.sparse);
    program_.setUniformValue("u_log", map.log);
    program_.setUniformValue("u_min", static_cast<float>(map.min));
    program_.setUniformValue("u_max", static_cast<float>(map.max));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, textures_.value(mode_, layer));
    program_.setUniformValue("u_value", 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, textures_.ramp(map.ramp));
    program_.setUniformValue("u_ramp", 2);
  }
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void StackView::place_labels(const QMatrix4x4& mvp, const StackGeometry& stack) {
  // each name sits beside whichever corner of its sheet is furthest left on screen,
  // so it stays clear of the copper however the stack is turned
  std::vector<LabelOverlay::Label> labels;
  for (size_t k = 0; k < stack.z.size(); ++k) {
    if (!stack.visible[k]) {
      continue;
    }
    QPointF best(1e9, 0.0);
    for (float sx : {-0.5f, 0.5f}) {
      for (float sy : {-0.5f, 0.5f}) {
        QVector3D corner = mvp.map(QVector3D(sx * stack.width, sy * stack.height, stack.z[k]));
        QPointF at((corner.x() + 1.0f) / 2.0f * static_cast<float>(width()),
                   (1.0f - corner.y()) / 2.0f * static_cast<float>(height()));
        if (at.x() < best.x()) {
          best = at;
        }
      }
    }
    labels.push_back({best, QString::fromStdString(analysis_->layers[k])});
  }
  labels_->set_labels(std::move(labels));
}
