#ifndef SCORE_H
#define SCORE_H

#include "Artist.h"
#include "Metrics.h"

// Responsibility: turns artist metrics into numbers (growth rate, momentum score)

class Score {
public:
    Score(const Artist* artist, double spotifyWeight, double instagramWeight, Metric metric);

    double growthRate(Metric m, int windowDays) const;

    double result() const;

private:
    const Artist* artist;
    double spotifyWeight;
    double instagramWeight;
    Metric metric;
    double score;
    int minBaseValue;


    int findBaselineIndex(int windowDays) const;
};

#endif