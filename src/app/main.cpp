// pcbmap: copper layers of a kicad board as a 3d stack with physical maps on them
//   pcbmap board.kicad_pcb
//   pcbmap                          reopens the last board
// extras, mostly for testing:
//   --mode <heat|current|drop|xtalk>   start on this map
//   --quiet                            no progress lines on the terminal
//   --screenshot <file.png>            save the window once results are drawn, then quit
//   --after <n>                        with --screenshot: wait for the n-th result (live update tests)
//   --press <keys>                     with --screenshot: type these keys into the view first, e.g. "F"
//   --wait <ms>                        with --press: how long to let the move play before the shot

#include <csignal>

#include <QApplication>
#include <QCommandLineParser>
#include <QKeyEvent>
#include <QLoggingCategory>
#include <QSurfaceFormat>
#include <QTimer>

#include "app/inputs_dialog.h"
#include "app/main_window.h"
#include "app/stack_view.h"

namespace {
// set from the signal handler, read by a timer in the event loop
volatile std::sig_atomic_t g_stop = 0;
}  // namespace

int main(int argc, char** argv) {
  QSurfaceFormat format;
  format.setVersion(3, 3);
  format.setProfile(QSurfaceFormat::CoreProfile);
  format.setSamples(4);
  QSurfaceFormat::setDefaultFormat(format);

  QApplication app(argc, argv);
  app.setApplicationName("pcbmap");
  app.setOrganizationName("pcbmap");

  // progress goes to the terminal the app was started from: one line per event
  qSetMessagePattern("%{time hh:mm:ss.zzz}  %{message}");

  QCommandLineParser args;
  args.addHelpOption();
  args.addPositionalArgument("file", "a .kicad_pcb");
  args.addOption({"mode", "map to start on", "id"});
  args.addOption({"screenshot", "save the window to this png and quit", "file"});
  args.addOption({"after", "take the screenshot after this many results", "n", "1"});
  args.addOption({"inputs", "with --screenshot: also open the part inputs table and save a picture of it", "file"});
  args.addOption({"zoom", "with --screenshot: zoom in by this factor first", "factor"});
  args.addOption({"quiet", "print nothing to the terminal except errors"});
  args.addOption({"volt", "input voltage to solve at when the supply is a range", "volts"});
  args.addOption({"press", "keys to type into the view before the screenshot", "keys"});
  args.addOption({"wait", "milliseconds between the keys and the screenshot", "ms", "900"});
  args.process(app);
  if (args.isSet("quiet")) {
    QLoggingCategory::setFilterRules("default.info=false");
  }
  MainWindow window;
  if (args.isSet("mode")) {
    window.prefer_mode(args.value("mode"));
  }
  window.keep_settings(!args.isSet("screenshot"));
  // ctrl+c in the terminal closes the window the normal way, so settings are kept
  std::signal(SIGINT, [](int) { g_stop = 1; });
  std::signal(SIGTERM, [](int) { g_stop = 1; });
  QTimer stop_watch;
  QObject::connect(&stop_watch, &QTimer::timeout, &window, [&window] {
    if (g_stop) {
      window.close();
    }
  });
  stop_watch.start(150);
  window.set_supply_volt(args.value("volt").toDouble());
  if (args.positionalArguments().isEmpty()) {
    window.open_last();
  } else {
    window.open(args.positionalArguments().first());
  }
  window.show();

  if (args.isSet("screenshot")) {
    QString file = args.value("screenshot");
    int wanted = args.value("after").toInt();
    // upper case is the plain key, lower case the same key with shift
    QString keys = args.value("press");
    int wait = args.value("wait").toInt();
    QString table = args.value("inputs");
    float zoom = args.value("zoom").toFloat();
    QObject::connect(&window, &MainWindow::shown_result, &window, [&window, file, wanted, keys, wait, table, zoom](int count) {
      if (count != wanted) {
        return;
      }
      if (!table.isEmpty()) {
        window.inputs()->grab().save(table);
      }
      // give the view one frame to upload and draw, then play the keys and grab it
      QTimer::singleShot(300, &window, [&window, file, keys, wait, zoom] {
        for (QChar key : keys) {
          Qt::KeyboardModifiers mods = key.isUpper() ? Qt::NoModifier : Qt::ShiftModifier;
          QKeyEvent press(QEvent::KeyPress, key.toUpper().unicode(), mods);
          QApplication::sendEvent(window.view(), &press);
        }
        QTimer::singleShot(keys.isEmpty() ? 0 : wait, &window, [&window, file, zoom] {
          if (zoom > 0.0f) {
            window.view()->zoom_now(zoom);
          }
          // one more frame so the zoomed view is what gets saved
          QTimer::singleShot(200, &window, [&window, file] {
            window.grab().save(file);
            QApplication::quit();
          });
        });
      });
    });
  }
  return app.exec();
}
