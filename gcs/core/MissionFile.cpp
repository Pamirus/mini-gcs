#include "MissionFile.h"

#include <QFile>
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

geo::Coordinate readPosition(const QJsonObject &point)
{
    return {point.value(QStringLiteral("latitude")).toDouble(), point.value(QStringLiteral("longitude")).toDouble()};
}

QList<geo::Coordinate> readCorners(const QJsonArray &array)
{
    QList<geo::Coordinate> corners;
    for (qsizetype i = 0; i < array.size(); ++i)
        corners.append(readPosition(array.at(i).toObject()));
    return corners;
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

std::optional<MissionPlan> MissionFile::load(const QString &path, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return std::nullopt;
    };

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(file.errorString());

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    if (root.value(QStringLiteral("format")).toString() != kFormat)
        return fail(tr("not a mini-gcs mission"));

    MissionPlan plan;
    const QJsonArray waypoints = root.value(QStringLiteral("waypoints")).toArray();
    for (qsizetype i = 0; i < waypoints.size(); ++i) {
        const QJsonObject waypoint = waypoints.at(i).toObject();
        const geo::Coordinate position = readPosition(waypoint);
        plan.waypoints.append({position.lat, position.lon, waypoint.value(QStringLiteral("altitude")).toDouble()});
    }
    plan.surveyArea = readCorners(root.value(QStringLiteral("surveyArea")).toArray());
    plan.geofence = readCorners(root.value(QStringLiteral("geofence")).toArray());
    return plan;
}
