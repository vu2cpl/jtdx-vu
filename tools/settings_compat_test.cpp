// JTDX-VU Qt 5 -> Qt 6 settings check.
//
// The ini keeps 17 JTDX-VU types as @Variant(<type name> <data>): the
// frequency list, the station list, rig enums, the waterfall palette ... If
// Qt 6 cannot read one, QSettings returns an invalid value and the program
// silently falls back to the default. This reads every key of an ini (use a
// COPY) through the program's own type registry and prints, per key, the type
// name and the value re-streamed with QDataStream::Qt_5_0, as hex. Build it
// against Qt 5 and against Qt 6 and diff the two outputs: they must be equal.
// Keys whose value is invalid print INVALID; the exit code is the number of
// them. With a second argument, every key is also written to that ini (the
// reverse check: write with the Qt 6 build, read the result with Qt 5).
//
// Build (macOS), against a built tree B and its Qt lib dir F
// (qt@5: /opt/homebrew/opt/qt@5/lib; official Qt 6: <prefix>/lib):
//   M="QtCore QtGui QtWidgets QtNetwork QtWebSockets QtSerialPort"
//   clang++ -std=c++17 -DQT5 -I. -I$B -F$F $(for m in $M; do echo -I$F/$m.framework/Headers; done) \
//     tools/settings_compat_test.cpp JTDXDateTime.cpp $B/libwsjt_qt.a $B/libwsjt_cxx.a \
//     $(for m in $M; do echo -framework $m; done) -L/opt/homebrew/lib -lhamlib \
//     -Wl,-rpath,$F -o settings_compat_test
// Run:  settings_compat_test copy-of-JTDX-VU.ini > out.txt

#include <cstdio>

#include <QApplication>
#include <QSettings>
#include <QDataStream>
#include <QIODevice>
#include <QByteArray>
#include <QStringList>
#include <QVariant>
#include <QMetaType>
#include <QScopedPointer>

#include "MetaDataRegistry.hpp"
#include "WFPalette.hpp"
#include "IARURegions.hpp"

// libwsjt_qt.a carries the rig and audio code, which refer to the decoder's
// shared buffers. They are never used here; these empty definitions only let
// the test link. Link JTDXDateTime.cpp as well.
char dec_data[64 << 20];
char foxcom_[1 << 20];
int icw[8192];
int itone[8192];
extern "C" void fil4_ (short *, int *, short *, int *, float *) {}
float gran () {return 0.f;}

int main (int argc, char * argv[])
{
  QApplication app {argc, argv};
  if (argc < 2)
    {
      std::fprintf (stderr, "usage: %s copy-of.ini\n", argv[0]);
      return 2;
    }
  register_types ();
  // the app registers these names when it first uses the types; the ini
  // stores them under these names
  qMetaTypeId<WFPalette::Colours> ();
  qMetaTypeId<IARURegions::Region> ();
  QSettings settings {QString::fromLocal8Bit (argv[1]), QSettings::IniFormat};
  QScopedPointer<QSettings> out_settings;
  if (argc > 2)
    {
      out_settings.reset (new QSettings {QString::fromLocal8Bit (argv[2]), QSettings::IniFormat});
      out_settings->clear ();
    }
  int invalid {0};
  auto keys = settings.allKeys ();
  keys.sort ();
  for (auto const& key : keys)
    {
      auto const v = settings.value (key);
      if (!v.isValid ())
        {
          std::printf ("%s\tINVALID\n", key.toUtf8 ().constData ());
          ++invalid;
          continue;
        }
      if (out_settings) out_settings->setValue (key, v);
      QByteArray bytes;
      {
        QDataStream out {&bytes, QIODevice::WriteOnly};
        out.setVersion (QDataStream::Qt_5_0);
        out << v;
      }
      std::printf ("%s\t%s\t%s\n", key.toUtf8 ().constData (), v.typeName (), bytes.toHex ().constData ());
    }
  std::fprintf (stderr, "%d keys, %d invalid\n", int (keys.size ()), invalid);
  return invalid;
}
