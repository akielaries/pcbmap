#include "app/legend_panel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTextBrowser>
#include <QPainter>
#include <QVBoxLayout>
#include <cmath>

#include "app/color_ramps.h"

// a strip painted with the current ramp, low values on the left
class RampBar : public QWidget {
 public:
  using QWidget::QWidget;

  void set_ramp(const QString& name) {
    name_ = name;
    update();
  }

 protected:
  void paintEvent(QPaintEvent*) override {
    const std::vector<QColor>& stops = ramp_stops(name_);
    QLinearGradient gradient(0, 0, width(), 0);
    for (size_t k = 0; k < stops.size(); ++k) {
      gradient.setColorAt(static_cast<double>(k) / static_cast<double>(stops.size() - 1), stops[k]);
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QColor("#27303b"));
    painter.setBrush(gradient);
    painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 5, 5);
  }

 private:
  QString name_ = "heat";
};

namespace {

QString format_value(double v) {
  double a = std::abs(v);
  return QString::number(v, 'f', a >= 100.0 ? 0 : a >= 10.0 ? 1 : 2);
}

QLabel* muted_label() {
  auto* label = new QLabel;
  label->setProperty("muted", true);
  label->setWordWrap(true);
  return label;
}

const char* kProbeHint = "Move over a layer to read a value.";

}  // namespace

LegendPanel::LegendPanel(QWidget* parent) : QWidget(parent) {
  setFixedWidth(330);
  auto* column = new QVBoxLayout(this);
  column->setContentsMargins(14, 12, 14, 12);
  column->setSpacing(6);

  note_ = new QLabel;
  note_->setWordWrap(true);
  column->addWidget(note_);

  ramp_ = new RampBar;
  ramp_->setFixedHeight(12);
  column->addSpacing(4);
  column->addWidget(ramp_);

  auto* scale = new QHBoxLayout;
  low_ = muted_label();
  mid_ = muted_label();
  high_ = muted_label();
  mid_->setAlignment(Qt::AlignHCenter);
  high_->setAlignment(Qt::AlignRight);
  scale->addWidget(low_);
  scale->addWidget(mid_);
  scale->addWidget(high_);
  column->addLayout(scale);

  unit_ = muted_label();
  column->addWidget(unit_);

  probe_ = new QLabel(kProbeHint);
  probe_->setWordWrap(true);
  probe_->setTextFormat(Qt::RichText);
  probe_->setMinimumHeight(44);
  column->addSpacing(6);
  column->addWidget(probe_);

  report_ = muted_label();
  report_->setTextFormat(Qt::RichText);
  column->addSpacing(6);
  column->addWidget(report_);

  // what each refresh changed, newest first; takes whatever height is left
  auto* heading = new QLabel("<b>Recent changes</b>");
  column->addSpacing(8);
  column->addWidget(heading);
  changes_ = new QTextBrowser;
  changes_->setFrameShape(QFrame::NoFrame);
  column->addWidget(changes_, 1);
  show_changes({});

  auto* help = muted_label();
  help->setText("F1 lists the mouse and key controls");
  column->addWidget(help);
}

void LegendPanel::show_changes(const QStringList& entries) {
  changes_->setHtml(entries.isEmpty() ? "<span style='color:gray'>Save the board in KiCad or change an input, "
                                        "and what it did shows up here.</span>"
                                      : entries.join("<br>"));
}

void LegendPanel::show_map(const pm::Map* map) {
  bool has = map != nullptr;
  ramp_->setVisible(has);
  low_->setVisible(has);
  mid_->setVisible(has);
  high_->setVisible(has);
  unit_->setVisible(has);
  if (!has) {
    note_->setText("Open a board with File > Open (a .kicad_pcb or .kicad_pro).");
    return;
  }
  note_->setText(QString::fromStdString(map->note));
  ramp_->set_ramp(QString::fromStdString(map->ramp));
  low_->setText(format_value(map->min));
  high_->setText(format_value(map->max));
  mid_->setText(format_value(map->log ? std::sqrt(map->min * map->max) : (map->min + map->max) / 2.0));
  unit_->setText(QString::fromStdString(map->unit) + (map->log ? " (log scale)" : ""));
}

void LegendPanel::show_probe(const QString& text) {
  probe_->setText(text.isEmpty() ? kProbeHint : text);
}

void LegendPanel::show_report(const pm::Analysis& a) {
  const pm::Report& r = a.report;
  QStringList lines;
  if (r.heat_in_w > 0.0) {
    lines << QString("<b>Heat</b> %1 W in total, hottest spot +%2 C (%3 C in %4 C air)")
                 .arg(r.heat_in_w, 0, 'f', 2)
                 .arg(r.peak_rise_c, 0, 'f', 1)
                 .arg(r.peak_rise_c + r.ambient_c, 0, 'f', 0)
                 .arg(r.ambient_c, 0, 'f', 0);
    for (size_t k = 0; k < r.parts.size() && k < 5; ++k) {
      lines << QString("&nbsp; %1 &nbsp; %2 W &nbsp; +%3 C")
                   .arg(QString::fromStdString(r.parts[k].ref))
                   .arg(r.parts[k].watt, 0, 'f', 2)
                   .arg(r.parts[k].rise_c, 0, 'f', 1);
    }
  }
  if (r.has_dc) {
    lines << QString("<b>Supply</b> %1 A at %2 V, worst drop %3 mV, %4 W lost in copper")
                 .arg(r.dc_amp, 0, 'f', 2)
                 .arg(r.supply_volt, 0, 'f', 1)
                 .arg(r.worst_drop_mv, 0, 'f', 0)
                 .arg(r.copper_heat_w, 0, 'f', 2);
  }
  if (!r.pairs.empty()) {
    lines << "<b>Closest neighbours</b>";
    for (size_t k = 0; k < r.pairs.size() && k < 4; ++k) {
      const pm::CoupledPair& p = r.pairs[k];
      lines << QString("&nbsp; %1 / %2, %3 mm on %4")
                   .arg(QString::fromStdString(p.victim), QString::fromStdString(p.aggressor))
                   .arg(p.length_mm, 0, 'f', 0)
                   .arg(QString::fromStdString(a.layers[p.layer]));
    }
  }
  for (const std::string& w : a.warnings) {
    lines << QString("<span style='color:#f9b24b'>%1</span>").arg(QString::fromStdString(w).toHtmlEscaped());
  }
  for (const std::string& n : a.notes) {
    lines << QString::fromStdString(n).toHtmlEscaped();
  }
  report_->setText(lines.join("<br>"));
}
