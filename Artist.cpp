#include "Artist.h"

Artist::Artist(const std::string& name, const std::string& region, const std::string& mainGenre)
    : name(name), region(region), mainGenre(mainGenre) {}

const std::string& Artist::getName() const {
    return name;
}

const std::string& Artist::getRegion() const {
    return region;
}

const std::string& Artist::getMainGenre() const {
    return mainGenre;
}

void Artist::addMetrics(const Metrics& m) {
    // keep metricsHistory sorted oldest to newest
    std::size_t i = 0;
    while (i < metricsHistory.size() && metricsHistory[i].getDay() <= m.getDay()) {
        i++;
    }
    metricsHistory.insert(metricsHistory.begin() + i, m);
}

void Artist::addRelease(const Release& r) {
    releases.push_back(r);
}

const std::vector<Metrics>& Artist::getMetricsHistory() const {
    return metricsHistory;
}

const std::vector<Release>& Artist::getReleases() const {
    return releases;
}