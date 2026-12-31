#pragma once

#include "geo/GeoUtils.h"

#include <QAbstractListModel>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class EditHistory;

class PolygonModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(bool valid READ isValid NOTIFY changed)
    Q_PROPERTY(QVariantList path READ path NOTIFY changed)

public:
    enum Roles { LatitudeRole = Qt::UserRole + 1, LongitudeRole };
    enum class Kind { SurveyArea, Geofence };

    PolygonModel(Kind kind, EditHistory *history, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_points.size()); }
    bool isValid() const { return m_points.size() >= 3; }
    QVariantList path() const;
    QList<geo::Coordinate> coordinates() const { return m_points; }
    void replace(const QList<geo::Coordinate> &points, const QString &editText);

    Q_INVOKABLE void append(double latitude, double longitude);
    Q_INVOKABLE void setPosition(int index, double latitude, double longitude);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void clear();
    Q_INVOKABLE bool contains(double latitude, double longitude) const;

signals:
    void changed();

private:
    void insertAt(int row, geo::Coordinate point);
    void removeAt(int row);
    void assignAt(int row, geo::Coordinate point);
    void assign(const QList<geo::Coordinate> &points);

    Kind m_kind;
    EditHistory *m_history;
    QList<geo::Coordinate> m_points;
};
