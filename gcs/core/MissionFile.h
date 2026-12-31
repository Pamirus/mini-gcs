#pragma once

#include "MissionModel.h"
#include "geo/GeoUtils.h"

#include <QList>
#include <QString>

// Everything that can be drawn on the map.
struct MissionPlan
{
    QList<MissionModel::Waypoint> waypoints;
    QList<geo::Coordinate> surveyArea;
    QList<geo::Coordinate> geofence;
};

// Mission files are JSON, so they can also be read and changed in a text editor.
class MissionFile
{
public:
    static bool save(const QString &path, const MissionPlan &plan, QString *error = nullptr);
};
