#pragma once

#include "MissionModel.h"
#include "geo/GeoUtils.h"

#include <QCoreApplication>
#include <QList>
#include <QString>

#include <optional>

// Everything that can be drawn on the map.
struct MissionPlan
{
    QList<MissionModel::Waypoint> waypoints;
    QList<geo::Coordinate> surveyArea;
    QList<geo::Coordinate> geofence;

    bool operator==(const MissionPlan &) const = default;
};

// Mission files are JSON, so they can also be read and changed in a text editor.
class MissionFile
{
    Q_DECLARE_TR_FUNCTIONS(MissionFile)

public:
    static bool save(const QString &path, const MissionPlan &plan, QString *error = nullptr);
    static std::optional<MissionPlan> load(const QString &path, QString *error = nullptr);
};
