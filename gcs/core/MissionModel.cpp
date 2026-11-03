#include "MissionModel.h"

#include "MissionPlanner.h"

#include <QPointF>

MissionModel::MissionModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MissionModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_waypoints.size());
}

QVariant MissionModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const Waypoint &wp = m_waypoints.at(index.row());
    switch (role) {
    case LatitudeRole: return wp.latitude;
    case LongitudeRole: return wp.longitude;
    case AltitudeRole: return wp.altitude;
    case CurrentRole: return index.row() == m_currentIndex;
    default: return {};
    }
}

bool MissionModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)
        || role != AltitudeRole) {
        return false;
    }
    setAltitude(index.row(), value.toDouble());
    return true;
}

Qt::ItemFlags MissionModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return QAbstractListModel::flags(index);
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

QHash<int, QByteArray> MissionModel::roleNames() const
{
    return {
        {LatitudeRole, "latitude"},
        {LongitudeRole, "longitude"},
        {AltitudeRole, "altitude"},
        {CurrentRole, "current"},
    };
}

double MissionModel::totalDistance() const
{
    QList<geo::Coordinate> path;
    path.reserve(m_waypoints.size());
    for (const Waypoint &wp : m_waypoints)
        path.append({wp.latitude, wp.longitude});
    return planner::pathLength(path);
}

QVariantList MissionModel::path() const
{
    QVariantList result;
    result.reserve(m_waypoints.size());
    for (const Waypoint &wp : m_waypoints)
        result.append(QPointF(wp.longitude, wp.latitude));
    return result;
}

void MissionModel::setWaypoints(const QList<Waypoint> &waypoints)
{
    beginResetModel();
    m_waypoints = waypoints;
    m_currentIndex = -1;
    endResetModel();
    emit countChanged();
    emit currentIndexChanged();
    modified();
}

void MissionModel::setCurrentIndex(int index)
{
    if (index == m_currentIndex)
        return;
    const int previous = m_currentIndex;
    m_currentIndex = index;
    for (const int row : {previous, index}) {
        if (row >= 0 && row < m_waypoints.size())
            emit dataChanged(this->index(row), this->index(row), {CurrentRole});
    }
    emit currentIndexChanged();
}

void MissionModel::setSynced(bool synced)
{
    if (synced == m_synced)
        return;
    m_synced = synced;
    emit syncedChanged();
}

void MissionModel::setDefaultAltitude(double altitude)
{
    if (qFuzzyCompare(altitude, m_defaultAltitude))
        return;
    m_defaultAltitude = altitude;
    emit defaultAltitudeChanged();
}

void MissionModel::append(double latitude, double longitude)
{
    beginInsertRows({}, count(), count());
    m_waypoints.append({latitude, longitude, m_defaultAltitude});
    endInsertRows();
    emit countChanged();
    modified();
}

void MissionModel::setPosition(int index, double latitude, double longitude)
{
    if (index < 0 || index >= count())
        return;
    m_waypoints[index].latitude = latitude;
    m_waypoints[index].longitude = longitude;
    emit dataChanged(this->index(index), this->index(index), {LatitudeRole, LongitudeRole});
    modified();
}

void MissionModel::setAltitude(int index, double altitude)
{
    if (index < 0 || index >= count() || qFuzzyCompare(m_waypoints.at(index).altitude, altitude))
        return;
    m_waypoints[index].altitude = altitude;
    emit dataChanged(this->index(index), this->index(index), {AltitudeRole});
    modified();
}

void MissionModel::remove(int index)
{
    if (index < 0 || index >= count())
        return;
    beginRemoveRows({}, index, index);
    m_waypoints.removeAt(index);
    endRemoveRows();
    emit countChanged();
    modified();
}

void MissionModel::move(int from, int to)
{
    if (from < 0 || from >= count() || to < 0 || to >= count() || from == to)
        return;
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    m_waypoints.move(from, to);
    endMoveRows();
    modified();
}

void MissionModel::clear()
{
    if (m_waypoints.isEmpty())
        return;
    beginResetModel();
    m_waypoints.clear();
    m_currentIndex = -1;
    endResetModel();
    emit countChanged();
    emit currentIndexChanged();
    modified();
}

void MissionModel::modified()
{
    setSynced(false);
    emit pathChanged();
}
