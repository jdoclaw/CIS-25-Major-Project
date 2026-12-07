#include "Release.h"

Release::Release(const std::string& title, int daysSinceJanFirst)
    : title(title), daysSinceJanFirst(daysSinceJanFirst) {}

const std::string& Release::getTitle() const {
    return title;
}

int Release::getDay() const {
    return daysSinceJanFirst;
}
