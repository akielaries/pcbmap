#pragma once

/// one unit quad per copper layer, stretched to the board size and lifted to its height
inline const char* kLayerVertexShader = R"(#version 330 core
layout(location = 0) in vec2 a_pos;
uniform mat4 u_mvp;
uniform vec2 u_size;
uniform float u_z;
out vec2 v_uv;
void main() {
  v_uv = vec2(a_pos.x + 0.5, 0.5 - a_pos.y);
  gl_Position = u_mvp * vec4(a_pos * u_size, u_z, 1.0);
}
)";

/// the backdrop behind the stack: the same quad stretched over the whole view, fading
/// from one colour at the top to another at the bottom like kicad's 3d viewer
inline const char* kBackdropVertexShader = R"(#version 330 core
layout(location = 0) in vec2 a_pos;
out float v_height;
void main() {
  v_height = a_pos.y + 0.5;
  gl_Position = vec4(a_pos * 2.0, 0.0, 1.0);
}
)";

inline const char* kBackdropFragmentShader = R"(#version 330 core
in float v_height;
out vec4 frag;
uniform vec4 u_top;
uniform vec4 u_bottom;
void main() {
  frag = vec4(mix(u_bottom.rgb, u_top.rgb, v_height), 1.0);
}
)";

/// dim copper so the board shape reads, then the chosen map on top
/// the value texture holds (value * valid, valid) so smooth maps can be interpolated
/// without the empty cells bleeding in; the ramp lookup happens here, which is why
/// changing mode or scale costs nothing
inline const char* kLayerFragmentShader = R"(#version 330 core
in vec2 v_uv;
out vec4 frag;
uniform sampler2D u_copper;
uniform sampler2D u_value;
uniform sampler2D u_ramp;
uniform bool u_has_map;
uniform bool u_sparse;
uniform bool u_log;
uniform float u_min;
uniform float u_max;
uniform float u_copper_amount;
uniform float u_glow;
uniform vec2 u_texel;
uniform vec2 u_picture;

float level(float v) {
  float t = u_log ? (log(max(v, u_min)) - log(u_min)) / (log(u_max) - log(u_min))
                  : (v - u_min) / (u_max - u_min);
  return clamp(t, 0.0, 1.0);
}

vec3 ramp(float t) {
  return texture(u_ramp, vec2(t * 255.0 / 256.0 + 0.5 / 256.0, 0.5)).rgb;
}

void main() {
  // zoomed in past the picture's own pixels, a plain lookup would show blur. cutting the
  // blurred value at one half instead gives a clean edge at any zoom; zoomed out, the
  // window widens until it is the plain average again
  vec2 span = fwidth(v_uv) * u_picture;
  float w = clamp(0.5 * max(span.x, span.y), 0.04, 0.5);
  float c = smoothstep(0.5 - w, 0.5 + w, texture(u_copper, v_uv).r);
  vec3 col = vec3(26.0, 32.0, 40.0) / 255.0 + vec3(120.0, 88.0, 44.0) / 255.0 * c * u_copper_amount;
  float alpha = (150.0 + 90.0 * c) / 255.0;

  if (u_has_map) {
    vec2 s = texture(u_value, v_uv).rg;
    // maps that live on tracks are coarser than the picture, so they are trimmed to it
    bool lit = s.g > 0.5 && (!u_sparse || c > 0.5);
    if (lit) {
      float t = level(s.r / s.g);
      // smooth maps (heat) fade with the copper under them and with their own level,
      // so the tracks stay readable; maps that live on tracks are drawn at full strength
      float strength = u_sparse ? 1.0 : (0.30 + 0.70 * c) * (0.25 + 0.75 * t);
      col = mix(col, ramp(t), strength);
      alpha = 1.0;
    }
    if (u_sparse && u_glow > 0.0) {
      // light bleeding off the lit tracks: average the bright neighbours on two rings
      vec3 halo = vec3(0.0);
      float reach = 2.0 + 5.0 * u_glow;
      for (int k = 0; k < 12; ++k) {
        float a = 6.2831853 * float(k) / 12.0;
        for (int ring = 1; ring <= 2; ++ring) {
          vec2 n = texture(u_value, v_uv + vec2(cos(a), sin(a)) * u_texel * reach * float(ring) * 0.6).rg;
          if (n.g > 0.5) {
            float t = level(n.r / n.g);
            halo += ramp(t) * t * step(0.15, t);
          }
        }
      }
      // mostly onto the dark surroundings; lit pixels get a touch so they do not wash out
      col += halo / 24.0 * u_glow * (lit ? 0.25 : 1.2);
    }
  }

  // a thin frame so an empty layer still shows where the board ends
  vec2 edge = min(v_uv, 1.0 - v_uv) / fwidth(v_uv);
  if (min(edge.x, edge.y) < 1.2) {
    col = vec3(0.17, 0.22, 0.26);
    alpha = 1.0;
  }
  frag = vec4(col, alpha);
}
)";
