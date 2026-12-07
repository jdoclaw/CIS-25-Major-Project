#include "Metrics.h"

Metrics::Metrics(int daysSinceJanFirst, int monthlySpotifyStreams, int instagramFollowers)
    : daysSinceJanFirst(daysSinceJanFirst),
      monthlySpotifyStreams(monthlySpotifyStreams),
      instagramFollowers(instagramFollowers) {}

int Metrics::getDay() const {
    return daysSinceJanFirst;
}

int Metrics::getMonthlySpotifyStreams() const {
    return monthlySpotifyStreams;
}

int Metrics::getInstagramFollowers() const {
    return instagramFollowers;
}

int Metrics::getValue(Metric m) const {
    switch (m) {
        case Metric::SpotifyStreams:
            return monthlySpotifyStreams;
        case Metric::InstagramFollowers:
            return instagramFollowers;
    }
    return 0;
}