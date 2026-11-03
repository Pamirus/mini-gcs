#include "MissionPlanner.h"

#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>

namespace planner {

namespace {

geo::Coordinate centroid(const QList<geo::Coordinate> &polygon)
{
    geo::Coordinate c;
    for (const geo::Coordinate &p : polygon) {
        c.lat += p.lat;
        c.lon += p.lon;
    }
    c.lat /= polygon.size();
    c.lon /= polygon.size();
    return c;
}

QPointF rotate(QPointF p, double radians)
{
    const double c = std::cos(radians);
    const double s = std::sin(radians);
    return {p.x() * c - p.y() * s, p.x() * s + p.y() * c};
}

}

QList<geo::Coordinate> surveyPath(const QList<geo::Coordinate> &polygon, const SurveySettings &settings)
{
    if (polygon.size() < 3 || settings.spacing <= 0.0)
        return {};

    const geo::Coordinate origin = centroid(polygon);
    const double angle = qDegreesToRadians(settings.angle);

    QList<QPointF> local;
    local.reserve(polygon.size());
    double minY = std::numeric_limits<double>::max();
    double maxY = std::numeric_limits<double>::lowest();
    for (const geo::Coordinate &p : polygon) {
        const QPointF q = rotate(geo::toLocal(origin, p), -angle);
        local.append(q);
        minY = std::min(minY, q.y());
        maxY = std::max(maxY, q.y());
    }

    QList<geo::Coordinate> path;
    bool leftToRight = true;
    for (double y = minY + settings.spacing / 2.0; y < maxY; y += settings.spacing) {
        QList<double> crossings;
        for (qsizetype i = 0; i < local.size(); ++i) {
            const QPointF a = local.at(i);
            const QPointF b = local.at((i + 1) % local.size());
            if ((a.y() <= y && y < b.y()) || (b.y() <= y && y < a.y()))
                crossings.append(a.x() + (y - a.y()) * (b.x() - a.x()) / (b.y() - a.y()));
        }
        std::sort(crossings.begin(), crossings.end());
        if (!leftToRight)
            std::reverse(crossings.begin(), crossings.end());

        for (qsizetype i = 0; i + 1 < crossings.size(); i += 2) {
            for (const double x : {crossings.at(i), crossings.at(i + 1)})
                path.append(geo::fromLocal(origin, rotate({x, y}, angle)));
        }
        leftToRight = !leftToRight;
    }
    return path;
}

bool contains(const QList<geo::Coordinate> &polygon, geo::Coordinate point)
{
    if (polygon.size() < 3)
        return false;

    bool inside = false;
    const QPointF p = geo::toLocal(point, point);
    for (qsizetype i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const QPointF a = geo::toLocal(point, polygon.at(i));
        const QPointF b = geo::toLocal(point, polygon.at(j));
        if ((a.y() > p.y()) != (b.y() > p.y())
            && p.x() < (b.x() - a.x()) * (p.y() - a.y()) / (b.y() - a.y()) + a.x()) {
            inside = !inside;
        }
    }
    return inside;
}

double pathLength(const QList<geo::Coordinate> &path)
{
    double length = 0.0;
    for (qsizetype i = 1; i < path.size(); ++i)
        length += geo::distance(path.at(i - 1), path.at(i));
    return length;
}

}
