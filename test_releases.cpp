// Tests for feature 1: add a release to an artist and list their releases.
// Plain asserts for now; run with `make test`.

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include "Artist.h"
#include "Metric.h"
#include "Release.h"
#include "ReportManager.h"
#include "Roster.h"
#include "Score.h"

// Runs printReleases and returns what it printed.
std::string capturePrintReleases(const ReportManager& report) {
    std::ostringstream out;
    std::streambuf* old = std::cout.rdbuf(out.rdbuf());
    report.printReleases();
    std::cout.rdbuf(old);
    return out.str();
}

void testReleaseStoresValues() {
    Release r("Blue Room", 120);
    assert(r.getTitle() == "Blue Room");
    assert(r.getDay() == 120);
}

void testNewArtistHasNoReleases() {
    Artist a("Test Artist", "Bay Area", "rap");
    assert(a.getReleases().empty());
}

void testAddReleaseKeepsOrderAdded() {
    Artist a("Test Artist", "Bay Area", "rap");
    a.addRelease(Release("First", 10));
    a.addRelease(Release("Second", 50));

    assert(a.getReleases().size() == 2);
    assert(a.getReleases()[0].getTitle() == "First");
    assert(a.getReleases()[1].getTitle() == "Second");
    assert(a.getReleases()[1].getDay() == 50);
}

void testRosterFindThenAddRelease() {
    Roster roster;
    roster.add(Artist("Test Artist", "Bay Area", "rap"));

    // the same steps Program::handleAddRelease takes
    Artist* found = roster.find("Test Artist");
    assert(found != nullptr);
    found->addRelease(Release("Blue Room", 120));

    // the release must be stored in the roster's artist, not a copy
    const Artist* again = roster.find("Test Artist");
    assert(again->getReleases().size() == 1);
    assert(again->getReleases()[0].getTitle() == "Blue Room");
}

void testFindUnknownArtistReturnsNull() {
    Roster roster;
    assert(roster.find("Nobody") == nullptr);
}

void testDuplicateArtistRejected() {
    Roster roster;
    assert(roster.add(Artist("Test Artist", "Bay Area", "rap")));
    assert(!roster.add(Artist("Test Artist", "LA", "rap")));
    assert(roster.size() == 1);
}

void testPrintReleasesListsTitles() {
    Artist a("Test Artist", "Bay Area", "rap");
    a.addRelease(Release("Blue Room", 120));
    Score s(&a, 1.0, 1.0, Metric::SpotifyStreams);
    ReportManager report(&a, &s);

    std::string output = capturePrintReleases(report);
    assert(output.find("Blue Room") != std::string::npos);
    assert(output.find("day 120") != std::string::npos);
}

void testPrintReleasesWhenEmpty() {
    Artist a("Test Artist", "Bay Area", "rap");
    Score s(&a, 1.0, 1.0, Metric::SpotifyStreams);
    ReportManager report(&a, &s);

    std::string output = capturePrintReleases(report);
    assert(output.find("no releases") != std::string::npos);
}

int main() {
    testReleaseStoresValues();
    testNewArtistHasNoReleases();
    testAddReleaseKeepsOrderAdded();
    testRosterFindThenAddRelease();
    testFindUnknownArtistReturnsNull();
    testDuplicateArtistRejected();
    testPrintReleasesListsTitles();
    testPrintReleasesWhenEmpty();

    std::cout << "All release tests passed.\n";
    return 0;
}
