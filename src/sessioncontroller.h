// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "alcoholcalculationservice.h"
#include "check.h"
#include "entry.h"
#include "guest.h"
#include "session.h"
#include "standardentrymodel.h"
#include "variantconversion.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

#include <optional>

class AppSettings;
class BeerHistoryModel;
class CheckModel;

// The changes of the check editing dialog (SPEC.MD 3.14), applied together by SessionController::applyCheckEdit()
struct CheckEdit
{
    // The new average beer consumption time in minutes: an override of the check's value (empty = not changed)
    std::optional<int> averageMinutes;
    // The ids of the entries that are removed
    QList<qint64> removedEntryIds;
    // The items that are added as new entries with counter 1 (in this order, after the existing entries)
    QList<Item> addedItems;
    // The primary entry after the change: an existing entry that stays (primaryEntryId), or the added item with the index
    // primaryAddedIndex when that is not negative
    qint64 primaryEntryId = -1;
    int primaryAddedIndex = -1;
};

// The life cycle of the current session on the check screen (SPEC.MD 3.7): New -> Active (a check type is chosen)
// -> Closed ("New session", which also creates the next New session). It reads and writes through the repositories; every
// change is one transaction and the check model is switched to the check of the new current session.
class SessionController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    // True once a check type was chosen; false in the New state (the check screen then offers the two check types)
    Q_PROPERTY(bool started READ isStarted NOTIFY changed FINAL)
    // The name of the session; empty in the New state
    Q_PROPERTY(QString name READ name NOTIFY changed FINAL)
    // The id of the current check (the tally marks of a beer check are a function of it)
    Q_PROPERTY(qint64 checkId READ checkId NOTIFY changed FINAL)
    // True while the active session has a beer check (3.8); false for a standard check and in the New state
    Q_PROPERTY(bool beerCheck READ isBeerCheck NOTIFY changed FINAL)
    // The primary item of the beer check (the current values of the item while the check is open) and its counter: the number of beers counted so far
    Q_PROPERTY(QString beerName READ beerName NOTIFY changed FINAL)
    Q_PROPERTY(QVariant beerVolumeMl READ beerVolumeMl NOTIFY changed FINAL)
    Q_PROPERTY(QVariant beerAlcohol READ beerAlcohol NOTIFY changed FINAL)
    Q_PROPERTY(int beerCount READ beerCount NOTIFY changed FINAL)
    // The category (ItemCategory) of the primary item: it decides the glass of the entry area (beer when there is none)
    Q_PROPERTY(int beerCategory READ beerCategory NOTIFY changed FINAL)
    // The total of the beer check: the sum over all entries of the price of the item times the counter, an entry
    // without a price counting 0 (SPEC.MD 3.17 point 9); `hasBeerTotal` is false when the sum is not greater than 0
    Q_PROPERTY(bool hasBeerTotal READ hasBeerTotal NOTIFY changed FINAL)
    Q_PROPERTY(double beerTotal READ beerTotal NOTIFY changed FINAL)
    // The marks of the tally of the beer check: one per counted unit of every entry, entry after entry in the order of the
    // entries, each of the set of its category (BeerMarks::mark, SPEC.MD 3.8 rule 3); empty for any other check
    Q_PROPERTY(QList<int> tallyMarks READ tallyMarks NOTIFY changed FINAL)
    // The addition records of the primary entry of the current check, newest first (3.14)
    Q_PROPERTY(BeerHistoryModel *beerHistory READ beerHistory CONSTANT FINAL)
    // The entries of the current beer check except the primary one: the list that unfolds under the primary entry (3.14)
    Q_PROPERTY(StandardEntryModel *standardEntries READ standardEntries CONSTANT FINAL)
    // The time of the last record of the primary entry in milliseconds since the epoch, -1 when there is none (a Phase 2 check has none)
    Q_PROPERTY(qint64 lastBeerAt READ lastBeerAt NOTIFY changed FINAL)
    // The current average beer consumption time of the guest in minutes, calculated from the guest and the beer records
    // (SPEC.MD 3.14); it drives the glass
    Q_PROPERTY(double averageBeerMinutes READ averageBeerMinutes NOTIFY changed FINAL)
    // The alcohol concentration in per mille and the time (milliseconds since the epoch) at which the guest gets sober
    // (SPEC.MD 3.15); calculated from the guest, the beer of the check and its beer records. Both are 0 / -1 without
    // beer records: no estimate. At 0 per mille `soberAt` is the time of the calculation.
    Q_PROPERTY(double alcoholPromile READ alcoholPromile NOTIFY alcoholChanged FINAL)
    Q_PROPERTY(qint64 soberAt READ soberAt NOTIFY alcoholChanged FINAL)

public:
    // The model shows the check of the current session (it is switched when the session changes)
    explicit SessionController(CheckModel *checkModel, QObject *parent = nullptr);

    // The alcohol metering of the settings is used by the estimate and the estimate is calculated again when it changes
    // (SPEC.MD 3.17 point 1); the notifications switch decides whether the reminders are scheduled (point 3). The settings
    // must outlive the controller. Without settings the metering is continuous and the notifications are on.
    void setSettings(AppSettings *settings);

    bool isStarted() const { return m_session && m_session->state == SessionState::Active; }
    QString name() const { return m_session ? m_session->name : QString(); }

    qint64 checkId() const { return m_check ? m_check->id : -1; }
    // The id of the primary entry of the current check, -1 when there is none
    qint64 primaryEntryId() const { return m_check ? m_check->primaryEntryId : -1; }
    bool isBeerCheck() const { return isStarted() && m_check && m_check->type == CheckType::Beer; }
    QString beerName() const { return m_primary ? m_primary->item.name : QString(); }
    QVariant beerVolumeMl() const { return m_primary ? VariantConversion::toVariant(m_primary->item.volumeMl) : QVariant(); }
    QVariant beerAlcohol() const { return m_primary ? VariantConversion::toVariant(m_primary->item.alcohol) : QVariant(); }
    int beerCategory() const { return m_primary ? int(m_primary->item.category) : int(ItemCategory::Beer); }
    int beerCount() const { return m_primary ? m_primary->count : 0; }
    bool hasBeerTotal() const { return isBeerCheck() && m_beerTotal > 0; }
    double beerTotal() const { return hasBeerTotal() ? m_beerTotal : 0.0; }
    QList<int> tallyMarks() const { return m_tallyMarks; }
    BeerHistoryModel *beerHistory() const { return m_beerHistory; }
    StandardEntryModel *standardEntries() const { return m_standardEntryModel; }
    qint64 lastBeerAt() const;
    double averageBeerMinutes() const { return m_averageBeerMinutes; }
    double alcoholPromile() const { return m_alcoholPromile; }
    qint64 soberAt() const { return m_soberAt; }

    // New -> Active with a standard check. `locationId` is the id of the chosen location (3.12): the session gets its name
    // as the address and is named "<location> - <date>"; -1 = no location. Returns false (nothing changes) in any other
    // state, or when there is no such location.
    Q_INVOKABLE bool startStandardCheck(qint64 locationId = -1);
    // New -> Active with a beer check whose primary entry is the item with the given id (a beer, wine or drink; the entry
    // follows the item while the check is open, the counter is 0), with the location as above. Returns false (nothing changes) in any other
    // state, or when there is no such item (or it is food) or location.
    Q_INVOKABLE bool startBeerCheck(qint64 menuItemId, qint64 locationId = -1);
    // Changes the name of the active session (the title of the check screen, SPEC.MD 3.7). The name is trimmed and must not
    // be empty; the date and the location are not touched. Returns false (nothing changes) in the New state, for an empty
    // name and when it cannot be stored.
    Q_INVOKABLE bool renameSession(const QString &name);
    // Counts one more beer of the beer check: stores the counter of the primary entry and an addition record of it with the
    // current time in one transaction. False when there is no beer check.
    Q_INVOKABLE bool addBeer();
    // Takes the last counted beer back (the undo of 3.8 rule 5) and deletes its record. False when there is no beer
    // check or the counter is 0.
    Q_INVOKABLE bool removeLastBeer();
    // Applies the changes of the check editing dialog to the beer check in one transaction (SPEC.MD 3.14): the new entries
    // (counter 1, with their first addition record now), the primary entry, the removed entries and the override of the
    // average (only the records of the primary entry after this moment count then). The glass, the history, the total, the
    // alcohol estimate and the reminders follow the result. False (nothing changes) when there is no beer check or the
    // change breaks a rule of the beer check (a duplicate item, food, no entry left).
    bool applyCheckEdit(const CheckEdit &edit);
    // Active -> Closed and a fresh New session. A session without any entry (no row of a standard check, no beer of a
    // beer check) is deleted instead of closed (3.11.1). Returns false (nothing changes) in the New state.
    Q_INVOKABLE bool newSession();

    // Calculates the alcohol concentration and the sober time again for the current time (also done once a minute)
    Q_INVOKABLE void refreshAlcohol();

public slots:
    // Calculates the average beer consumption time again (the guest was edited); emits changed() when it differs
    void refreshAverage();
    // Schedules the reminders of a missed beer again from the last beer record, the average and the grace period of the
    // guest (SPEC.MD 3.16); no reminders without a beer record or while the notifications are switched off. Also done
    // when the average or the grace period changes, a beer is added or taken back, the session starts or ends, and at
    // the start of the application: the application connects it to the change of the language as well.
    void rescheduleReminders();
    // The notifications switch changed (SPEC.MD 3.17 point 3): off cancels the reminders, on schedules them again
    void applyNotifications();

signals:
    void changed();
    // alcoholPromile or soberAt changed
    void alcoholChanged();
    // A session was closed (it is now the first one of the list of closed sessions); not emitted for a deleted
    // empty session
    void sessionClosed();

private:
    // New -> Active with the check type (and the beer of a beer check) and the location
    bool start(CheckType type, const std::optional<Item> &beer, qint64 locationId);
    // The number of entries of the current check (rows of a standard check, the sum of the counters of a beer check); -1 on failure
    int entryCount() const;
    // Reads the entries of the beer check again: the total and the standard entries of the alcohol estimate (3.15, 3.17)
    void updateEntries();
    // The entries of the check changed through the model (a standard entry was added, counted or removed)
    void entriesChanged();
    // The notifications switch of the settings (on without settings)
    bool notificationsOn() const;
    // The alcohol metering of the settings (continuous without settings)
    AlcoholCalculationService::AlcoholMetering metering() const;
    // The average beer consumption time of the guest of the current session with the current beer records
    double calculateAverage() const;
    // The guest of the current session, if it exists
    std::optional<Guest> currentGuest() const;
    // Reads the current session and its check from the repositories and gives the check to the model
    void load();
    // Reads the entries, the primary entry and its records of the beer check again after a change of the entries
    void reloadEntries();
    // The times of the records of the primary entry of the current check, oldest first
    QList<qint64> primaryTimes() const;
    // Writes the entry through the repository without the reaction of entriesChanged()
    bool writeEntry(const Entry &entry);

    CheckModel *m_checkModel;
    // True while this controller writes entries itself (entriesChanged() then has nothing to do)
    bool m_writing = false;
    AppSettings *m_settings = nullptr;
    std::optional<Session> m_session;
    std::optional<Check> m_check;
    // The primary entry of the beer check (its item and its counter); empty for any other check (read by updateEntries())
    std::optional<Entry> m_primary;
    BeerHistoryModel *m_beerHistory;
    StandardEntryModel *m_standardEntryModel;
    double m_averageBeerMinutes = Guest::defaultAvgBeerMinutes;
    double m_beerTotal = 0;
    QList<int> m_tallyMarks;
    // The entries of the beer check except the primary one, with their records (calculated by updateEntries())
    QList<Entry> m_standardEntries;
    double m_alcoholPromile = 0;
    qint64 m_soberAt = -1;
    QTimer *m_alcoholTimer;
};
