#ifndef REPORTMANAGER_H
#define REPORTMANAGER_H

#include <vector>
#include "Artist.h"
#include "Metrics.h"
#include "Release.h"
#include "Score.h"

// Responsibility: formatting results for terminal

class ReportManager {
public:
    ReportManager(const Artist* artist, const Score* score);

    void printArtist() const;           
    void printMetricsHistory() const;   
    void printReleases() const;
    void printScore() const;

private:
    const Artist* artist;
    const Score* score;
    const std::vector<Metrics>* metrics;
    const std::vector<Release>* releases;
};

#endif