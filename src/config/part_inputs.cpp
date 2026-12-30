#include "config/part_inputs.h"

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

#include "config/auto_config.h"

namespace pm {

std::string inputs_path(const std::string& board_path) {
  return std::filesystem::path(board_path).replace_extension(".pcbmap.json").string();
}

std::vector<PartInput> load_inputs(const std::string& file) {
  std::vector<PartInput> inputs;
  std::ifstream in(file);
  if (!in) {
    return inputs;
  }
  try {
    nlohmann::json doc = nlohmann::json::parse(in);
    nlohmann::json parts = doc.value("parts", nlohmann::json::object());
    for (const auto& [ref, values] : parts.items()) {
      PartInput part;
      part.ref = ref;
      part.power = values.value(std::string(kFieldPower), "");
      part.load = values.value(std::string(kFieldLoad), "");
      part.supply = values.value(std::string(kFieldSupply), "");
      part.ohm = values.value(std::string(kFieldOhm), "");
      inputs.push_back(std::move(part));
    }
  } catch (const nlohmann::json::exception& e) {
    throw std::runtime_error(file + ": " + e.what());
  }
  return inputs;
}

void save_inputs(const std::string& file, const std::vector<PartInput>& inputs) {
  nlohmann::json parts = nlohmann::json::object();
  for (const PartInput& part : inputs) {
    nlohmann::json values = nlohmann::json::object();
    auto put = [&](std::string_view field, const std::string& text) {
      if (!text.empty()) {
        values[std::string(field)] = text;
      }
    };
    put(kFieldPower, part.power);
    put(kFieldLoad, part.load);
    put(kFieldSupply, part.supply);
    put(kFieldOhm, part.ohm);
    if (!values.empty()) {
      parts[part.ref] = std::move(values);
    }
  }
  // the file may hold more than parts (a stack, crosstalk rules); leave that as it is
  nlohmann::ordered_json doc = nlohmann::ordered_json::object();
  if (std::ifstream old(file); old) {
    doc = nlohmann::ordered_json::parse(old, nullptr, false);
    if (!doc.is_object()) {
      doc = nlohmann::ordered_json::object();
    }
  }
  doc["parts"] = parts;
  std::ofstream out(file);
  out << doc.dump(1) << "\n";
  if (!out) {
    throw std::runtime_error("cannot write " + file);
  }
}

void apply_inputs(Board& board, const std::vector<PartInput>& inputs) {
  for (const PartInput& input : inputs) {
    for (Footprint& part : board.footprints) {
      if (part.ref != input.ref) {
        continue;
      }
      auto put = [&](std::string_view field, const std::string& text) {
        if (!text.empty()) {
          set_field(part, field, text);
        }
      };
      put(kFieldPower, input.power);
      put(kFieldLoad, input.load);
      put(kFieldSupply, input.supply);
      put(kFieldOhm, input.ohm);
    }
  }
}

std::string autosave_path(const std::string& board_path) {
  std::filesystem::path file(board_path);
  return (file.parent_path() / ("_autosave-" + file.filename().string())).string();
}

std::string newest_board_file(const std::string& board_path) {
  std::error_code ec;
  std::string autosave = autosave_path(board_path);
  auto saved = std::filesystem::last_write_time(board_path, ec);
  auto unsaved = ec ? saved : std::filesystem::last_write_time(autosave, ec);
  // an unreadable or older autosave is ignored, the saved board is the fallback
  return !ec && unsaved > saved && std::filesystem::file_size(autosave, ec) > 0 && !ec ? autosave : board_path;
}

Board open_board(const Config& cfg) {
  std::string file = cfg.follow_autosave ? newest_board_file(cfg.board_path) : cfg.board_path;
  Board board = read_board(file);
  board.read_from = file;
  apply_inputs(board, load_inputs(inputs_path(cfg.board_path)));
  return board;
}

}  // namespace pm
