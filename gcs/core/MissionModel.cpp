#include "MissionModel.h"

#include "MissionPlanner.h"

#include <QPointF>

#include <cmath>

MissionModel::MissionModel(EditHistory *history, QObject *parent)
    : QAbstractListModel(parent)
    , m_history(history)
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
    case CurrentRole: return index == m_current;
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

void MissionModel::replace(const QList<Waypoint> &waypoints, const QString &editText)
{
    if (waypoints == m_waypoints)
        return;
    m_history->apply(editText,
                     [this, waypoints] { assign(waypoints); },
                     [this, previous = m_waypoints] { assign(previous); });
}

void MissionModel::setCurrentIndex(int index)
{
    if (index == currentIndex())
        return;
    const QModelIndex previous = m_current;
    const QModelIndex current = this->index(index);
    m_current = current;
    for (const QModelIndex &row : {previous, current}) {
        if (row.isValid())
            emit dataChanged(row, row, {CurrentRole});
    }
    emit currentIndexChanged();
}

void MissionModel::setOnVehicle(const QList<Waypoint> &waypoints)
{
    m_onVehicle = waypoints;
    updateSynced();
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
    insert(count(), latitude, longitude);
}

void MissionModel::insert(int index, double latitude, double longitude)
{
    if (index < 0 || index > count())
        return;
    const Waypoint waypoint{latitude, longitude, altitudeFor(index, {latitude, longitude})};
    m_history->apply(tr("add waypoint %1").arg(index + 1),
                     [this, index, waypoint] { insertAt(index, waypoint); },
                     [this, index] { removeAt(index); });
}

void MissionModel::setPosition(int index, double latitude, double longitude)
{
    setPosition(index, {latitude, longitude}, EditHistory::Merge::WithinGesture);
}

void MissionModel::nudge(int index, double latitude, double longitude)
{
    setPosition(index, {latitude, longitude}, EditHistory::Merge::WithPrevious);
}

void MissionModel::setAltitude(int index, double altitude)
{
    if (index < 0 || index >= count())
        return;
    Waypoint waypoint = m_waypoints.at(index);
    waypoint.altitude = altitude;
    change(index, waypoint, tr("change altitude of waypoint %1").arg(index + 1), EditHistory::Merge::WithinGesture);
}

void MissionModel::remove(int index)
{
    if (index < 0 || index >= count())
        return;
    m_history->apply(tr("delete waypoint %1").arg(index + 1),
                     [this, index] { removeAt(index); },
                     [this, index, waypoint = m_waypoints.at(index)] { insertAt(index, waypoint); });
}

void MissionModel::move(int from, int to)
{
    if (from < 0 || from >= count() || to < 0 || to >= count() || from == to)
        return;
    m_history->apply(tr("reorder waypoint %1").arg(from + 1),
                     [this, from, to] { moveTo(from, to); },
                     [this, from, to] { moveTo(to, from); });
}

void MissionModel::clear()
{
    replace({}, tr("clear mission"));
}

double MissionModel::altitudeFor(int index, geo::Coordinate position) const
{
    if (index == 0 || index == count())
        return m_defaultAltitude;
    const Waypoint &before = m_waypoints.at(index - 1);
    const Waypoint &after = m_waypoints.at(index);
    const double done = geo::distance({before.latitude, before.longitude}, position);
    const double left = geo::distance(position, {after.latitude, after.longitude});
    const double part = done + left > 0 ? done / (done + left) : 0;
    return std::round(std::lerp(before.altitude, after.altitude, part));
}

void MissionModel::setPosition(int row, geo::Coordinate position, EditHistory::Merge merge)
{
    if (row < 0 || row >= count())
        return;
    Waypoint waypoint = m_waypoints.at(row);
    waypoint.latitude = position.lat;
    waypoint.longitude = position.lon;
    change(row, waypoint, tr("move waypoint %1").arg(row + 1), merge);
}

void MissionModel::change(int row, const Waypoint &waypoint, const QString &editText, EditHistory::Merge merge)
{
    const Waypoint previous = m_waypoints.at(row);
    if (waypoint == previous)
        return;
    m_history->apply(editText,
                     [this, row, waypoint] { assignAt(row, waypoint); },
                     [this, row, previous] { assignAt(row, previous); }, merge);
}

void MissionModel::insertAt(int row, const Waypoint &waypoint)
{
    beginInsertRows({}, row, row);
    m_waypoints.insert(row, waypoint);
    endInsertRows();
    emit countChanged();
    emit currentIndexChanged();
    modified();
}

void MissionModel::removeAt(int row)
{
    beginRemoveRows({}, row, row);
    m_waypoints.removeAt(row);
    endRemoveRows();
    emit countChanged();
    emit currentIndexChanged();
    modified();
}

void MissionModel::moveTo(int from, int to)
{
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    m_waypoints.move(from, to);
    endMoveRows();
    emit currentIndexChanged();
    modified();
}

void MissionModel::assignAt(int row, const Waypoint &waypoint)
{
    m_waypoints[row] = waypoint;
    emit dataChanged(index(row), index(row), {LatitudeRole, LongitudeRole, AltitudeRole});
    modified();
}

void MissionModel::assign(const QList<Waypoint> &waypoints)
{
    beginResetModel();
    m_waypoints = waypoints;
    endResetModel();
    emit countChanged();
    emit currentIndexChanged();
    modified();
}

void MissionModel::modified()
{
    updateSynced();
    emit pathChanged();
}

void MissionModel::updateSynced()
{
    const bool synced = m_onVehicle == m_waypoints;
    if (synced == m_synced)
        return;
    m_synced = synced;
    emit syncedChanged();
}
