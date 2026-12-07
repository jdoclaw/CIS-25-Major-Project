#include "Score.h"

Score::Score(const Artist* artist, double spotifyWeight, double instagramWeight, Metric metric)
    : artist(artist),
      spotifyWeight(spotifyWeight),
      instagramWeight(instagramWeight),
      metric(metric),
      score(0.0),
      minBaseValue(0) {
    // TODO: calculate score here once growthRate implemented
}

double Score::result() const {
    return score;
}