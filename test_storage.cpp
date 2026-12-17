// Tests for feature 3: save the roster to a file and load it back.
// Plain asserts for now; run with `make test`.

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "Artist.h"
#include "Roster.h"
#include "Storage.h"

const std::string TEST_FILE = "test_storage_tmp.txt";

void writeFile(const std::string& contents) {
    std::ofstream out(TEST_FILE, std::ios::binary);
    out << contents;
}

std::string readFile() {
    std::ifstream in(TEST_FILE, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

void removeFile() {
    std::remove(TEST_FILE.c_str());
}

Roster makeFilledRoster() {
    Roster roster;

    Artist a("Demo Artist A", "Bay Area", "rap");
    a.addMetrics(Metrics(273, 12000, 3100));
    a.addMetrics(Metrics(304, 15500, 3600));
    a.addRelease(Release("Blue Room", 120));
    a.addRelease(Release("Before The Year", -5));   // days can be negative
    roster.add(a);

    roster.add(Artist("Name With Spaces", "", ""));   // empty region and genre
    return roster;
}

void testFileFormat() {
    Roster roster;
    Artist a("Demo", "Bay Area", "rap");
    a.addMetrics(Metrics(273, 12000, 3100));
    a.addRelease(Release("Blue Room", 120));
    roster.add(a);

    assert(Storage(TEST_FILE).save(roster));
    assert(readFile() ==
           "ARTIST|Demo|Bay Area|rap\n"
           "METRICS|273|12000|3100\n"
           "RELEASE|Blue Room|120\n");
    removeFile();
}

void testRoundTripKeepsEverything() {
    Roster original = makeFilledRoster();
    Storage storage(TEST_FILE);
    assert(storage.save(original));

    Roster loaded;
    assert(storage.load(loaded));
    assert(loaded.size() == 2);

    const Artist* a = loaded.find("Demo Artist A");
    assert(a != nullptr);
    assert(a->getRegion() == "Bay Area");
    assert(a->getMainGenre() == "rap");
    assert(a->getMetricsHistory().size() == 2);
    assert(a->getMetricsHistory()[0].getDay() == 273);
    assert(a->getMetricsHistory()[0].getMonthlySpotifyStreams() == 12000);
    assert(a->getMetricsHistory()[0].getInstagramFollowers() == 3100);
    assert(a->getMetricsHistory()[1].getDay() == 304);
    assert(a->getReleases().size() == 2);
    assert(a->getReleases()[0].getTitle() == "Blue Room");
    assert(a->getReleases()[0].getDay() == 120);
    assert(a->getReleases()[1].getTitle() == "Before The Year");
    assert(a->getReleases()[1].getDay() == -5);

    const Artist* b = loaded.find("Name With Spaces");
    assert(b != nullptr);
    assert(b->getRegion().empty());
    assert(b->getMainGenre().empty());
    assert(b->getMetricsHistory().empty());
    assert(b->getReleases().empty());
    removeFile();
}

void testLoadReplacesWhatWasInMemory() {
    Storage storage(TEST_FILE);
    assert(storage.save(makeFilledRoster()));

    Roster roster;
    roster.add(Artist("Old Artist", "LA", "rap"));
    assert(storage.load(roster));

    assert(roster.size() == 2);
    assert(roster.find("Old Artist") == nullptr);
    assert(roster.find("Demo Artist A") != nullptr);
    removeFile();
}

void testEmptyRosterRoundTrip() {
    Storage storage(TEST_FILE);
    Roster empty;
    assert(storage.save(empty));

    Roster roster;
    roster.add(Artist("Old Artist", "LA", "rap"));
    assert(storage.load(roster));
    assert(roster.size() == 0);
    removeFile();
}

void testSaveOverwritesOldFile() {
    Storage storage(TEST_FILE);
    assert(storage.save(makeFilledRoster()));

    Roster small;
    small.add(Artist("Only One", "ATL", "rap"));
    assert(storage.save(small));

    Roster loaded;
    assert(storage.load(loaded));
    assert(loaded.size() == 1);
    assert(loaded.find("Only One") != nullptr);
    removeFile();
}

void testMissingFileReturnsFalse() {
    Roster roster;
    roster.add(Artist("Keep Me", "LA", "rap"));

    assert(!Storage("this_file_does_not_exist.txt").load(roster));
    assert(roster.size() == 1);
    assert(roster.find("Keep Me") != nullptr);
}

void testMalformedFilesLeaveRosterUntouched() {
    const std::string bad[] = {
        "BOGUS|x|y|z\n",                                  // unknown record type
        "METRICS|1|2|3\n",                                // metrics before any artist
        "RELEASE|Title|5\n",                              // release before any artist
        "ARTIST|A|r|g\nMETRICS|abc|2|3\n",                // not a number
        "ARTIST|A|r|g\nMETRICS|1|2\n",                    // too few fields
        "ARTIST|A|r|g\nMETRICS|1|2|3|4\n",                // too many fields
        "ARTIST|A|r|g\nRELEASE|Title\n",                  // too few fields
        "ARTIST|A|r|g\nRELEASE||5\n",                     // empty title
        "ARTIST|A|r\n",                                   // too few fields
        "ARTIST||r|g\n",                                  // empty name
        "ARTIST|A|r|g\nARTIST|A|r2|g2\n",                 // same name twice
        "ARTIST|Good|r|g\nMETRICS|1|2|3\nBOGUS\n"         // good lines, then a bad one
    };

    for (const std::string& contents : bad) {
        writeFile(contents);
        Roster roster;
        roster.add(Artist("Keep Me", "LA", "rap"));

        assert(!Storage(TEST_FILE).load(roster));
        assert(roster.size() == 1);
        assert(roster.find("Keep Me") != nullptr);
    }
    removeFile();
}

void testBlankLinesAndWindowsLineEndings() {
    writeFile("ARTIST|A|r|g\r\n\r\nMETRICS|1|2|3\r\nRELEASE|T|4\r\n\r\n");

    Roster roster;
    assert(Storage(TEST_FILE).load(roster));
    assert(roster.size() == 1);

    const Artist* a = roster.find("A");
    assert(a != nullptr);
    assert(a->getMainGenre() == "g");
    assert(a->getMetricsHistory().size() == 1);
    assert(a->getReleases()[0].getTitle() == "T");
    removeFile();
}

void testSaveRefusesTextWithSeparator() {
    Storage storage(TEST_FILE);
    assert(storage.save(makeFilledRoster()));   // a good file already exists

    Roster badName;
    badName.add(Artist("A|B", "LA", "rap"));
    assert(!storage.save(badName));

    Roster badRegion;
    badRegion.add(Artist("Fine", "L|A", "rap"));
    assert(!storage.save(badRegion));

    Roster badTitle;
    Artist a("Fine", "LA", "rap");
    a.addRelease(Release("Bad|Title", 1));
    badTitle.add(a);
    assert(!storage.save(badTitle));

    // the refused saves must not have touched the good file
    Roster loaded;
    assert(storage.load(loaded));
    assert(loaded.size() == 2);
    removeFile();
}

void testSaveToUnwritablePathReturnsFalse() {
    Roster roster = makeFilledRoster();
    assert(!Storage("no_such_folder_here/data.txt").save(roster));
}

int main() {
    testFileFormat();
    testRoundTripKeepsEverything();
    testLoadReplacesWhatWasInMemory();
    testEmptyRosterRoundTrip();
    testSaveOverwritesOldFile();
    testMissingFileReturnsFalse();
    testMalformedFilesLeaveRosterUntouched();
    testBlankLinesAndWindowsLineEndings();
    testSaveRefusesTextWithSeparator();
    testSaveToUnwritablePathReturnsFalse();

    std::cout << "All storage tests passed.\n";
    return 0;
}
