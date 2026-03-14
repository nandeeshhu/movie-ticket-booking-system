#include "models/Theater.h"
#include <sstream>

Theater::Theater(const std::string& name, const std::string& location)
    : name(name)
    , location(location) {
    std::ostringstream oss;
    oss << "TH_" << name.substr(0, 3) << "_" << std::to_string(rand() % 1000);
    theaterId = oss.str();
}

void Theater::addScreen(const std::shared_ptr<Screen>& screen) {
    screens.push_back(screen);
    screenMap[screen->getScreenId()] = screen;
}

std::shared_ptr<Screen> Theater::getScreen(const std::string& screenId) {
    auto it = screenMap.find(screenId);
    if (it != screenMap.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<Screen>> Theater::getAllScreens() const {
    return screens;
}

std::string Theater::getTheaterId() const {
    return theaterId;
}

std::string Theater::getName() const {
    return name;
}

std::string Theater::getLocation() const {
    return location;
}

void Theater::displayInfo() const {
    std::cout << "\n=== Theater: " << name << " ===\n";
    std::cout << "Location: " << location << "\n";
    std::cout << "Screens: " << screens.size() << "\n";
    for (const auto& screen : screens) {
        std::cout << "  - " << screen->getScreenName() 
                  << " (" << screen->getTotalSeats() << " seats)\n";
    }
}