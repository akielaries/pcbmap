#pragma once

// pieces of the board reader, one per kind of item; not for use outside src/board

#include <string_view>
#include <unordered_map>

#include "board/board.h"
#include "sexpr/node.h"

namespace pm::reader {

struct Context {
  Board& board;
  /// older files number their nets and declare the names once at the top
  std::unordered_map<int, std::string> numbered_nets;
};

Vec2 point(const sexpr::Node& parent, std::string_view name);
int layer_of(const Context& ctx, const sexpr::Node& item);
int net_of(Context& ctx, const sexpr::Node& item);
int intern_net(Board& board, std::string_view name);
double stroke_width(const sexpr::Node& item);

void read_segment(Context& ctx, const sexpr::Node& n);
void read_arc(Context& ctx, const sexpr::Node& n);
void read_via(Context& ctx, const sexpr::Node& n);
void read_zone(Context& ctx, const sexpr::Node& n);
void read_footprint(Context& ctx, const sexpr::Node& n);
Pad read_pad(Context& ctx, const sexpr::Node& n, const Footprint& fp);

/// grows box by a graphic item (gr_line, fp_rect, ...); origin and angle place footprint items
void add_graphic_extent(Box& box, const sexpr::Node& n, Vec2 origin, double angle);

}  // namespace pm::reader
