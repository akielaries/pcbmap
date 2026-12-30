#include "board/board.h"

#include <stdexcept>

#include "board/reader_parts.h"
#include "sexpr/parser.h"

namespace pm {

int Board::layer_index(const std::string& name) const {
  for (size_t k = 0; k < copper_layers.size(); ++k) {
    if (copper_layers[k] == name) {
      return static_cast<int>(k);
    }
  }
  return -1;
}

int Board::net_index(const std::string& name) const {
  auto it = net_lookup.find(name);
  return it == net_lookup.end() ? -1 : it->second;
}

const Footprint* Board::find_footprint(const std::string& ref) const {
  for (const Footprint& f : footprints) {
    if (f.ref == ref) {
      return &f;
    }
  }
  return nullptr;
}

namespace reader {

Vec2 point(const sexpr::Node& parent, std::string_view name) {
  const sexpr::Node* n = parent.find(name);
  return n ? Vec2{n->num(0), n->num(1)} : Vec2{};
}

int layer_of(const Context& ctx, const sexpr::Node& item) {
  const sexpr::Node* n = item.find("layer");
  return n ? ctx.board.layer_index(std::string(n->arg(0))) : -1;
}

int intern_net(Board& board, std::string_view name) {
  std::string key(name);
  auto it = board.net_lookup.find(key);
  if (it != board.net_lookup.end()) {
    return it->second;
  }
  int id = static_cast<int>(board.nets.size());
  board.nets.push_back(key);
  board.net_lookup.emplace(std::move(key), id);
  return id;
}

int net_of(Context& ctx, const sexpr::Node& item) {
  const sexpr::Node* n = item.find("net");
  if (!n || n->arg_count() == 0) {
    return 0;
  }
  // kicad 10 writes (net "NAME"); earlier versions (net 12) or (net 12 "NAME")
  if (n->items[1].quoted) {
    return intern_net(ctx.board, n->arg(0));
  }
  if (n->arg_count() >= 2) {
    return intern_net(ctx.board, n->arg(1));
  }
  auto it = ctx.numbered_nets.find(static_cast<int>(n->num(0)));
  return it == ctx.numbered_nets.end() ? 0 : intern_net(ctx.board, it->second);
}

double stroke_width(const sexpr::Node& item) {
  if (const sexpr::Node* stroke = item.find("stroke")) {
    if (const sexpr::Node* w = stroke->find("width")) {
      return w->num(0);
    }
  }
  if (const sexpr::Node* w = item.find("width")) {
    return w->num(0);
  }
  return 0.0;
}

}  // namespace reader

namespace {

bool ends_with(std::string_view s, std::string_view tail) {
  return s.size() >= tail.size() && s.substr(s.size() - tail.size()) == tail;
}

void read_layers(Board& board, const sexpr::Node& layers) {
  // entries look like (0 "F.Cu" signal); kicad lists copper front to back
  for (const sexpr::Node& n : layers.items) {
    if (n.is_list && ends_with(n.arg(0), ".Cu")) {
      board.copper_layers.emplace_back(n.arg(0));
    }
  }
}

void read_stackup(Board& board, const sexpr::Node& setup) {
  const sexpr::Node* stackup = setup.find("stackup");
  if (!stackup) {
    return;
  }
  for (const sexpr::Node& n : stackup->items) {
    if (!n.is("layer")) {
      continue;
    }
    StackItem item;
    item.name = n.arg(0);
    if (const sexpr::Node* t = n.find("type")) {
      item.type = t->arg(0);
    }
    if (const sexpr::Node* t = n.find("thickness")) {
      item.thickness_mm = t->num(0);
    }
    board.stackup.push_back(std::move(item));
  }
}

}  // namespace

Board read_board(const std::string& path) {
  sexpr::Document doc = sexpr::parse_file(path);
  if (!doc.root.is("kicad_pcb")) {
    throw std::runtime_error(path + " is not a kicad board file");
  }
  Board board;
  reader::Context ctx{board, {}};
  for (const sexpr::Node& n : doc.root.items) {
    if (!n.is_list) {
      continue;
    }
    std::string_view kind = n.head();
    if (kind == "layers") {
      read_layers(board, n);
    } else if (kind == "setup") {
      read_stackup(board, n);
    } else if (kind == "net") {
      ctx.numbered_nets[static_cast<int>(n.num(0))] = std::string(n.arg(1));
    } else if (kind == "segment") {
      reader::read_segment(ctx, n);
    } else if (kind == "arc") {
      reader::read_arc(ctx, n);
    } else if (kind == "via") {
      reader::read_via(ctx, n);
    } else if (kind == "zone") {
      reader::read_zone(ctx, n);
    } else if (kind == "footprint") {
      reader::read_footprint(ctx, n);
    } else if (kind.starts_with("gr_")) {
      const sexpr::Node* layer = n.find("layer");
      if (layer && layer->arg(0) == "Edge.Cuts") {
        reader::add_graphic_extent(board.edges, n, {}, 0.0);
      }
    }
  }
  if (board.copper_layers.empty()) {
    throw std::runtime_error(path + " has no copper layers");
  }
  if (!board.edges.valid()) {
    throw std::runtime_error(path + " has no board outline on Edge.Cuts");
  }
  return board;
}

}  // namespace pm
