#include "Roster.h"

Roster::Roster() {}

bool Roster::add(const Artist& a) {
    if (find(a.getName()) != nullptr) {
        return false;
    }
    artists.push_back(a);
    return true;
}

Artist* Roster::find(const std::string& name) {
    for (std::size_t i = 0; i < artists.size(); i++) {
        if (artists[i].getName() == name) {
            return &artists[i];
        }
    }
    return nullptr;
}

const Artist* Roster::find(const std::string& name) const {
    for (std::size_t i = 0; i < artists.size(); i++) {
        if (artists[i].getName() == name) {
            return &artists[i];
        }
    }
    return nullptr;
}

bool Roster::remove(const std::string& name) {
    for (std::size_t i = 0; i < artists.size(); i++) {
        if (artists[i].getName() == name) {
            artists.erase(artists.begin() + i);
            return true;
        }
    }
    return false;
}

int Roster::size() const {
    return static_cast<int>(artists.size());
}

const std::vector<Artist>& Roster::getAll() const {
    return artists;
}