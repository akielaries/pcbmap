// pcbmap-cli: runs the same analysis as the viewer and prints the numbers
//   pcbmap-cli board.kicad_pcb          (numbers from the board and its BOARD.pcbmap.json)
//   pcbmap-cli info board.kicad_pcb     (what the reader found)
//   pcbmap-cli config board.kicad_pcb   (everything that was worked out, as json)
//   pcbmap-cli guess board.kicad_pcb    (rough starting inputs, as a pcbmap file)
//   pcbmap-cli pairs board.kicad_pcb [text]
//                                       (every coupled signal pair, or those named like text)
//   pcbmap-cli import from.json board.kicad_pcb
//                                       (writes the board's pcbmap file from another one or
//                                        from a config of the old kind; the last argument may
//                                        also be the file to write)

#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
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

pm::Config settings_for(const std::string& path) {
  pm::Config cfg = pm::config_from_path(path);
  pm::apply_board_file(cfg, pm::inputs_path(cfg.board_path));
  return cfg;
}

int import(const std::string& from, const std::string& target) {
  bool is_board = target.ends_with(".kicad_pcb");
  std::string to = is_board ? pm::inputs_path(target) : target;
  if (is_board && std::filesystem::exists(to)) {
    std::fprintf(stderr, "error: %s is already there; remove it first\n", to.c_str());
    return 1;
  }
  pm::import_inputs(from, to);
  std::printf("wrote %s\n", to.c_str());
  return 0;
}

int print_config(const std::string& path) {
  pm::Config cfg = settings_for(path);
  pm::Board board = pm::open_board(cfg);
  std::vector<std::string> notes;
  pm::derive_config(cfg, board, notes);
  std::fputs(pm::config_to_json(cfg).c_str(), stdout);
  for (const std::string& n : notes) {
    std::fprintf(stderr, "note: %s\n", n.c_str());
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: pcbmap-cli [info|config|guess|pairs] <board.kicad_pcb>\n       pcbmap-cli import <from.json> <board.kicad_pcb>\n");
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
    if (std::string(argv[1]) == "import" && argc >= 4) {
      return import(argv[2], argv[3]);
    }
    if (std::string(argv[1]) == "pairs" && argc >= 3) {
      // every coupled pair, or only those whose names hold the given text
      pm::Config cfg = settings_for(argv[2]);
      pm::Analysis a = pm::analyse(pm::open_board(cfg), cfg);
      std::string want = argc >= 4 ? argv[3] : "";
      for (const pm::CoupledPair& p : a.report.pairs) {
        if (p.victim.find(want) != std::string::npos || p.aggressor.find(want) != std::string::npos) {
          std::printf("%-18s %-18s %-7s score %5.1f  together %6.1f mm  gap %.2f mm\n", p.victim.c_str(),
                      p.aggressor.c_str(), a.layers[p.layer].c_str(), p.score, p.length_mm, p.gap_mm);
        }
      }
      return 0;
    }
    if (std::string(argv[1]) == "config" && argc >= 3) {
      return print_config(argv[2]);
    }
    auto start = std::chrono::steady_clock::now();
    pm::Config cfg = settings_for(argv[1]);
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
