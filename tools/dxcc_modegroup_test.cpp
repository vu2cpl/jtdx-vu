// JTDX-VU DXCC "per mode" check: ADIF::dxccModeGroup and
// ADIF::matchCountryModeGroup, which the Club Log "New mode" alert, the
// decode window's "New DXCC on Mode" colour and the auto-seq wanted rank use.
// A confirmed RTTY QSO must cover FT8 (both are Data for DXCC), as MSHV and
// DXCA count it; the old exact-name check called Cameroon on FT8 a new mode.
//
// Build (macOS, Homebrew qt@5):
//   Q=/opt/homebrew/opt/qt@5; M=$(mktemp -d)
//   clang++ -std=c++17 -DQT5 -I. -F$Q/lib -I$Q/lib/QtCore.framework/Headers \
//     -framework QtCore -Wl,-rpath,$Q/lib \
//     tools/dxcc_modegroup_test.cpp logbook/adif.cpp logbook/countrydat.cpp Radio.cpp \
//     -o $M/dxcc_modegroup_test
// Build (Linux):
//   M=$(mktemp -d)
//   g++ -std=c++17 -fPIC -DQT5 -I. tools/dxcc_modegroup_test.cpp logbook/adif.cpp \
//     logbook/countrydat.cpp Radio.cpp $(pkg-config --cflags --libs Qt5Core) \
//     -o $M/dxcc_modegroup_test
// Run: $M/dxcc_modegroup_test path/to/cty.dat
//   (the cty.dat shipped in the app's Resources/jtdx; prints each check,
//   exits 1 if any failed)

#include <QCoreApplication>
#include <QFile>
#include <QString>
#include <QTemporaryDir>
#include <cstdio>

#include "logbook/adif.h"
#include "logbook/countrydat.h"

namespace
{
  int failures = 0;

  void check (bool ok, char const * what)
  {
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
  }

  // a Club Log style export: header, then one record per line
  QByteArray const export_adif =
    "test export\n<EOH>\n"
    // Cameroon: phone, CW and RTTY confirmed by card, FT8 not confirmed
    "<CALL:5>TJ2TT<QSO_DATE:8>20180316<TIME_ON:4>1200<BAND:3>20M<MODE:3>SSB<QSL_RCVD:1>V<EOR>\n"
    "<CALL:5>TJ2TT<QSO_DATE:8>20180316<TIME_ON:4>1300<BAND:3>17M<MODE:2>CW<QSL_RCVD:1>V<EOR>\n"
    "<CALL:5>TJ2TT<QSO_DATE:8>20180316<TIME_ON:4>1400<BAND:3>20M<MODE:4>RTTY<QSL_RCVD:1>V<EOR>\n"
    "<CALL:5>TJ1GD<QSO_DATE:8>20261110<TIME_ON:4>1500<BAND:3>20M<MODE:3>FT8<QSL_RCVD:1>N<EOR>\n"
    // Mongolia: SSB only, confirmed
    "<CALL:5>JT1CO<QSO_DATE:8>20200101<TIME_ON:4>1000<BAND:3>20M<MODE:3>SSB<LOTW_QSL_RCVD:1>Y<EOR>\n"
    // Chad: FT4 (MFSK + SUBMODE), confirmed
    "<CALL:5>TT8XX<QSO_DATE:8>20240101<TIME_ON:4>1000<BAND:3>15M<MODE:4>MFSK<SUBMODE:3>FT4<LOTW_QSL_RCVD:1>Y<EOR>\n"
    // Italy: one confirmed QSO with the mainland
    "<CALL:5>I2XYZ<QSO_DATE:8>20220101<TIME_ON:4>1000<BAND:3>20M<MODE:3>FT8<LOTW_QSL_RCVD:1>Y<EOR>\n"
    // DF8RU on QO-100: FT4 that Club Log keeps as MODE MFSK with no SUBMODE
    "<CALL:5>DF8RU<QSO_DATE:8>20261006<TIME_ON:6>145852<BAND:4>13CM<MODE:4>MFSK<PROP_MODE:3>SAT<QSL_RCVD:1>Y<EOR>\n"
    // W1CW: CW only
    "<CALL:4>W1CW<QSO_DATE:8>20250101<TIME_ON:4>1000<BAND:3>20M<MODE:2>CW<QSL_RCVD:1>Y<EOR>\n";
}

int main (int argc, char * argv[])
{
  QCoreApplication app {argc, argv};
  if (argc < 2 || !QFile::exists (argv[1]))
    {
      std::fprintf (stderr, "usage: %s path/to/cty.dat\n", argv[0]);
      return 2;
    }

  // the groups themselves
  check (ADIF::dxccModeGroup ("FT8") == "DATA", "FT8 is Data");
  check (ADIF::dxccModeGroup ("rtty") == "DATA", "RTTY is Data (case-insensitive)");
  check (ADIF::dxccModeGroup ("JTTY") == "DATA", "JTTY is Data");
  check (ADIF::dxccModeGroup ("CW") == "CW", "CW is CW");
  check (ADIF::dxccModeGroup ("SSB") == "PHONE", "SSB is Phone");
  check (ADIF::dxccModeGroup ("FM") == "PHONE", "FM is Phone");
  check (ADIF::dxccModeGroup ("DIGITALVOICE") == "PHONE", "digital voice is Phone");
  check (ADIF::dxccModeGroup ("").isEmpty (), "no mode, no group");

  QTemporaryDir dir;
  auto const path = dir.filePath ("clublog_log.adi");
  QFile f {path};
  if (!f.open (QIODevice::WriteOnly) || f.write (export_adif) != export_adif.size ()) return 2;
  f.close ();

  CountryDat countries;
  countries.init (argv[1], "");
  countries.load ();
  auto entity = [&] (char const * call) {
    return ADIF::dxccKey (countries.find (call).split (','));
  };
  auto const cameroon = entity ("TJ1GD");
  auto const mongolia = entity ("JT1CO");
  auto const chad = entity ("TT8XX");
  check (!cameroon.isEmpty () && !mongolia.isEmpty () && !chad.isEmpty (), "cty.dat resolves the test calls");

  // stale exact-call exceptions: the 2022 cty.dat put W9CG (Illinois) in American Samoa
  check (countries.find ("W9CG").contains ("U.S.A."), "W9CG is U.S.A. (current Big CTY)");

  // CQ/WAE-only '*' entities are part of their DXCC parent (IH9 is Italy)
  check (entity ("IH9YMC") == entity ("I2XYZ"), "IH9YMC (Pantelleria) is DXCC Italy");
  check (entity ("IG9A") == entity ("I2XYZ"), "IG9 (Lampedusa) is DXCC Italy");
  check (entity ("IT9ABC") == entity ("I2XYZ"), "IT9 (Sicily) is DXCC Italy");
  check (entity ("4U1VIC") == entity ("OE1ABC"), "4U1V is DXCC Austria");
  check (entity ("TA1ABC") == entity ("TA2ABC"), "TA1 is DXCC Turkey");
  check (entity ("JW/LA1ABC") != entity ("I2XYZ") && !entity ("JW/LA1ABC").isEmpty (), "Svalbard stays Svalbard");
  {
    auto const ih9 = countries.find ("IH9YMC").split (',');
    check (ih9.size () == 5 && ih9[0] == "AF" && ih9[3] == "33" && ih9[4] == "37",
           "IH9 keeps its own continent (AF) and zones (CQ 33, ITU 37)");
  }

  // Club Log with "Confirmed only" ticked: the unconfirmed TJ1GD FT8 is skipped
  ADIF adif;
  adif.init ("", &countries);
  adif.setClubLog (path, true, "");
  adif.load ("", "", "");

  check (adif.matchCountry (cameroon, "", ""), "Cameroon worked");
  check (adif.matchCountry (cameroon, "", "FT8"), "per-mode lookups use the group too: confirmed RTTY covers Cameroon FT8");
  // all data modes count as one for the callsign and the band (Manoj 12-12-2026)
  check (adif.match ("DF8RU", "13cm", "FT8"), "DF8RU worked FT4 (MFSK, no SUBMODE) on 13cm: FT8 on 13cm not new");
  check (adif.match ("DF8RU", "", "JT65"), "DF8RU: any data mode is worked");
  check (!adif.match ("DF8RU", "13cm", "CW"), "DF8RU: CW on 13cm is still new");
  check (!adif.match ("W1CW", "20m", "FT8"), "W1CW, CW only: FT8 is new");
  check (adif.match ("W1CW", "20m", "CW"), "W1CW CW on 20m worked");
  check (adif.matchCountryModeGroup (cameroon, "FT8"), "Cameroon FT8 covered by confirmed RTTY (TJ1GD on 12m: no New mode)");
  check (adif.matchCountryModeGroup (cameroon, "FT4"), "Cameroon FT4 covered by confirmed RTTY");
  check (adif.matchCountryModeGroup (cameroon, "CW"), "Cameroon CW confirmed");
  check (adif.matchCountryModeGroup (cameroon, "USB"), "Cameroon USB covered by confirmed SSB");
  check (!adif.matchCountryModeGroup (mongolia, "FT8"), "Mongolia, SSB only: FT8 is still a new mode");
  check (!adif.matchCountryModeGroup (mongolia, "CW"), "Mongolia, SSB only: CW is still a new mode");
  check (adif.matchCountryModeGroup (chad, "FT8"), "Chad: FT4 (MFSK submode) covers FT8");
  check (adif.matchCountryModeGroup (mongolia, ""), "no mode: nothing to flag");
  check (adif.matchCountry (entity ("IH9YMC"), "", ""), "confirmed Italy QSO: IH9YMC is not a new DXCC");
  check (!adif.matchCountry (entity ("IH9YMC"), "40m", ""), "IH9YMC on 40m is still a new band (Italy only on 20m)");

  // all QSOs: the unconfirmed TJ1GD FT8 counts as well
  ADIF all;
  all.init ("", &countries);
  all.setClubLog (path, false, "");
  all.load ("", "", "");
  check (all.matchCountry (cameroon, "", "FT8"), "all QSOs: Cameroon FT8 by exact name");
  check (all.matchCountryModeGroup (cameroon, "FT8"), "all QSOs: Cameroon FT8 by group");

  // a QSO logged now (ADIF::add) feeds the group too
  all.add ("JT1CO", "40m", "FT8", "20261117", "", "");
  check (all.matchCountryModeGroup (mongolia, "RTTY"), "after logging FT8, Mongolia RTTY is covered");

  std::printf (failures ? "%d FAILED\n" : "all passed\n", failures);
  return failures ? 1 : 0;
}
