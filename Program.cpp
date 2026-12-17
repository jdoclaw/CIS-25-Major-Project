#include "Program.h"
#include <iostream>
#include <string>
#include "Artist.h"
#include "CsvImporter.h"
#include "Metric.h"
#include "Release.h"
#include "ReportManager.h"
#include "Score.h"

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

bool readInt(const std::string& prompt, int& out) {
    std::string line = readLine(prompt);
    try {
        std::size_t used = 0;
        out = std::stoi(line, &used);
        return used == line.size();
    } catch (...) {
        return false;
    }
}

// '|' is the separator in the save file, so it can't be part of a name or title.
bool hasPipe(const std::string& text) {
    return text.find('|') != std::string::npos;
}

}  // namespace

Program::Program(const std::string& dataFile) : storage(dataFile) {}

void Program::run() {
    bool running = true;
    while (running) {
        showOptions();
        std::string choice = readLine("Choose an option: ");
        if (!std::cin) {
            break;
        }

        if (choice == "1") {
            handleAddArtist();
        } else if (choice == "2") {
            handleAddRelease();
        } else if (choice == "3") {
            handleListReleases();
        } else if (choice == "4") {
            handleImportCsv();
        } else if (choice == "5") {
            handleShowMetrics();
        } else if (choice == "6") {
            handleSave();
        } else if (choice == "7") {
            handleLoad();
        } else if (choice == "0") {
            running = false;
        } else {
            std::cout << "Unknown option.\n";
        }
    }
}

void Program::showOptions() const {
    std::cout << "\n== Artist Manager ==\n"
              << "1. Add artist\n"
              << "2. Add release to an artist\n"
              << "3. List an artist's releases\n"
              << "4. Import metric snapshots from a CSV file\n"
              << "5. Show an artist's metrics history\n"
              << "6. Save roster to file\n"
              << "7. Load roster from file\n"
              << "0. Quit\n";
}

void Program::handleAddArtist() {
    std::string name = readLine("Artist name: ");
    std::string region = readLine("Region: ");
    std::string genre = readLine("Main genre: ");

    if (name.empty()) {
        std::cout << "Name can't be empty.\n";
        return;
    }
    if (hasPipe(name) || hasPipe(region) || hasPipe(genre)) {
        std::cout << "Name, region, and genre can't contain '|'.\n";
        return;
    }
    if (!roster.add(Artist(name, region, genre))) {
        std::cout << name << " is already on the roster.\n";
        return;
    }
    std::cout << "Added " << name << ".\n";
}

void Program::handleAddRelease() {
    std::string name = readLine("Artist name: ");
    Artist* artist = roster.find(name);
    if (artist == nullptr) {
        std::cout << "No artist named \"" << name << "\".\n";
        return;
    }

    std::string title = readLine("Release title: ");
    if (title.empty()) {
        std::cout << "Title can't be empty.\n";
        return;
    }
    if (hasPipe(title)) {
        std::cout << "Title can't contain '|'.\n";
        return;
    }

    int day = 0;
    if (!readInt("Release date (days since Jan 1, 2026): ", day)) {
        std::cout << "The date must be a whole number.\n";
        return;
    }

    artist->addRelease(Release(title, day));
    std::cout << "Added \"" << title << "\" to " << name << ".\n";
}

void Program::handleListReleases() {
    std::string name = readLine("Artist name: ");
    Artist* artist = roster.find(name);
    if (artist == nullptr) {
        std::cout << "No artist named \"" << name << "\".\n";
        return;
    }

    // weights are placeholders until score feature exists.
    Score score(artist, 1.0, 1.0, Metric::SpotifyStreams);
    ReportManager report(artist, &score);
    report.printReleases();
}

void Program::handleImportCsv() {
    std::string filename = readLine("CSV file to import: ");
    if (filename.empty()) {
        std::cout << "File name can't be empty.\n";
        return;
    }

    CsvImporter importer(filename);
    ImportResult result = importer.importInto(roster);

    if (!result.fileOpened) {
        std::cout << "Couldn't open \"" << filename << "\".\n";
        return;
    }

    std::cout << "Imported " << result.imported << " snapshot(s), skipped "
              << result.skipped << ".\n";

    const std::size_t maxShown = 10;
    for (std::size_t i = 0; i < result.errors.size() && i < maxShown; i++) {
        std::cout << "  " << result.errors[i] << "\n";
    }
    if (result.errors.size() > maxShown) {
        std::cout << "  ...and " << (result.errors.size() - maxShown) << " more.\n";
    }
}

void Program::handleShowMetrics() {
    std::string name = readLine("Artist name: ");
    Artist* artist = roster.find(name);
    if (artist == nullptr) {
        std::cout << "No artist named \"" << name << "\".\n";
        return;
    }

    // placeholder Score, same as handleListReleases
    Score score(artist, 1.0, 1.0, Metric::SpotifyStreams);
    ReportManager report(artist, &score);
    report.printMetricsHistory();
}

void Program::handleSave() {
    if (!storage.save(roster)) {
        std::cout << "Couldn't save. Check that the data file can be written.\n";
        return;
    }
    std::cout << "Saved " << roster.size() << " artist(s).\n";
}

void Program::handleLoad() {
    if (!storage.load(roster)) {
        std::cout << "Couldn't load. The data file is missing or isn't valid, "
                  << "so nothing was changed.\n";
        return;
    }
    std::cout << "Loaded " << roster.size() << " artist(s). "
              << "Anything not saved before was replaced.\n";
}
