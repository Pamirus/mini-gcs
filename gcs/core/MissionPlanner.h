#pragma once

#include "geo/GeoUtils.h"

#include <QList>

namespace planner {

struct SurveySettings
{
    double spacing = 40.0;
    double angle = 0.0;
};

QList<geo::Coordinate> surveyPath(const QList<geo::Coordinate> &polygon, const SurveySettings &settings);

bool contains(const QList<geo::Coordinate> &polygon, geo::Coordinate point);

double pathLength(const QList<geo::Coordinate> &path);

}
