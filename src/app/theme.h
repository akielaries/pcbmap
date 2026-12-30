#pragma once

#include <QColor>
#include <QString>
#include <vector>

/// the colours of the window; picked in preferences
struct Theme {
  QString name;
  QColor window;       ///< bars and side panel
  QColor raised;       ///< buttons and input fields
  QColor line;         ///< borders and separators
  QColor text;
  QColor muted;        ///< secondary text
  QColor accent;
  QColor view_top;     ///< the 3d view's backdrop fades from this at the top...
  QColor view_bottom;  ///< ...to this at the bottom
};

/// all themes, the default first
const std::vector<Theme>& themes();
/// falls back to the default when the name is unknown
const Theme& theme_named(const QString& name);
/// the qt style sheet that dresses the widgets in a theme
QString style_sheet(const Theme& theme);
