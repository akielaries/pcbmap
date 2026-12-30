#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"

namespace pm {

/// the numbers typed into pcbmap for one part, as text ("0.35", "350m"); empty: not set
struct PartInput {
  std::string ref;
  std::string power, load, supply, ohm;

  bool empty() const { return power.empty() && load.empty() && supply.empty() && ohm.empty(); }
};

/// a board's pcbmap file: BOARD.pcbmap.json beside BOARD.kicad_pcb
///
/// the one place for what kicad cannot know: watts, amps, the supply voltage and the
/// resistance of fuses, per part. the viewer's inputs table writes it, so nobody has to
/// by hand. it may also carry optional settings, see apply_board_file in config.h
std::string inputs_path(const std::string& board_path);

/// a missing file is simply no inputs; a broken one throws with the file's name
std::vector<PartInput> load_inputs(const std::string& file);
void save_inputs(const std::string& file, const std::vector<PartInput>& inputs);

/// lays the inputs over the fields that came from the schematic; a typed value wins
void apply_inputs(Board& board, const std::vector<PartInput>& inputs);

/// the file that holds the newest state of a board
///
/// kicad writes "_autosave-NAME.kicad_pcb" beside a board a few seconds after an edit,
/// long before the user saves. when that file exists and is newer than the board it is
/// the one to read, which is how the maps follow edits that are not saved yet
std::string autosave_path(const std::string& board_path);
std::string newest_board_file(const std::string& board_path);

/// reads the board (or its newer autosave, unless the config says no) and lays the
/// part values of its pcbmap file over the fields from the schematic
Board open_board(const Config& cfg);

}  // namespace pm
