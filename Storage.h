#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include "Roster.h"

// Responsibility: saving a Roster to a file and loading it back

class Storage {
public:
    Storage(const std::string& filename);

    bool save(const Roster& roster) const;
    bool load(Roster& roster) const;

private:
    std::string filename;

    
};

#endif