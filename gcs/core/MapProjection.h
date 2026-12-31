#pragma once

#include "GeoCoordinate.h"

#include <QObject>
#include <QPointF>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// A point on a leg of a path. The index is that of the leg's end, or -1 if there is no leg.
struct LegPoint
{
    Q_GADGET
    QML_VALUE_TYPE(legPoint)
    Q_PROPERTY(int index MEMBER index)
    Q_PROPERTY(QPointF position MEMBER position)

public:
    int index = -1;
    QPointF position;
};

class MapProjection : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double centerLatitude READ centerLatitude WRITE setCenterLatitude NOTIFY changed)
    Q_PROPERTY(double centerLongitude READ centerLongitude WRITE setCenterLongitude NOTIFY changed)
    Q_PROPERTY(double zoomLevel READ zoomLevel WRITE setZoomLevel NOTIFY changed)
    Q_PROPERTY(double viewportWidth READ viewportWidth WRITE setViewportWidth NOTIFY changed)
    Q_PROPERTY(double viewportHeight READ viewportHeight WRITE setViewportHeight NOTIFY changed)
    Q_PROPERTY(double metersPerPixel READ metersPerPixel NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit MapProjection(QObject *parent = nullptr);

    double centerLatitude() const;
    double centerLongitude() const;
    double zoomLevel() const { return m_zoom; }
    double viewportWidth() const { return m_width; }
    double viewportHeight() const { return m_height; }
    double metersPerPixel() const;
    int revision() const { return m_revision; }

    void setCenterLatitude(double latitude);
    void setCenterLongitude(double longitude);
    void setZoomLevel(double zoom);
    void setViewportWidth(double width);
    void setViewportHeight(double height);

    // Bindings pass the revision to be evaluated again when the view changes. A plain read of it in the
    // binding is not enough: the value is unused, so the QML compiler removes the read.
    Q_INVOKABLE QPointF toScreen(double latitude, double longitude, int revision = 0) const;
    Q_INVOKABLE GeoCoordinate toCoordinate(double x, double y) const;
    Q_INVOKABLE QVariantList projectPath(const QVariantList &lonLatPath) const;
    // The closest point of the path, if it is not farther away than the tolerance in pixels.
    Q_INVOKABLE LegPoint legAt(const QVariantList &lonLatPath, double x, double y, double tolerance,
                               int revision = 0) const;

    Q_INVOKABLE void panBy(double dx, double dy);
    Q_INVOKABLE void zoomAround(double x, double y, double delta);
    Q_INVOKABLE void centerOn(double latitude, double longitude);
    // Shows all the points, with a margin in pixels around them.
    Q_INVOKABLE void fitPath(const QVariantList &lonLatPath, double margin);

    static constexpr double kMinZoom = 12.0;
    static constexpr double kMaxZoom = 20.0;
    static constexpr double kMaxFitZoom = 17.0;

signals:
    void changed();

private:
    double worldSize() const;
    void setCenter(QPointF mercator);
    void notify();

    QPointF m_center;
    double m_zoom = 16.0;
    double m_width = 0.0;
    double m_height = 0.0;
    int m_revision = 0;
};
