#pragma once

#include <QPointF>

namespace geo {

inline constexpr double kEarthRadius = 6371008.8;

struct Coordinate
{
    double lat = 0.0;
    double lon = 0.0;

    bool operator==(const Coordinate &) const = default;
};

double distance(Coordinate a, Coordinate b);

double bearing(Coordinate from, Coordinate to);

Coordinate destination(Coordinate from, double bearingDeg, double distanceM);

QPointF toLocal(Coordinate origin, Coordinate point);
Coordinate fromLocal(Coordinate origin, QPointF local);

QPointF toMercator(Coordinate c);
Coordinate fromMercator(QPointF m);

double normalizeHeading(double degrees);

double headingDifference(double from, double to);

}
