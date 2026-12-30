#include "app/inputs_dialog.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>

#include "config/auto_config.h"
#include "config/guess_inputs.h"

namespace {

enum Column { kRef, kValue, kPower, kLoad, kSupply, kOhm, kColumns };

const char* kHeads[kColumns] = {"Part", "Value", "Heat (W)", "Draws (A)", "Supply in (V)", "Series (ohm)"};
const char* kTips[kColumns] = {
    "", "",
    "Heat the part makes, in watts. Lights the heat map.",
    "What the part takes from the supply: amps (0.6), or watts with a W (7.2W) for parts behind their own "
    "regulator, which draw more current as the supply voltage drops.",
    "Put the supply voltage on the one part the supply comes in through. A range such as 9-24 adds a "
    "voltage slider to the main window.",
    "Resistance of a fuse or switch that sits in the supply path, so the map can follow past it.",
};

// U2 before U10: letters first, then the number
std::pair<QString, int> ref_order(const std::string& ref) {
  static const QRegularExpression pattern("^([^0-9]*)([0-9]*)");
  auto m = pattern.match(QString::fromStdString(ref));
  return {m.captured(1), m.captured(2).toInt()};
}

std::string& slot(pm::PartInput& input, int column) {
  return column == kPower ? input.power : column == kLoad ? input.load : column == kSupply ? input.supply : input.ohm;
}

const std::string& slot(const pm::PartRow& row, int column) {
  return column == kPower ? row.power : column == kLoad ? row.load : column == kSupply ? row.supply : row.ohm;
}

}  // namespace

InputsDialog::InputsDialog(QWidget* parent) : QDialog(parent) {
  setWindowTitle("Part inputs");
  resize(760, 620);
  auto* column = new QVBoxLayout(this);

  intro_ = new QLabel;
  intro_->setWordWrap(true);
  column->addWidget(intro_);

  auto* row = new QHBoxLayout;
  filter_ = new QLineEdit;
  filter_->setPlaceholderText("find a part: U1, fuse, LDO ...");
  all_ = new QCheckBox("show every part");
  all_->setToolTip("small two-pad parts without numbers are hidden until this is ticked");
  guess_ = new QPushButton("Guess the rest");
  guess_->setToolTip("fills the empty cells with rules of thumb: the supply input and its voltage from names, "
                     "fuse resistance from the rating, chip heat from package size, a modest draw for whatever "
                     "hangs on the supply. values you typed are kept");
  row->addWidget(filter_, 1);
  row->addWidget(all_);
  row->addWidget(guess_);
  column->addLayout(row);

  table_ = new QTableWidget(0, kColumns);
  for (int c = 0; c < kColumns; ++c) {
    auto* head = new QTableWidgetItem(kHeads[c]);
    head->setToolTip(kTips[c]);
    table_->setHorizontalHeaderItem(c, head);
  }
  table_->verticalHeader()->hide();
  table_->horizontalHeader()->setSectionResizeMode(kValue, QHeaderView::Stretch);
  column->addWidget(table_, 1);

  connect(filter_, &QLineEdit::textChanged, this, &InputsDialog::apply_filter);
  connect(all_, &QCheckBox::toggled, this, &InputsDialog::apply_filter);
  connect(guess_, &QPushButton::clicked, this, &InputsDialog::guess);
  connect(table_, &QTableWidget::itemChanged, this, &InputsDialog::cell_edited);
}

void InputsDialog::show_parts(const std::vector<pm::PartRow>& parts, const QString& board_path) {
  // a re-solve after an edit brings the same parts back; leave the table and the
  // cursor alone in that case
  bool same = board_path == board_path_ && parts.size() == parts_.size() &&
              std::equal(parts.begin(), parts.end(), parts_.begin(),
                         [](const pm::PartRow& a, const pm::PartRow& b) { return a.ref == b.ref; });
  if (same && table_->rowCount() > 0) {
    return;
  }
  parts_ = parts;
  board_path_ = board_path;
  std::sort(parts_.begin(), parts_.end(),
            [](const pm::PartRow& a, const pm::PartRow& b) { return ref_order(a.ref) < ref_order(b.ref); });
  rebuild();
}

void InputsDialog::rebuild() {
  bool editable = !board_path_.isEmpty();
  guess_->setEnabled(editable);
  intro_->setText(editable
                      ? "Type what the layout cannot know. <b>Heat</b>: watts a part burns. <b>Supply in</b>: the "
                        "voltage, or a range like 9-24, on the one part the supply enters through. <b>Draws</b>: "
                        "amps each part takes from it, or watts written as 7.2W. <b>Series</b>: resistance of a fuse in the supply path. Values like 0.35, 350m "
                        "or 12 V all work; clear a cell to remove it. Grey values come from the schematic."
                      : "A JSON config is open and carries its own numbers, so this list is read-only. Open the "
                        "board file itself to type values here.");
  inputs_.clear();
  if (editable) {
    try {
      inputs_ = pm::load_inputs(pm::inputs_path(board_path_.toStdString()));
    } catch (const std::exception&) {
      // a broken file is reported by the solve; start the table from nothing
    }
  }

  QSignalBlocker quiet(table_);
  table_->setRowCount(static_cast<int>(parts_.size()));
  for (int r = 0; r < table_->rowCount(); ++r) {
    const pm::PartRow& part = parts_[r];
    auto typed = std::find_if(inputs_.begin(), inputs_.end(), [&](const pm::PartInput& i) { return i.ref == part.ref; });
    for (int c = 0; c < kColumns; ++c) {
      auto* item = new QTableWidgetItem;
      if (c == kRef || c == kValue) {
        item->setText(QString::fromStdString(c == kRef ? part.ref : part.value));
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
      } else {
        bool mine = typed != inputs_.end() && !slot(*typed, c).empty();
        item->setText(QString::fromStdString(mine ? slot(*typed, c) : slot(part, c)));
        if (!mine) {
          item->setForeground(palette().color(QPalette::Disabled, QPalette::Text));
        }
        if (!editable) {
          item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        }
      }
      table_->setItem(r, c, item);
    }
  }
  apply_filter();
}

pm::PartInput& InputsDialog::input_for(const std::string& ref) {
  auto it = std::find_if(inputs_.begin(), inputs_.end(), [&](const pm::PartInput& i) { return i.ref == ref; });
  if (it != inputs_.end()) {
    return *it;
  }
  inputs_.push_back({ref, {}, {}, {}, {}});
  return inputs_.back();
}

void InputsDialog::cell_edited(QTableWidgetItem* item) {
  std::string text = item->text().trimmed().toStdString();
  if (!text.empty() && !pm::parse_quantity(text)) {
    item->setForeground(QColor("#ff6b6b"));
    item->setToolTip("not a number");
    return;
  }
  item->setForeground(palette().color(QPalette::Text));
  item->setToolTip({});
  slot(input_for(parts_[item->row()].ref), item->column()) = text;
  try {
    pm::save_inputs(pm::inputs_path(board_path_.toStdString()), inputs_);
    qInfo().noquote() << "input:" << table_->item(item->row(), kRef)->text() << kHeads[item->column()] << "="
                      << (text.empty() ? QString("(cleared)") : item->text().trimmed());
  } catch (const std::exception& e) {
    intro_->setText(QString("<b>%1</b>").arg(e.what()));
  }
}

void InputsDialog::guess() {
  try {
    // guess on top of what is already there, so typed and schematic values stay
    std::string board_path = board_path_.toStdString();
    pm::Board board = pm::read_board(board_path);
    pm::apply_inputs(board, inputs_);
    for (const pm::PartInput& g : pm::guess_inputs(board)) {
      pm::PartInput& mine = input_for(g.ref);
      for (int c = kPower; c < kColumns; ++c) {
        std::string& cell = slot(mine, c);
        const std::string& guessed = c == kPower ? g.power : c == kLoad ? g.load : c == kSupply ? g.supply : g.ohm;
        if (cell.empty()) {
          cell = guessed;
        }
      }
    }
    pm::save_inputs(pm::inputs_path(board_path), inputs_);
    rebuild();
  } catch (const std::exception& e) {
    intro_->setText(QString("<b>%1</b>").arg(e.what()));
  }
}

void InputsDialog::apply_filter() {
  QString want = filter_->text().trimmed();
  for (int r = 0; r < table_->rowCount(); ++r) {
    const pm::PartRow& part = parts_[r];
    bool has_number = false;
    for (int c = kPower; c < kColumns; ++c) {
      has_number = has_number || !table_->item(r, c)->text().isEmpty();
    }
    // chips, connectors, fuses and inductors are where the numbers go; the sea of
    // capacitors and resistors only gets in the way
    QString letters = ref_order(part.ref).first;
    bool hardware = letters == "H" || letters == "TP" || letters == "FID";
    bool likely = (part.pads >= 3 && !hardware) || letters == "F" || letters == "L" || letters == "FB";
    bool match = want.isEmpty() || table_->item(r, kRef)->text().contains(want, Qt::CaseInsensitive) ||
                 table_->item(r, kValue)->text().contains(want, Qt::CaseInsensitive);
    table_->setRowHidden(r, !(match && (all_->isChecked() || has_number || likely || !want.isEmpty())));
  }
}
