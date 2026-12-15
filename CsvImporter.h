#ifndef CSVIMPORTER_H
#define CSVIMPORTER_H

#include <string>
#include <vector>
#include "Roster.h"

// ImportResult
// What happened during one import: whether the file opened, how many rows
// became snapshots, how many were skipped, and why each skipped row was
// skipped (one message per row, with its line number).
struct ImportResult {
    bool fileOpened = false;
    int imported = 0;
    int skipped = 0;
    std::vector<std::string> errors;
};

// CsvImporter
// Responsibility: reading dated metric snapshots from a CSV file and adding
// them to artists that are already on a Roster. Owns the file format and all
// parsing and validation. A bad row is skipped and reported, never fatal, so
// one typo doesn't throw away the rest of the file.
//
// Expected format (the header row is optional):
//   artist,day,spotify_streams,instagram_followers
//   Some Artist,273,12000,3100
// 'day' is days since Jan 1, 2026. Numbers must be whole and non-negative.
// Quoted fields are not supported, so artist names can't contain commas.
//
// A row is skipped if: it doesn't have 4 fields, the artist isn't on the
// roster, a number is invalid, or the artist already has a snapshot for that
// day (so importing the same file twice can't double the data).
//
// Constructor needs:
//   filename - path of the CSV file to read
//
// Member variables:
//   filename - the CSV file

class CsvImporter {
public:
    CsvImporter(const std::string& filename);

    // Reads the file and adds every valid row to the matching artist.
    ImportResult importInto(Roster& roster) const;

private:
    std::string filename;

    static std::string trim(const std::string& text);
    static std::vector<std::string> splitLine(const std::string& line);
    static bool parseCount(const std::string& text, int& out);
};

#endif
