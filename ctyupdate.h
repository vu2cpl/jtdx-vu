// JTDX-VU (VU2CPL): keeps the country file (AD1C Big CTY, cty.dat) current.
//
// The cty.dat built into the app is only as new as the release, and the one
// inherited from JTDX was from 22-02-2022: its stale exact-call exceptions put
// W9CG (Illinois) in American Samoa (13-12-2026).  LogBook already prefers a
// cty.dat in the profile's data folder over the built-in one, so this fetches
// Big CTY into that folder once a week, checks that it loads, and asks for a
// logbook reload when the version changed.

#ifndef CTYUPDATE_H
#define CTYUPDATE_H

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

class CtyUpdate final
  : public QObject
{
  Q_OBJECT

public:
  explicit CtyUpdate (QObject * parent = nullptr);

  void refresh_if_stale ();             // fetch when the data-folder copy is missing or over a week old

  static QString version (QString const& path);  // "VER20261130" -> "30-11-2026", "" if none

  Q_SIGNAL void updated (QString const& version) const;   // new cty.dat written: reload the logbook
  Q_SIGNAL void status_message (QString const&) const;

private:
  void on_reply (QNetworkReply *);

  QNetworkAccessManager * network_manager_;
  QNetworkReply * pending_ {nullptr};
};

#endif
