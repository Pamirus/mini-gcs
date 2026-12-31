#include "PolygonModel.h"

#include "EditHistory.h"
#include "MissionPlanner.h"

#include <QPointF>

PolygonModel::PolygonModel(Kind kind, EditHistory *history, QObject *parent)
    : QAbstractListModel(parent)
    , m_kind(kind)
    , m_history(history)
{
}

int PolygonModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_points.size());
}

QVariant PolygonModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const geo::Coordinate &p = m_points.at(index.row());
    switch (role) {
    case LatitudeRole: return p.lat;
    case LongitudeRole: return p.lon;
    default: return {};
    }
}

QHash<int, QByteArray> PolygonModel::roleNames() const
{
    return {{LatitudeRole, "latitude"}, {LongitudeRole, "longitude"}};
}

QVariantList PolygonModel::path() const
{
    QVariantList result;
    result.reserve(m_points.size());
    for (const geo::Coordinate &p : m_points)
        result.append(QPointF(p.lon, p.lat));
    return result;
}

void PolygonModel::replace(const QList<geo::Coordinate> &points, const QString &editText)
{
    if (points == m_points)
        return;
    m_history->apply(editText,
                     [this, points] { assign(points); },
                     [this, previous = m_points] { assign(previous); });
}

void PolygonModel::append(double latitude, double longitude)
{
    const int row = count();
    const QString text = m_kind == Kind::Geofence ? tr("add fence corner %1") : tr("add survey corner %1");
    m_history->apply(text.arg(row + 1),
                     [this, row, latitude, longitude] { insertAt(row, {latitude, longitude}); },
                     [this, row] { removeAt(row); });
}

void PolygonModel::setPosition(int index, double latitude, double longitude)
{
    if (index < 0 || index >= count())
        return;
    const QString text = m_kind == Kind::Geofence ? tr("move fence corner %1") : tr("move survey corner %1");
    m_history->apply(text.arg(index + 1),
                     [this, index, latitude, longitude] { assignAt(index, {latitude, longitude}); },
                     [this, index, previous = m_points.at(index)] { assignAt(index, previous); },
                     EditHistory::Merge::WithinGesture);
}

void PolygonModel::remove(int index)
{
    if (index < 0 || index >= count())
        return;
    const QString text = m_kind == Kind::Geofence ? tr("delete fence corner %1") : tr("delete survey corner %1");
    m_history->apply(text.arg(index + 1),
                     [this, index] { removeAt(index); },
                     [this, index, point = m_points.at(index)] { insertAt(index, point); });
}

void PolygonModel::clear()
{
    replace({}, m_kind == Kind::Geofence ? tr("clear geofence") : tr("clear survey area"));
}

bool PolygonModel::contains(double latitude, double longitude) const
{
    return planner::contains(m_points, {latitude, longitude});
}

void PolygonModel::insertAt(int row, geo::Coordinate point)
{
    beginInsertRows({}, row, row);
    m_points.insert(row, point);
    endInsertRows();
    emit changed();
}

void PolygonModel::removeAt(int row)
{
    beginRemoveRows({}, row, row);
    m_points.removeAt(row);
    endRemoveRows();
    emit changed();
}

void PolygonModel::assignAt(int row, geo::Coordinate point)
{
    m_points[row] = point;
    emit dataChanged(index(row), index(row), {LatitudeRole, LongitudeRole});
    emit changed();
}

void PolygonModel::assign(const QList<geo::Coordinate> &points)
{
    beginResetModel();
    m_points = points;
    endResetModel();
    emit changed();
}
