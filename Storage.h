#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <vector>
#include "Roster.h"

// Responsibility: saving a Roster to a text file and loading it back
//
// File format, one record per line, fields separated by '|':
//   ARTIST|name|region|genre
//   METRICS|day|monthlySpotifyStreams|instagramFollowers
//   RELEASE|title|day
// METRICS and RELEASE lines belong to the ARTIST line above them.

class Storage {
public:
    Storage(const std::string& filename);

    // Returns false if the file can't be written, or if any artist name,
    // region, genre, or release title contains '|' (nothing is written then).
    bool save(const Roster& roster) const;

    // Replaces the contents of roster with what is in the file. Returns false
    // and leaves roster unchanged if the file is missing or malformed.
    bool load(Roster& roster) const;

private:
    std::string filename;

    static std::vector<std::string> splitFields(const std::string& line);
    static bool parseInt(const std::string& text, int& out);
    static bool hasSeparator(const Artist& artist);
};

#endif
