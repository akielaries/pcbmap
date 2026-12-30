#pragma once

#include <QOpenGLExtraFunctions>
#include <QSize>
#include <map>
#include <vector>

#include "analysis/analysis.h"

/// the gpu copies of an analysis: copper per layer, every map's values per layer, and
/// the colour ramps. everything is uploaded once per analysis, so switching between
/// maps afterwards only changes which textures are bound
class LayerTextures {
 public:
  void upload(QOpenGLExtraFunctions& gl, const pm::Analysis& analysis);
  void release(QOpenGLExtraFunctions& gl);

  GLuint copper(int layer) const { return copper_[layer]; }
  GLuint value(int map, int layer) const { return values_[map][layer]; }
  GLuint ramp(const std::string& name) const;
  QSize copper_size() const { return copper_size_; }    ///< grid of the map textures
  QSize picture_size() const { return picture_size_; }  ///< pixels of the copper picture

 private:
  std::vector<GLuint> copper_;
  std::vector<std::vector<GLuint>> values_;
  std::map<std::string, GLuint> ramps_;
  QSize copper_size_, picture_size_;
};
