#ifndef THEATER_H
#define THEATER_H

#include "Screen.h"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

class Theater {
private:
    std::string theaterId;
    std::string name;
    std::string location;
    std::vector<std::shared_ptr<Screen>> screens;
    std::unordered_map<std::string, std::shared_ptr<Screen>> screenMap;

public:
    Theater(const std::string& name, const std::string& location);
    
    // Screen management
    void addScreen(const std::shared_ptr<Screen>& screen);
    std::shared_ptr<Screen> getScreen(const std::string& screenId);
    std::vector<std::shared_ptr<Screen>> getAllScreens() const;
    
    // Getters
    std::string getTheaterId() const;
    std::string getName() const;
    std::string getLocation() const;
    
    // Display
    void displayInfo() const;
};

#endif