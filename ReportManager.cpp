#include "ReportManager.h"
#include <iostream>

ReportManager::ReportManager(const Artist* artist, const Score* score)
    : artist(artist),
      score(score),
      metrics(&artist->getMetricsHistory()),
      releases(&artist->getReleases()) {}

void ReportManager::printReleases() const {
    if (releases->empty()) {
        std::cout << artist->getName() << " has no releases yet.\n";
        return;
    }

    std::cout << "Releases for " << artist->getName() << ":\n";
    for (std::size_t i = 0; i < releases->size(); i++) {
        const Release& r = (*releases)[i];
        std::cout << "  - " << r.getTitle() << " (day " << r.getDay() << ")\n";
    }
}