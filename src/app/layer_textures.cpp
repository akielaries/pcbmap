#include "app/layer_textures.h"

#include <cmath>

#include "app/color_ramps.h"

namespace {

// GL_TEXTURE_MAX_ANISOTROPY: in every driver for twenty years, in the core headers only since 4.6
constexpr GLenum kMaxAnisotropy = 0x84FE;

GLuint new_texture(QOpenGLExtraFunctions& gl, GLint filter) {
  GLuint id = 0;
  gl.glGenTextures(1, &id);
  gl.glBindTexture(GL_TEXTURE_2D, id);
  gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
  gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
  gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return id;
}

GLuint copper_texture(QOpenGLExtraFunctions& gl, const pm::Image8& image) {
  GLuint id = new_texture(gl, GL_LINEAR);
  gl.glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, image.nx, image.ny, 0, GL_RED, GL_UNSIGNED_BYTE, image.v.data());
  // smaller copies for when the board is far away or seen at a slant, so fine tracks
  // fade into an even tone and do not shimmer
  gl.glGenerateMipmap(GL_TEXTURE_2D);
  gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  gl.glTexParameterf(GL_TEXTURE_2D, kMaxAnisotropy, 8.0f);
  return id;
}

GLuint value_texture(QOpenGLExtraFunctions& gl, const pm::Field& f, bool sparse) {
  // two channels: the value (0 where empty) and a flag saying whether there is one
  std::vector<float> px(f.v.size() * 2);
  for (size_t k = 0; k < f.v.size(); ++k) {
    bool valid = !std::isnan(f.v[k]);
    px[k * 2] = valid ? f.v[k] : 0.0f;
    px[k * 2 + 1] = valid ? 1.0f : 0.0f;
  }
  // interpolated for every map; the shader trims track maps back to the copper outline
  (void)sparse;
  GLuint id = new_texture(gl, GL_LINEAR);
  gl.glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32F, f.nx, f.ny, 0, GL_RG, GL_FLOAT, px.data());
  return id;
}

}  // namespace

void LayerTextures::upload(QOpenGLExtraFunctions& gl, const pm::Analysis& a) {
  release(gl);
  gl.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  for (const pm::Image8& image : a.copper_picture) {
    copper_.push_back(copper_texture(gl, image));
    picture_size_ = QSize(image.nx, image.ny);
  }
  if (!a.copper.empty()) {
    copper_size_ = QSize(a.copper.front().nx, a.copper.front().ny);
  }
  for (const pm::Map& map : a.maps) {
    std::vector<GLuint> per_layer;
    for (const pm::Field& f : map.layers) {
      per_layer.push_back(value_texture(gl, f, map.sparse));
    }
    values_.push_back(std::move(per_layer));
  }
  for (const char* name : {"heat", "cool", "violet"}) {
    std::vector<unsigned char> table = ramp_table(name);
    GLuint id = new_texture(gl, GL_LINEAR);
    gl.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 256, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, table.data());
    ramps_[name] = id;
  }
}

void LayerTextures::release(QOpenGLExtraFunctions& gl) {
  auto drop = [&](GLuint id) { gl.glDeleteTextures(1, &id); };
  for (GLuint id : copper_) {
    drop(id);
  }
  for (const auto& per_layer : values_) {
    for (GLuint id : per_layer) {
      drop(id);
    }
  }
  for (const auto& [name, id] : ramps_) {
    drop(id);
  }
  copper_.clear();
  values_.clear();
  ramps_.clear();
}

GLuint LayerTextures::ramp(const std::string& name) const {
  auto it = ramps_.find(name);
  return it != ramps_.end() ? it->second : ramps_.at("heat");
}
