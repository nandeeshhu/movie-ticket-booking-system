#include "utils/Config.h"
#include <fstream>
#include <sstream>
#include <iostream>

Config* Config::instance = nullptr;

Config::Config() 
    : seatLockTimeoutMinutes(2)
    , maxSeatsPerBooking(10)
    , enableConcurrencyLogging(true)
    , taxRate(0.18)
    , currencySymbol("₹") {
}

Config* Config::getInstance() {
    if (instance == nullptr) {
        instance = new Config();
    }
    return instance;
}

int Config::getSeatLockTimeoutMinutes() const {
    return seatLockTimeoutMinutes;
}

int Config::getMaxSeatsPerBooking() const {
    return maxSeatsPerBooking;
}

bool Config::isConcurrencyLoggingEnabled() const {
    return enableConcurrencyLogging;
}

double Config::getTaxRate() const {
    return taxRate;
}

std::string Config::getCurrencySymbol() const {
    return currencySymbol;
}

void Config::setSeatLockTimeoutMinutes(int minutes) {
    if (minutes > 0 && minutes <= 30) {
        seatLockTimeoutMinutes = minutes;
    }
}

void Config::setMaxSeatsPerBooking(int max) {
    if (max > 0 && max <= 20) {
        maxSeatsPerBooking = max;
    }
}

bool Config::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string key, value;
        
        if (std::getline(iss, key, '=') && std::getline(iss, value)) {
            if (key == "seatLockTimeoutMinutes") {
                seatLockTimeoutMinutes = std::stoi(value);
            } else if (key == "maxSeatsPerBooking") {
                maxSeatsPerBooking = std::stoi(value);
            } else if (key == "enableConcurrencyLogging") {
                enableConcurrencyLogging = (value == "true");
            } else if (key == "taxRate") {
                taxRate = std::stod(value);
            }
        }
    }
    
    return true;
}