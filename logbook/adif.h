// This source code file was last time modified by Arvo ES1JA on January 29th, 2017
// All changes are shown in the patch file coming together with the full JTDX source code.

/*
 * Reads an ADIF log file into memory
 * Searches log for call, band and mode
 * VK3ACF July 2013
 */


#ifndef __ADIF_H
#define __ADIF_H

#if defined (QT5)
#include <QList>
#include <QString>
#include <QMultiHash>
#else
#include <QtGui>
#endif
#include "countrydat.h"

class QDateTime;

class ADIF
{
    public:
        void init(QString filename);
        void init(QString filename, CountryDat* countries);
        void load(const QString mycall,const QString mygrid,const QString mydate);
        // JTDX-VU: take worked-before data from a Club Log ADIF export instead
        // of the local log.  Local QSOs from 'since' (yyyyMMddhhmmss) onward are
        // still added, covering QSOs made after the last Club Log fetch.  With
        // confirmedOnly, Club Log QSOs not confirmed by QSL/LoTW/eQSL are skipped.
        void setClubLog(const QString filename, bool confirmedOnly, const QString since);
        void add(const QString call, const QString band, const QString mode, const QString date, const QString gridsquare, const QString name);
        bool match(const QString call, const QString band="", const QString mode="");
        bool matchPx(const QString call, const QString band="", const QString mode="");
        bool getData(const QString call, QString &gridsquare, QString &name);
        bool matchCqz(const QString Cqz, const QString band="", const QString mode="");
        bool matchItuz(const QString Ituz, const QString band="", const QString mode="");
        bool matchCountry(const QString countryName, const QString band="", const QString mode="");
        // JTDX-VU: worked this entity, on any band, in a mode of the same DXCC
        // award group as 'mode' (see dxccModeGroup); true when 'mode' is empty
        bool matchCountryModeGroup(const QString countryName, const QString mode);
        bool matchGrid(const QString gridsquare, const QString band="", const QString mode="");
        QList<QString> getCallList();
        int getCount(const QString mode="");

        // open ADIF file and append the QSO details. Return true on success
        bool addQSOToFile(const QString hisCall, const QString hisGrid, const QString mode, const QString rptSent, const QString rptRcvd, QDateTime const& dateTimeOn, QDateTime const& dateTimeOff, const QString band,
                                const QString comments, const QString name, const QString strDialFreq, const QString m_myCall, const QString m_myGrid, const QString m_txPower,const bool send_to_eqsl, const QString extra = QString {});

        static QString bandFromFrequency(double dialFreq);
        // JTDX-VU: the DXCC award's three mode groups, as MSHV and DXCA count
        // them: "CW", "PHONE" (SSB/AM/FM and digital voice) or "DATA"
        // (everything else: FT8, FT4, RTTY, PSK, JTTY ...); "" for no mode
        static QString dxccModeGroup(QString const& mode);
        // JTDX-VU: the worked-status key of a CountryDat::find() result
        // ("continent,prefix,name,cqz,ituz" split on ','): prefix + name,
        // without the continent, so the CQ/WAE-only parts of one DXCC entity
        // (IG9/IH9 in Africa, Italy in Europe) count as that one entity
        static QString dxccKey(QStringList const& items);

    private:
        struct QSO
        {
            QString call,band,mode,date,gridsquare,name;
        };

        QHash<QString, int> _counts;
        QMultiHash<QString, QSO> _data;
        QHash<QString, int> _cqzWorked;
        QHash<QString, int> _ituzWorked;
        QHash<QString, int> _countriesWorked;
        QHash<QString, int> _gridsWorked;
        QHash<QString, int> _pxsWorked;
        QHash<QString, int> _callsWorked;
        QHash<QString, int> _cqzbandWorked;
        QHash<QString, int> _ituzbandWorked;
        QHash<QString, int> _countriesbandWorked;
        QHash<QString, int> _gridsbandWorked;
        QHash<QString, int> _pxsbandWorked;
        QHash<QString, int> _callsbandWorked;
        QHash<QString, int> _cqzmodeWorked;
        QHash<QString, int> _ituzmodeWorked;
        QHash<QString, int> _countriesmodeWorked;
        QHash<QString, int> _countriesmodegroupWorked;   // JTDX-VU: country + '|' + dxccModeGroup
        QHash<QString, int> _gridsmodeWorked;
        QHash<QString, int> _pxsmodeWorked;
        QHash<QString, int> _callsmodeWorked;
        QHash<QString, int> _cqzbandmodeWorked;
        QHash<QString, int> _ituzbandmodeWorked;
        QHash<QString, int> _countriesbandmodeWorked;
        QHash<QString, int> _gridsbandmodeWorked;
        QHash<QString, int> _pxsbandmodeWorked;
        QHash<QString, int> _callsbandmodeWorked;
        QString _filename;
        QString _clublogFilename;
        bool _clublogConfirmedOnly = false;
        QString _clublogSince;
        CountryDat _countries;

        void _loadFile(const QString filename, const QString mycall, const QString mygrid, const QString mydate, bool confirmedOnly);

        QString _extractField(const QString line, const QString fieldName);
};


#endif

