#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

struct GeoCoordinate
{
    Q_GADGET
    QML_VALUE_TYPE(geoCoordinate)
    Q_PROPERTY(double latitude MEMBER latitude)
    Q_PROPERTY(double longitude MEMBER longitude)

public:
    double latitude = 0.0;
    double longitude = 0.0;
};
