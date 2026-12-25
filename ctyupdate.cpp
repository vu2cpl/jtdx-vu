// JTDX-VU (VU2CPL): weekly country file (cty.dat) refresh.  See ctyupdate.h.

#include "ctyupdate.h"

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTemporaryFile>
#include <QDir>
#include <QDateTime>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QCoreApplication>

#include "logbook/countrydat.h"

namespace
{
  char const * const cty_url = "https://www.country-files.com/bigcty/cty.dat";
  char const * const cty_file_name = "cty.dat";
  int const stale_days = 7;
  qint64 const min_size = 100 * 1024;   // Big CTY is about 340 kB

  QString data_path ()
  {
    return QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.absoluteFilePath (cty_file_name);
  }

  QString version_of (QByteArray const& text)
  {
    auto const m = QRegularExpression {"=VER(\\d{4})(\\d{2})(\\d{2})"}.match (QString::fromLatin1 (text));
    return m.hasMatch () ? m.captured (3) + '-' + m.captured (2) + '-' + m.captured (1) : QString {};
  }
}

CtyUpdate::CtyUpdate (QObject * parent)
  : QObject {parent}
    // own manager: some JTDX code readAll()s every reply of the shared one
  , network_manager_ {new QNetworkAccessManager {this}}
{
}

QString CtyUpdate::version (QString const& path)
{
  QFile f {path};
  if (!f.open (QIODevice::ReadOnly)) return {};
  return version_of (f.readAll ());
}

void CtyUpdate::refresh_if_stale ()
{
  if (pending_) return;
  QFileInfo const fi {data_path ()};
  if (fi.exists () && fi.lastModified ().secsTo (QDateTime::currentDateTime ()) < stale_days * 86400) return;
  QNetworkRequest request {QUrl {cty_url}};
  request.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
  // country-files.com redirects browser user agents (Qt sends "Mozilla/5.0")
  // to its format page and serves the file only to programs
  request.setHeader (QNetworkRequest::UserAgentHeader, QString {"JTDX-VU/" + QCoreApplication::applicationVersion ()});
  pending_ = network_manager_->get (request);
  connect (pending_, &QNetworkReply::finished, this, [this, reply = pending_] {on_reply (reply);});
}

void CtyUpdate::on_reply (QNetworkReply * reply)
{
  pending_ = nullptr;
  reply->deleteLater ();
  QString error;
  QByteArray body;
  if (reply->error () != QNetworkReply::NoError)
    error = reply->errorString ();
  else
    {
      body = reply->readAll ();
      if (body.size () < min_size || version_of (body).isEmpty ())
        error = tr ("the reply is not a cty.dat file");
    }
  if (error.isEmpty ())
    {
      // load it with JTDX's own parser before it replaces anything
      QTemporaryFile tmp;
      if (!tmp.open () || tmp.write (body) != body.size () || !tmp.flush ())
        error = tr ("could not write a temporary file");
      else
        {
          CountryDat check;
          check.init (tmp.fileName (), "");
          check.load ();
          if (!check.find ("K1ABC").contains ("U.S.A.") || !check.find ("VU2ABC").contains ("India"))
            error = tr ("the downloaded file does not load");
        }
    }
  auto const path = data_path ();
  QString const old_version = version (QFile::exists (path) ? path : QString {":/"} + cty_file_name);
  if (error.isEmpty ())
    {
      QDir {}.mkpath (QFileInfo {path}.absolutePath ());
      QSaveFile file {path};
      if (!file.open (QIODevice::WriteOnly) || file.write (body) != body.size () || !file.commit ())
        error = tr ("could not save %1").arg (path);
    }
  if (!error.isEmpty ())
    {
      Q_EMIT status_message (tr ("Country file (cty.dat) update failed: %1").arg (error));
      return;
    }
  auto const new_version = version_of (body);
  if (new_version != old_version)
    {
      Q_EMIT status_message (tr ("Country file (cty.dat) updated to version %1").arg (new_version));
      Q_EMIT updated (new_version);
    }
  // same version: the saved copy is fresh again, nothing to reload
}
