#include "Storage.h"
#include <fstream>
#include "Artist.h"
#include "Metrics.h"
#include "Release.h"

namespace {

bool hasPipe(const std::string& text) {
    return text.find('|') != std::string::npos;
}

}  // namespace

Storage::Storage(const std::string& filename) : filename(filename) {}

// True if any text we would write contains the '|' separator.
bool Storage::hasSeparator(const Artist& artist) {
    if (hasPipe(artist.getName()) || hasPipe(artist.getRegion()) ||
        hasPipe(artist.getMainGenre())) {
        return true;
    }
    const std::vector<Release>& releases = artist.getReleases();
    for (std::size_t i = 0; i < releases.size(); i++) {
        if (hasPipe(releases[i].getTitle())) {
            return true;
        }
    }
    return false;
}

// Splits on '|' and keeps empty fields ("a||b" gives 3 fields), because
// region and genre are allowed to be empty.
std::vector<std::string> Storage::splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); i++) {
        if (line[i] == '|') {
            fields.push_back(current);
            current.clear();
        } else {
            current += line[i];
        }
    }
    fields.push_back(current);
    return fields;
}

// Whole number, optional leading '-' (release days can be before 2026).
bool Storage::parseInt(const std::string& text, int& out) {
    try {
        std::size_t used = 0;
        out = std::stoi(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

bool Storage::save(const Roster& roster) const {
    const std::vector<Artist>& artists = roster.getAll();

    // check everything first so a bad name can't leave a half-written file
    for (std::size_t i = 0; i < artists.size(); i++) {
        if (hasSeparator(artists[i])) {
            return false;
        }
    }

    std::ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    for (std::size_t i = 0; i < artists.size(); i++) {
        const Artist& a = artists[i];
        out << "ARTIST|" << a.getName() << "|" << a.getRegion() << "|"
            << a.getMainGenre() << "\n";

        const std::vector<Metrics>& history = a.getMetricsHistory();
        for (std::size_t j = 0; j < history.size(); j++) {
            out << "METRICS|" << history[j].getDay() << "|"
                << history[j].getMonthlySpotifyStreams() << "|"
                << history[j].getInstagramFollowers() << "\n";
        }

        const std::vector<Release>& releases = a.getReleases();
        for (std::size_t j = 0; j < releases.size(); j++) {
            out << "RELEASE|" << releases[j].getTitle() << "|"
                << releases[j].getDay() << "\n";
        }
    }

    out.flush();
    return out.good();
}

bool Storage::load(Roster& roster) const {
    std::ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    // build into a separate roster so a bad file can't leave us half-loaded
    Roster loaded;
    Artist* current = nullptr;
    std::string line;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();   // file edited on Windows
        }
        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields = splitFields(line);

        if (fields[0] == "ARTIST") {
            if (fields.size() != 4 || fields[1].empty()) {
                return false;
            }
            if (!loaded.add(Artist(fields[1], fields[2], fields[3]))) {
                return false;   // same name twice
            }
            current = loaded.find(fields[1]);
        } else if (fields[0] == "METRICS") {
            int day = 0;
            int streams = 0;
            int followers = 0;
            if (current == nullptr || fields.size() != 4) {
                return false;
            }
            if (!parseInt(fields[1], day) || !parseInt(fields[2], streams) ||
                !parseInt(fields[3], followers)) {
                return false;
            }
            current->addMetrics(Metrics(day, streams, followers));
        } else if (fields[0] == "RELEASE") {
            int day = 0;
            if (current == nullptr || fields.size() != 3 || fields[1].empty()) {
                return false;
            }
            if (!parseInt(fields[2], day)) {
                return false;
            }
            current->addRelease(Release(fields[1], day));
        } else {
            return false;   // unknown record type
        }
    }

    if (in.bad()) {
        return false;
    }

    roster = loaded;
    return true;
}
