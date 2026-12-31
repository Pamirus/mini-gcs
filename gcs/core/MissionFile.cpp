#include "MissionFile.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <cmath>

namespace {

constexpr QLatin1StringView kFormat("mini-gcs mission");
constexpr int kVersion = 1;
// No mission gets this big. Without a limit a video dropped by mistake would be read into memory.
constexpr qint64 kMaxFileSize = 16 * 1024 * 1024;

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

std::optional<geo::Coordinate> readPosition(const QJsonObject &point)
{
    const double latitude = point.value(QStringLiteral("latitude")).toDouble(qQNaN());
    const double longitude = point.value(QStringLiteral("longitude")).toDouble(qQNaN());
    // A missing number is NaN, and every comparison with NaN is false.
    if (std::abs(latitude) <= 90.0 && std::abs(longitude) <= 180.0)
        return geo::Coordinate{latitude, longitude};
    return std::nullopt;
}

// Stops at the first corner without a valid position.
bool readCorners(const QJsonArray &array, QList<geo::Coordinate> *corners)
{
    for (qsizetype i = 0; i < array.size(); ++i) {
        const std::optional<geo::Coordinate> position = readPosition(array.at(i).toObject());
        if (!position)
            return false;
        corners->append(*position);
    }
    return true;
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
    if (file.size() > kMaxFileSize)
        return fail(tr("too large for a mission file"));

    const QByteArray content = file.readAll();
    QJsonParseError parseError;
    const QJsonObject root = QJsonDocument::fromJson(content, &parseError).object();
    if (parseError.error != QJsonParseError::NoError) {
        const qsizetype line = content.left(parseError.offset).count('\n') + 1;
        return fail(tr("not a valid mission file, line %1: %2").arg(line).arg(parseError.errorString()));
    }
    if (root.value(QStringLiteral("format")).toString() != kFormat)
        return fail(tr("not a mini-gcs mission"));
    if (root.value(QStringLiteral("version")).toInt() > kVersion)
        return fail(tr("saved by a newer version of mini-gcs"));
    for (const QString &key : {QStringLiteral("waypoints"), QStringLiteral("surveyArea"), QStringLiteral("geofence")}) {
        if (!root.value(key).isArray())
            return fail(tr("the list \"%1\" is missing").arg(key));
    }

    MissionPlan plan;
    const QJsonArray waypoints = root.value(QStringLiteral("waypoints")).toArray();
    for (qsizetype i = 0; i < waypoints.size(); ++i) {
        const QJsonObject waypoint = waypoints.at(i).toObject();
        const std::optional<geo::Coordinate> position = readPosition(waypoint);
        if (!position)
            return fail(tr("waypoint %1 has no valid position").arg(i + 1));
        const double altitude = waypoint.value(QStringLiteral("altitude")).toDouble();
        if (altitude < MissionModel::kMinAltitude || altitude > MissionModel::kMaxAltitude) {
            return fail(tr("waypoint %1 needs an altitude from %2 to %3 m")
                            .arg(i + 1)
                            .arg(MissionModel::kMinAltitude)
                            .arg(MissionModel::kMaxAltitude));
        }
        plan.waypoints.append({position->lat, position->lon, altitude});
    }
    if (!readCorners(root.value(QStringLiteral("surveyArea")).toArray(), &plan.surveyArea))
        return fail(tr("survey corner %1 has no valid position").arg(plan.surveyArea.size() + 1));
    if (!readCorners(root.value(QStringLiteral("geofence")).toArray(), &plan.geofence))
        return fail(tr("fence corner %1 has no valid position").arg(plan.geofence.size() + 1));
    return plan;
}
