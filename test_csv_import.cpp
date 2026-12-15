// Tests for feature 2: import metric snapshots from a CSV file.
// Plain asserts for now; run with `make test`.

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "Artist.h"
#include "CsvImporter.h"
#include "Metric.h"
#include "ReportManager.h"
#include "Roster.h"
#include "Score.h"

const std::string TEST_FILE = "test_import_tmp.csv";
const std::string HEADER = "artist,day,spotify_streams,instagram_followers\n";

void writeFile(const std::string& contents) {
    std::ofstream out(TEST_FILE, std::ios::binary);
    out << contents;
}

void removeFile() {
    std::remove(TEST_FILE.c_str());
}

Roster makeRoster() {
    Roster roster;
    roster.add(Artist("Demo A", "Bay Area", "rap"));
    roster.add(Artist("Demo B", "Atlanta", "rap"));
    return roster;
}

bool contains(const std::string& text, const std::string& piece) {
    return text.find(piece) != std::string::npos;
}

void testImportsValidRows() {
    writeFile(HEADER + "Demo A,100,5000,1200\nDemo A,130,6500,1500\nDemo B,100,9000,4000\n");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.fileOpened);
    assert(result.imported == 3);
    assert(result.skipped == 0);
    assert(result.errors.empty());

    const Artist* a = roster.find("Demo A");
    assert(a->getMetricsHistory().size() == 2);
    assert(a->getMetricsHistory()[1].getDay() == 130);
    assert(a->getMetricsHistory()[1].getMonthlySpotifyStreams() == 6500);
    assert(a->getMetricsHistory()[1].getInstagramFollowers() == 1500);
    assert(roster.find("Demo B")->getMetricsHistory().size() == 1);
    removeFile();
}

void testRowsEndUpSortedByDate() {
    writeFile(HEADER + "Demo A,300,3,3\nDemo A,100,1,1\nDemo A,200,2,2\n");
    Roster roster = makeRoster();

    CsvImporter(TEST_FILE).importInto(roster);

    const Artist* a = roster.find("Demo A");
    assert(a->getMetricsHistory().size() == 3);
    assert(a->getMetricsHistory()[0].getDay() == 100);
    assert(a->getMetricsHistory()[1].getDay() == 200);
    assert(a->getMetricsHistory()[2].getDay() == 300);
    removeFile();
}

void testHeaderIsOptionalAndCaseInsensitive() {
    Roster roster = makeRoster();

    writeFile("Demo A,10,500,200\n");
    ImportResult noHeader = CsvImporter(TEST_FILE).importInto(roster);
    assert(noHeader.imported == 1);
    assert(noHeader.skipped == 0);

    writeFile("Artist,Day,Spotify,Instagram\nDemo B,10,500,200\n");
    ImportResult upperHeader = CsvImporter(TEST_FILE).importInto(roster);
    assert(upperHeader.imported == 1);
    assert(upperHeader.skipped == 0);
    removeFile();
}

void testBlankLinesAndSpacesIgnored() {
    writeFile("\n\n" + HEADER + "\n  Demo A , 10 , 500 , 200 \n\n");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.imported == 1);
    assert(result.skipped == 0);
    assert(roster.find("Demo A")->getMetricsHistory()[0].getInstagramFollowers() == 200);
    removeFile();
}

void testWindowsLineEndings() {
    writeFile("artist,day,spotify_streams,instagram_followers\r\nDemo A,10,500,200\r\n");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.imported == 1);
    assert(result.skipped == 0);
    assert(roster.find("Demo A")->getMetricsHistory()[0].getInstagramFollowers() == 200);
    removeFile();
}

void testUnknownArtistSkippedAndReported() {
    writeFile(HEADER + "Nobody,10,500,200\n");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.imported == 0);
    assert(result.skipped == 1);
    assert(result.errors.size() == 1);
    assert(contains(result.errors[0], "Line 2"));
    assert(contains(result.errors[0], "Nobody"));
    removeFile();
}

void testBadNumbersSkipped() {
    writeFile(HEADER +
              "Demo A,abc,500,200\n"          // day not a number
              "Demo A,10,-5,200\n"            // negative
              "Demo A,10,500,\n"              // empty
              "Demo A,10,12.5,200\n"          // decimal
              "Demo A,10,9999999999,200\n");  // too large
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.imported == 0);
    assert(result.skipped == 5);
    assert(result.errors.size() == 5);
    assert(roster.find("Demo A")->getMetricsHistory().empty());
    removeFile();
}

void testWrongFieldCountSkipped() {
    writeFile(HEADER + "Demo A,10,500\nDemo A,10,500,200,9\n");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.imported == 0);
    assert(result.skipped == 2);
    assert(contains(result.errors[0], "4 fields"));
    removeFile();
}

void testGoodRowsSurviveBadRows() {
    writeFile(HEADER + "Demo A,10,500,200\nNobody,10,1,1\nDemo B,20,600,300\n");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.imported == 2);
    assert(result.skipped == 1);
    assert(roster.find("Demo A")->getMetricsHistory().size() == 1);
    assert(roster.find("Demo B")->getMetricsHistory().size() == 1);
    removeFile();
}

void testMissingFileReported() {
    Roster roster = makeRoster();

    ImportResult result = CsvImporter("this_file_does_not_exist.csv").importInto(roster);

    assert(!result.fileOpened);
    assert(result.imported == 0);
    assert(result.skipped == 0);
}

void testEmptyFile() {
    writeFile("");
    Roster roster = makeRoster();

    ImportResult result = CsvImporter(TEST_FILE).importInto(roster);

    assert(result.fileOpened);
    assert(result.imported == 0);
    assert(result.skipped == 0);
    removeFile();
}

void testSameDayNotImportedTwice() {
    writeFile(HEADER + "Demo A,10,500,200\nDemo A,20,600,300\n");
    Roster roster = makeRoster();

    ImportResult first = CsvImporter(TEST_FILE).importInto(roster);
    assert(first.imported == 2);

    // importing the same file again must not double the data
    ImportResult second = CsvImporter(TEST_FILE).importInto(roster);
    assert(second.imported == 0);
    assert(second.skipped == 2);
    assert(contains(second.errors[0], "already has a snapshot"));
    assert(roster.find("Demo A")->getMetricsHistory().size() == 2);

    // two rows for the same day inside one file: only the first counts
    writeFile(HEADER + "Demo B,50,1,1\nDemo B,50,2,2\n");
    ImportResult sameFile = CsvImporter(TEST_FILE).importInto(roster);
    assert(sameFile.imported == 1);
    assert(sameFile.skipped == 1);
    assert(roster.find("Demo B")->getMetricsHistory()[0].getMonthlySpotifyStreams() == 1);
    removeFile();
}

std::string capturePrintMetrics(const ReportManager& report) {
    std::ostringstream out;
    std::streambuf* old = std::cout.rdbuf(out.rdbuf());
    report.printMetricsHistory();
    std::cout.rdbuf(old);
    return out.str();
}

void testPrintMetricsHistory() {
    writeFile(HEADER + "Demo A,10,500,200\n");
    Roster roster = makeRoster();
    CsvImporter(TEST_FILE).importInto(roster);
    removeFile();

    const Artist* a = roster.find("Demo A");
    Score score(a, 1.0, 1.0, Metric::SpotifyStreams);
    ReportManager report(a, &score);
    std::string output = capturePrintMetrics(report);
    assert(contains(output, "day 10"));
    assert(contains(output, "500"));
    assert(contains(output, "200"));

    const Artist* b = roster.find("Demo B");
    Score scoreB(b, 1.0, 1.0, Metric::SpotifyStreams);
    ReportManager reportB(b, &scoreB);
    assert(contains(capturePrintMetrics(reportB), "no metric snapshots"));
}

int main() {
    testImportsValidRows();
    testRowsEndUpSortedByDate();
    testHeaderIsOptionalAndCaseInsensitive();
    testBlankLinesAndSpacesIgnored();
    testWindowsLineEndings();
    testUnknownArtistSkippedAndReported();
    testBadNumbersSkipped();
    testWrongFieldCountSkipped();
    testGoodRowsSurviveBadRows();
    testMissingFileReported();
    testEmptyFile();
    testSameDayNotImportedTwice();
    testPrintMetricsHistory();

    std::cout << "All CSV import tests passed.\n";
    return 0;
}
