#include "PolygonModel.h"

#include "MissionPlanner.h"

#include <QPointF>

PolygonModel::PolygonModel(QObject *parent)
    : QAbstractListModel(parent)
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

void PolygonModel::append(double latitude, double longitude)
{
    beginInsertRows({}, int(m_points.size()), int(m_points.size()));
    m_points.append({latitude, longitude});
    endInsertRows();
    emit changed();
}

void PolygonModel::setPosition(int index, double latitude, double longitude)
{
    if (index < 0 || index >= m_points.size())
        return;
    m_points[index] = {latitude, longitude};
    const QModelIndex modelIndex = this->index(index);
    emit dataChanged(modelIndex, modelIndex, {LatitudeRole, LongitudeRole});
    emit changed();
}

void PolygonModel::remove(int index)
{
    if (index < 0 || index >= m_points.size())
        return;
    beginRemoveRows({}, index, index);
    m_points.removeAt(index);
    endRemoveRows();
    emit changed();
}

void PolygonModel::clear()
{
    if (m_points.isEmpty())
        return;
    beginResetModel();
    m_points.clear();
    endResetModel();
    emit changed();
}

bool PolygonModel::contains(double latitude, double longitude) const
{
    return planner::contains(m_points, {latitude, longitude});
}
