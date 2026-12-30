// reads a small hand-written board and runs the whole analysis on it

#include <string>

#include "analysis/analysis.h"
#include "check.h"
#include "config/auto_config.h"

int main() {
  using namespace pm;
  std::string path = std::string(PM_TEST_DATA) + "/tiny.kicad_pcb";
  Board board = read_board(path);

  CHECK(board.copper_layers.size() == 2);
  CHECK(board.tracks.size() == 1);
  CHECK(board.vias.size() == 1);
  CHECK(board.fills.size() == 1);
  CHECK(board.footprints.size() == 1);
  CHECK(board.net_index("GND") > 0);
  CHECK(board.net_index("nope") == -1);
  CHECK_NEAR(board.edges.x1 - board.edges.x0, 40.1, 1e-9);  // outline plus its stroke

  // the footprint is turned 90 degrees, so its pads end up above and below its centre
  const Footprint* r1 = board.find_footprint("R1");
  CHECK(r1 != nullptr && r1->pads.size() == 2);
  CHECK_NEAR(r1->pads[0].at.x, 10.0, 1e-9);
  CHECK_NEAR(r1->pads[0].at.y, 11.0, 1e-9);
  CHECK_NEAR(r1->pads[1].at.y, 9.0, 1e-9);
  CHECK_NEAR(r1->courtyard.x0, 9.0, 1e-9);
  CHECK_NEAR(r1->courtyard.y1, 12.0, 1e-9);
  CHECK(r1->pads[0].on_layer(0) && !r1->pads[0].on_layer(1));

  // no config file: the resistor's Power_W field (500m) is all the input there is
  CHECK_NEAR(field_number(*r1, kFieldPower).value_or(0.0), 0.5, 1e-12);
  CHECK_NEAR(parse_quantity("10m 1%").value_or(0.0), 0.010, 1e-12);
  CHECK_NEAR(parse_quantity("0R012").value_or(0.0), 0.012, 1e-12);
  CHECK(!parse_quantity("SLOT0").has_value());
  CHECK(looks_like_rail("+5V") && looks_like_rail("BP_3V3_AUX") && !looks_like_rail("BP_LINK4"));

  // that half watt must come back out through the two faces, whichever solver runs:
  // the coarse grid is small enough for the direct one, the fine grid is not
  for (double cell : {0.5, 0.1}) {
    Config cfg = config_for_board(path);
    cfg.cell_mm = cell;
    Analysis a = analyse(board, cfg);
    CHECK(a.layers.size() == 2);
    CHECK(a.report.copper_cover[1] > 0.8);
    CHECK(a.report.copper_cover[0] < 0.1);
    CHECK_NEAR(a.report.heat_in_w, 0.5, 1e-9);
    CHECK_NEAR(a.report.heat_out_w, 0.5, 1e-4);
    CHECK(a.report.peak_rise_c > 5.0);
    CHECK(!a.maps.empty() && a.maps[0].id == "heat");
    // nothing marks a supply on this board, and the analysis should say so
    CHECK(!a.report.has_dc && !a.notes.empty());
  }
  return test_result();
}
