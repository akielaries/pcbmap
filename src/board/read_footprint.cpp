#include "board/reader_parts.h"

#include <algorithm>

namespace pm::reader {

void read_footprint(Context& ctx, const sexpr::Node& n) {
  Footprint fp;
  if (const sexpr::Node* at = n.find("at")) {
    fp.at = {at->num(0), at->num(1)};
    fp.angle = at->num(2);
  }
  if (const sexpr::Node* layer = n.find("layer")) {
    fp.flipped = layer->arg(0) == "B.Cu";
  }
  std::string_view courtyard = fp.flipped ? "B.CrtYd" : "F.CrtYd";

  for (const sexpr::Node& child : n.items) {
    if (!child.is_list) {
      continue;
    }
    std::string_view kind = child.head();
    if (kind == "property") {
      fp.fields.emplace_back(child.arg(0), child.arg(1));
      if (child.arg(0) == "Reference") {
        fp.ref = child.arg(1);
      } else if (child.arg(0) == "Value") {
        fp.value = child.arg(1);
      }
    } else if (kind == "pad") {
      fp.pads.push_back(read_pad(ctx, child, fp));
    } else if (kind.starts_with("fp_") && kind != "fp_text") {
      const sexpr::Node* layer = child.find("layer");
      if (!layer) {
        continue;
      }
      if (layer->arg(0) == courtyard) {
        // the outline's centre line is the courtyard, so leave the stroke out
        Box centre_line;
        add_graphic_extent(centre_line, child, fp.at, fp.angle);
        double half = stroke_width(child) / 2.0;
        fp.courtyard.add({centre_line.x0 + half, centre_line.y0 + half});
        fp.courtyard.add({centre_line.x1 - half, centre_line.y1 - half});
      } else if (layer->arg(0) == "Edge.Cuts") {
        add_graphic_extent(ctx.board.edges, child, fp.at, fp.angle);
      }
    }
  }

  if (!fp.courtyard.valid()) {
    for (const Pad& p : fp.pads) {
      double r = std::max(p.size.x, p.size.y) / 2.0;
      fp.courtyard.add({p.at.x - r, p.at.y - r});
      fp.courtyard.add({p.at.x + r, p.at.y + r});
    }
    if (!fp.courtyard.valid()) {
      fp.courtyard.add(fp.at);
    }
  }
  ctx.board.footprints.push_back(std::move(fp));
}

}  // namespace pm::reader
