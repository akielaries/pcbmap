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

/// where a board's inputs live: BOARD.pcbmap.json beside BOARD.kicad_pcb
///
/// the file is written by the viewer's inputs table, so nobody has to write it by hand,
/// and it holds only what kicad cannot know: watts, amps, the supply voltage and the
/// resistance of fuses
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

/// reads the board a config names (or its newer autosave, unless the config says no). for a board opened directly its inputs file is
/// applied too; a json config carries its own numbers and is left alone
Board open_board(const Config& cfg);

}  // namespace pm
