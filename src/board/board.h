#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "board/geometry.h"

namespace pm {

// copper layers are referred to by their index in Board::copper_layers (0 is the front)
// nets by their index in Board::nets (0 is "no net")

struct Track {
  Vec2 a, b;
  double width = 0.0;
  int layer = -1;
  int net = 0;
};

struct ArcTrack {
  Vec2 start, mid, end;
  double width = 0.0;
  int layer = -1;
  int net = 0;
};

struct Via {
  Vec2 at;
  double size = 0.0;
  double drill = 0.0;
  int top = 0, bottom = 0;  ///< first and last copper layer it joins
  int net = 0;
};

enum class PadShape { circle, rect, oval, roundrect, custom };
enum class PadKind { smd, thru_hole, np_thru_hole, connect };

/// a piece of a custom pad, in the pad's own unrotated frame
struct PadPrimitive {
  enum class Kind { polygon, circle, line } kind = Kind::polygon;
  std::vector<Vec2> pts;  ///< polygon outline, circle centre, or line ends
  double radius = 0.0;    ///< circle only
  double width = 0.0;     ///< stroke width for lines and outlines
};

struct Pad {
  std::string number;
  PadKind kind = PadKind::smd;
  PadShape shape = PadShape::rect;
  Vec2 at;             ///< board position
  double angle = 0.0;  ///< degrees, already includes the footprint's rotation
  Vec2 size;
  double round_ratio = 0.0;
  double drill = 0.0;
  uint32_t layer_mask = 0;  ///< bit k set: the pad has copper on layer k
  int net = 0;
  bool anchor_circle = false;  ///< custom pads: shape of the anchor under the primitives
  std::vector<PadPrimitive> primitives;

  bool on_layer(int layer) const { return (layer_mask >> layer) & 1u; }
};

struct Footprint {
  std::string ref;
  std::string value;
  std::vector<std::pair<std::string, std::string>> fields;  ///< every property kicad stored, name and text
  Vec2 at;
  double angle = 0.0;
  bool flipped = false;  ///< mounted on the back
  Box courtyard;         ///< falls back to the pads' extent when no courtyard is drawn
  std::vector<Pad> pads;
};

/// one filled zone outline; kicad stores holes as slits, so a single ring is enough
struct ZoneFill {
  int layer = -1;
  int net = 0;
  std::vector<Vec2> pts;
};

struct StackItem {
  std::string name;
  std::string type;  ///< "copper", "core", "prepreg", ...
  double thickness_mm = 0.0;
};

struct Board {
  std::string read_from;  ///< the file this came from; kicad's autosave when that was newer
  std::vector<std::string> copper_layers;
  std::vector<std::string> nets{""};
  std::vector<StackItem> stackup;
  Box edges;  ///< extent of the board outline, stroke width included

  std::vector<Track> tracks;
  std::vector<ArcTrack> arcs;
  std::vector<Via> vias;
  std::vector<ZoneFill> fills;
  std::vector<Footprint> footprints;

  int layer_index(const std::string& name) const;
  int net_index(const std::string& name) const;  ///< -1 when the board has no such net
  const Footprint* find_footprint(const std::string& ref) const;

  std::unordered_map<std::string, int> net_lookup{{"", 0}};
};

/// reads a .kicad_pcb; throws std::runtime_error when the file is missing or malformed
Board read_board(const std::string& path);

}  // namespace pm
