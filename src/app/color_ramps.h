#pragma once

#include <QColor>
#include <QString>
#include <vector>

/// colour ramps tuned for a dark background: low values stay dim, high values glow
/// names: heat, cool, violet. unknown names fall back to heat
const std::vector<QColor>& ramp_stops(const QString& name);

/// the ramp sampled into 256 rgb triples, ready to upload as a texture
std::vector<unsigned char> ramp_table(const QString& name);
