#pragma once

#include "EditHistory.h"
#include "geo/GeoUtils.h"

#include <QAbstractListModel>
#include <QPersistentModelIndex>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <optional>

class MissionModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(double totalDistance READ totalDistance NOTIFY pathChanged)
    Q_PROPERTY(double estimatedDuration READ estimatedDuration NOTIFY pathChanged)
    Q_PROPERTY(QVariantList path READ path NOTIFY pathChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(bool synced READ isSynced NOTIFY syncedChanged)
    Q_PROPERTY(double defaultAltitude READ defaultAltitude WRITE setDefaultAltitude NOTIFY defaultAltitudeChanged)
    Q_PROPERTY(double minAltitude READ minAltitude CONSTANT)
    Q_PROPERTY(double maxAltitude READ maxAltitude CONSTANT)

public:
    enum Roles { LatitudeRole = Qt::UserRole + 1, LongitudeRole, AltitudeRole, CurrentRole };

    struct Waypoint
    {
        double latitude = 0;
        double longitude = 0;
        double altitude = 0;

        bool operator==(const Waypoint &) const = default;
    };

    static constexpr double kCruiseSpeed = 15.0;
    static constexpr double kMinAltitude = 5.0;
    static constexpr double kMaxAltitude = 300.0;

    explicit MissionModel(EditHistory *history, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_waypoints.size()); }
    double totalDistance() const;
    double estimatedDuration() const { return totalDistance() / kCruiseSpeed; }
    QVariantList path() const;
    int currentIndex() const { return m_current.row(); }
    bool isSynced() const { return m_synced; }
    double defaultAltitude() const { return m_defaultAltitude; }
    double minAltitude() const { return kMinAltitude; }
    double maxAltitude() const { return kMaxAltitude; }

    QList<Waypoint> waypoints() const { return m_waypoints; }
    void replace(const QList<Waypoint> &waypoints, const QString &editText);
    void setCurrentIndex(int index);
    void setOnVehicle(const QList<Waypoint> &waypoints);
    void setDefaultAltitude(double altitude);

    Q_INVOKABLE void append(double latitude, double longitude);
    // Between two waypoints the new one gets an altitude between theirs, elsewhere the default altitude.
    Q_INVOKABLE void insert(int index, double latitude, double longitude);
    Q_INVOKABLE void setPosition(int index, double latitude, double longitude);
    // Like setPosition, but nudges that follow each other are one step to undo.
    Q_INVOKABLE void nudge(int index, double latitude, double longitude);
    Q_INVOKABLE void setAltitude(int index, double altitude);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE void clear();

signals:
    void countChanged();
    void pathChanged();
    void currentIndexChanged();
    void syncedChanged();
    void defaultAltitudeChanged();

private:
    double altitudeFor(int index, geo::Coordinate position) const;
    void setPosition(int row, geo::Coordinate position, EditHistory::Merge merge);
    void change(int row, const Waypoint &waypoint, const QString &editText, EditHistory::Merge merge);

    void insertAt(int row, const Waypoint &waypoint);
    void removeAt(int row);
    void moveTo(int from, int to);
    void assignAt(int row, const Waypoint &waypoint);
    void assign(const QList<Waypoint> &waypoints);
    void modified();
    void updateSynced();

    EditHistory *m_history;
    QList<Waypoint> m_waypoints;
    std::optional<QList<Waypoint>> m_onVehicle;
    QPersistentModelIndex m_current;
    bool m_synced = false;
    double m_defaultAltitude = 50.0;
};
