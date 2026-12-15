#include "CsvImporter.h"
#include <cctype>
#include <fstream>
#include "Artist.h"
#include "Metrics.h"

namespace {

// Records one skipped row.
void skipRow(ImportResult& result, int lineNumber, const std::string& reason) {
    result.skipped++;
    result.errors.push_back("Line " + std::to_string(lineNumber) + ": " + reason);
}

std::string toLower(std::string text) {
    for (std::size_t i = 0; i < text.size(); i++) {
        text[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(text[i])));
    }
    return text;
}

bool hasSnapshotOnDay(const Artist& artist, int day) {
    const std::vector<Metrics>& history = artist.getMetricsHistory();
    for (std::size_t i = 0; i < history.size(); i++) {
        if (history[i].getDay() == day) {
            return true;
        }
    }
    return false;
}

}  // namespace

CsvImporter::CsvImporter(const std::string& filename) : filename(filename) {}

// Removes spaces, tabs, and line endings (\r) from both ends.
std::string CsvImporter::trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        start++;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        end--;
    }
    return text.substr(start, end - start);
}

// Splits on commas and trims each field. "a,b" gives 2 fields; "a," gives 2
// (the second empty), so missing values are caught later.
std::vector<std::string> CsvImporter::splitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); i++) {
        if (line[i] == ',') {
            fields.push_back(trim(current));
            current.clear();
        } else {
            current += line[i];
        }
    }
    fields.push_back(trim(current));
    return fields;
}

// Accepts only plain digits (no sign, no decimal point), up to 9 of them so
// the value always fits in an int.
bool CsvImporter::parseCount(const std::string& text, int& out) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    for (std::size_t i = 0; i < text.size(); i++) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    out = std::stoi(text);
    return true;
}

ImportResult CsvImporter::importInto(Roster& roster) const {
    ImportResult result;

    std::ifstream file(filename);
    if (!file.is_open()) {
        return result;   // fileOpened stays false
    }
    result.fileOpened = true;

    std::string line;
    int lineNumber = 0;
    bool sawFirstRow = false;

    while (std::getline(file, line)) {
        lineNumber++;

        std::string trimmed = trim(line);
        if (trimmed.empty()) {
            continue;   // blank lines are ignored
        }

        std::vector<std::string> fields = splitLine(trimmed);

        // The first non-blank row may be a header like "artist,day,..."
        if (!sawFirstRow) {
            sawFirstRow = true;
            if (toLower(fields[0]) == "artist") {
                continue;
            }
        }

        if (fields.size() != 4) {
            skipRow(result, lineNumber,
                    "expected 4 fields (artist,day,spotify_streams,instagram_followers) but found " +
                        std::to_string(fields.size()));
            continue;
        }

        Artist* artist = roster.find(fields[0]);
        if (artist == nullptr) {
            skipRow(result, lineNumber, "no artist named \"" + fields[0] + "\" on the roster");
            continue;
        }

        int day = 0;
        int streams = 0;
        int followers = 0;
        if (!parseCount(fields[1], day)) {
            skipRow(result, lineNumber, "day must be a whole number, got \"" + fields[1] + "\"");
            continue;
        }
        if (!parseCount(fields[2], streams)) {
            skipRow(result, lineNumber,
                    "spotify_streams must be a whole number, got \"" + fields[2] + "\"");
            continue;
        }
        if (!parseCount(fields[3], followers)) {
            skipRow(result, lineNumber,
                    "instagram_followers must be a whole number, got \"" + fields[3] + "\"");
            continue;
        }

        if (hasSnapshotOnDay(*artist, day)) {
            skipRow(result, lineNumber,
                    fields[0] + " already has a snapshot for day " + std::to_string(day));
            continue;
        }

        artist->addMetrics(Metrics(day, streams, followers));
        result.imported++;
    }

    return result;
}
