#include "MissionFile.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {

constexpr QLatin1StringView kFormat("mini-gcs mission");
constexpr int kVersion = 1;

QJsonObject toJson(const geo::Coordinate &corner)
{
    return {
        {QStringLiteral("latitude"), corner.lat},
        {QStringLiteral("longitude"), corner.lon},
    };
}

QJsonObject toJson(const MissionModel::Waypoint &waypoint)
{
    return {
        {QStringLiteral("latitude"), waypoint.latitude},
        {QStringLiteral("longitude"), waypoint.longitude},
        {QStringLiteral("altitude"), waypoint.altitude},
    };
}

template<typename Point>
QJsonArray toJson(const QList<Point> &points)
{
    QJsonArray array;
    for (const Point &point : points)
        array.append(toJson(point));
    return array;
}

}

bool MissionFile::save(const QString &path, const MissionPlan &plan, QString *error)
{
    const QJsonObject root{
        {QStringLiteral("format"), kFormat},
        {QStringLiteral("version"), kVersion},
        {QStringLiteral("waypoints"), toJson(plan.waypoints)},
        {QStringLiteral("surveyArea"), toJson(plan.surveyArea)},
        {QStringLiteral("geofence"), toJson(plan.geofence)},
    };

    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
        if (file.commit())
            return true;
    }
    if (error)
        *error = file.errorString();
    return false;
}
