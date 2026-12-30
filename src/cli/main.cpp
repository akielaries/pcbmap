// pcbmap-cli: runs the same analysis as the viewer and prints the numbers
//   pcbmap-cli configs/backplane.json
//   pcbmap-cli board.kicad_pcb          (settings worked out from the board)
//   pcbmap-cli info board.kicad_pcb     (what the reader found)
//   pcbmap-cli config board.kicad_pcb   (the settings worked out from the board, as json)
//   pcbmap-cli guess board.kicad_pcb    (rough starting inputs, as an inputs file)

#include <chrono>
#include <cstdio>
#include <exception>
#include <string>

#include "analysis/analysis.h"
#include "config/auto_config.h"
#include "config/guess_inputs.h"

namespace {

int print_info(const std::string& path) {
  pm::Board b = pm::read_board(path);
  size_t pads = 0;
  for (const pm::Footprint& f : b.footprints) {
    pads += f.pads.size();
  }
  std::printf("layers:");
  for (const std::string& l : b.copper_layers) {
    std::printf(" %s", l.c_str());
  }
  std::printf("\noutline: %.2f x %.2f mm at %.2f, %.2f\n", b.edges.x1 - b.edges.x0, b.edges.y1 - b.edges.y0,
              b.edges.x0, b.edges.y0);
  std::printf("%zu segments, %zu arcs, %zu vias, %zu zone fills, %zu footprints, %zu pads, %zu nets\n",
              b.tracks.size(), b.arcs.size(), b.vias.size(), b.fills.size(), b.footprints.size(), pads,
              b.nets.size() - 1);
  return 0;
}

int print_config(const std::string& path) {
  pm::Config cfg = pm::config_from_path(path);
  pm::Board board = pm::open_board(cfg);
  std::vector<std::string> notes;
  if (cfg.from_board) {
    pm::derive_config(cfg, board, notes);
  }
  std::fputs(pm::config_to_json(cfg).c_str(), stdout);
  for (const std::string& n : notes) {
    std::fprintf(stderr, "note: %s\n", n.c_str());
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: pcbmap-cli [info|config|guess] <board.kicad_pcb | config.json>\n");
    return 2;
  }
  try {
    if (std::string(argv[1]) == "info" && argc >= 3) {
      return print_info(argv[2]);
    }
    if (std::string(argv[1]) == "guess" && argc >= 3) {
      // the rules of thumb behind the viewer's "guess the rest" button, as an inputs file
      pm::Config cfg = pm::config_for_board(argv[2]);
      pm::save_inputs("/dev/stdout", pm::guess_inputs(pm::open_board(cfg)));
      return 0;
    }
    if (std::string(argv[1]) == "config" && argc >= 3) {
      return print_config(argv[2]);
    }
    auto start = std::chrono::steady_clock::now();
    pm::Config cfg = pm::config_from_path(argv[1]);
    pm::Board board = pm::open_board(cfg);
    double read_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    pm::Analysis a = pm::analyse(board, cfg);
    std::fputs(pm::format_report(a).c_str(), stdout);
    std::printf("read board %.0f ms\n", read_ms);
  } catch (const std::exception& e) {
    std::fprintf(stderr, "error: %s\n", e.what());
    return 1;
  }
  return 0;
}
