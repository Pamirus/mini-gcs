#include "GeoUtils.h"

#include <QtMath>

#include <algorithm>
#include <cmath>

namespace geo {

namespace {
constexpr double kMaxMercatorLat = 85.05112878;
}

double distance(Coordinate a, Coordinate b)
{
    const double lat1 = qDegreesToRadians(a.lat);
    const double lat2 = qDegreesToRadians(b.lat);
    const double dLat = lat2 - lat1;
    const double dLon = qDegreesToRadians(b.lon - a.lon);

    const double h = std::sin(dLat / 2) * std::sin(dLat / 2)
                     + std::cos(lat1) * std::cos(lat2) * std::sin(dLon / 2) * std::sin(dLon / 2);
    return 2 * kEarthRadius * std::asin(std::sqrt(std::min(1.0, h)));
}

double bearing(Coordinate from, Coordinate to)
{
    const double lat1 = qDegreesToRadians(from.lat);
    const double lat2 = qDegreesToRadians(to.lat);
    const double dLon = qDegreesToRadians(to.lon - from.lon);

    const double y = std::sin(dLon) * std::cos(lat2);
    const double x = std::cos(lat1) * std::sin(lat2) - std::sin(lat1) * std::cos(lat2) * std::cos(dLon);
    return normalizeHeading(qRadiansToDegrees(std::atan2(y, x)));
}

Coordinate destination(Coordinate from, double bearingDeg, double distanceM)
{
    const double delta = distanceM / kEarthRadius;
    const double theta = qDegreesToRadians(bearingDeg);
    const double lat1 = qDegreesToRadians(from.lat);
    const double lon1 = qDegreesToRadians(from.lon);

    const double lat2 = std::asin(std::sin(lat1) * std::cos(delta)
                                  + std::cos(lat1) * std::sin(delta) * std::cos(theta));
    const double lon2 = lon1 + std::atan2(std::sin(theta) * std::sin(delta) * std::cos(lat1),
                                          std::cos(delta) - std::sin(lat1) * std::sin(lat2));

    double lon = qRadiansToDegrees(lon2);
    lon = std::fmod(lon + 540.0, 360.0) - 180.0;
    return {qRadiansToDegrees(lat2), lon};
}

QPointF toLocal(Coordinate origin, Coordinate point)
{
    const double metresPerRadian = kEarthRadius;
    const double x = qDegreesToRadians(point.lon - origin.lon) * metresPerRadian
                     * std::cos(qDegreesToRadians(origin.lat));
    const double y = qDegreesToRadians(point.lat - origin.lat) * metresPerRadian;
    return {x, y};
}

Coordinate fromLocal(Coordinate origin, QPointF local)
{
    const double lat = origin.lat + qRadiansToDegrees(local.y() / kEarthRadius);
    const double lon = origin.lon
                       + qRadiansToDegrees(local.x() / (kEarthRadius * std::cos(qDegreesToRadians(origin.lat))));
    return {lat, lon};
}

QPointF toMercator(Coordinate c)
{
    const double lat = qDegreesToRadians(std::clamp(c.lat, -kMaxMercatorLat, kMaxMercatorLat));
    const double x = (c.lon + 180.0) / 360.0;
    const double y = (1.0 - std::log(std::tan(lat) + 1.0 / std::cos(lat)) / M_PI) / 2.0;
    return {x, y};
}

Coordinate fromMercator(QPointF m)
{
    const double lon = m.x() * 360.0 - 180.0;
    const double lat = qRadiansToDegrees(std::atan(std::sinh(M_PI * (1.0 - 2.0 * m.y()))));
    return {lat, lon};
}

double normalizeHeading(double degrees)
{
    double h = std::fmod(degrees, 360.0);
    if (h < 0)
        h += 360.0;
    return h;
}

double headingDifference(double from, double to)
{
    double d = std::fmod(to - from, 360.0);
    if (d > 180.0)
        d -= 360.0;
    else if (d <= -180.0)
        d += 360.0;
    return d;
}

}
