#include "MapProjection.h"

#include "geo/GeoUtils.h"

#include <QLineF>
#include <QPolygonF>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kTileSize = 256.0;
}

MapProjection::MapProjection(QObject *parent)
    : QObject(parent)
    , m_center(geo::toMercator({0.0, 0.0}))
{
}

double MapProjection::centerLatitude() const
{
    return geo::fromMercator(m_center).lat;
}

double MapProjection::centerLongitude() const
{
    return geo::fromMercator(m_center).lon;
}

double MapProjection::metersPerPixel() const
{
    return std::cos(qDegreesToRadians(centerLatitude())) * 2.0 * M_PI * geo::kEarthRadius / worldSize();
}

void MapProjection::setCenterLatitude(double latitude)
{
    setCenter({m_center.x(), geo::toMercator({latitude, 0.0}).y()});
}

void MapProjection::setCenterLongitude(double longitude)
{
    setCenter({geo::toMercator({0.0, longitude}).x(), m_center.y()});
}

void MapProjection::setZoomLevel(double zoom)
{
    zoom = std::clamp(zoom, kMinZoom, kMaxZoom);
    if (qFuzzyCompare(zoom, m_zoom))
        return;
    m_zoom = zoom;
    notify();
}

void MapProjection::setViewportWidth(double width)
{
    if (qFuzzyCompare(width, m_width))
        return;
    m_width = width;
    notify();
}

void MapProjection::setViewportHeight(double height)
{
    if (qFuzzyCompare(height, m_height))
        return;
    m_height = height;
    notify();
}

QPointF MapProjection::toScreen(double latitude, double longitude, int) const
{
    const QPointF offset = (geo::toMercator({latitude, longitude}) - m_center) * worldSize();
    return offset + QPointF(m_width / 2.0, m_height / 2.0);
}

GeoCoordinate MapProjection::toCoordinate(double x, double y) const
{
    const QPointF offset(x - m_width / 2.0, y - m_height / 2.0);
    const geo::Coordinate c = geo::fromMercator(m_center + offset / worldSize());
    return {c.lat, c.lon};
}

QVariantList MapProjection::projectPath(const QVariantList &lonLatPath) const
{
    QVariantList result;
    result.reserve(lonLatPath.size());
    for (const QVariant &v : lonLatPath) {
        const QPointF p = v.toPointF();
        result.append(toScreen(p.y(), p.x()));
    }
    return result;
}

LegPoint MapProjection::legAt(const QVariantList &lonLatPath, double x, double y, double tolerance, int) const
{
    const QPointF cursor(x, y);
    const QVariantList points = projectPath(lonLatPath);
    LegPoint closest;
    for (qsizetype i = 1; i < points.size(); ++i) {
        const QPointF start = points.at(i - 1).toPointF();
        const QPointF leg = points.at(i).toPointF() - start;
        const double length = QPointF::dotProduct(leg, leg);
        const double part = length > 0 ? QPointF::dotProduct(cursor - start, leg) / length : 0;
        const QPointF position = start + leg * std::clamp(part, 0.0, 1.0);
        const double distance = QLineF(cursor, position).length();
        if (distance <= tolerance) {
            tolerance = distance;
            closest = {int(i), position};
        }
    }
    return closest;
}

void MapProjection::panBy(double dx, double dy)
{
    setCenter(m_center - QPointF(dx, dy) / worldSize());
}

void MapProjection::zoomAround(double x, double y, double delta)
{
    const GeoCoordinate anchor = toCoordinate(x, y);
    const double zoom = std::clamp(m_zoom + delta, kMinZoom, kMaxZoom);
    if (qFuzzyCompare(zoom, m_zoom))
        return;
    m_zoom = zoom;
    const QPointF moved = toScreen(anchor.latitude, anchor.longitude);
    m_center += (moved - QPointF(x, y)) / worldSize();
    notify();
}

void MapProjection::centerOn(double latitude, double longitude)
{
    setCenter(geo::toMercator({latitude, longitude}));
}

void MapProjection::fitPath(const QVariantList &lonLatPath, double margin)
{
    QPolygonF points;
    for (const QVariant &v : lonLatPath) {
        const QPointF p = v.toPointF();
        points.append(geo::toMercator({p.y(), p.x()}));
    }
    if (points.isEmpty())
        return;

    // A single point has no size. The scale becomes infinite then, and the zoom limit takes over.
    const QRectF bounds = points.boundingRect();
    const double scale = std::min(std::max(1.0, m_width - 2 * margin) / bounds.width(),
                                  std::max(1.0, m_height - 2 * margin) / bounds.height());
    m_zoom = std::clamp(std::log2(scale / kTileSize), kMinZoom, kMaxFitZoom);
    m_center = bounds.center();
    notify();
}

double MapProjection::worldSize() const
{
    return kTileSize * std::pow(2.0, m_zoom);
}

void MapProjection::setCenter(QPointF mercator)
{
    mercator.setX(std::clamp(mercator.x(), 0.0, 1.0));
    mercator.setY(std::clamp(mercator.y(), 0.0, 1.0));
    if (mercator == m_center)
        return;
    m_center = mercator;
    notify();
}

void MapProjection::notify()
{
    ++m_revision;
    emit changed();
}
