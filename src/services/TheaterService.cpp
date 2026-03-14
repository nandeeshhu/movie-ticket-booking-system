#include "services/TheaterService.h"
#include "utils/Logger.h"
#include <algorithm>

TheaterService* TheaterService::instance = nullptr;
std::mutex TheaterService::instanceMutex;

TheaterService* TheaterService::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new TheaterService();
    }
    return instance;
}

std::shared_ptr<Theater> TheaterService::addTheater(const std::string& name, 
                                                    const std::string& location) {
    auto theater = std::make_shared<Theater>(name, location);
    
    {
        std::unique_lock<std::mutex> writeLock(theatersMutex);
        theaters[theater->getTheaterId()] = theater;
    }
    
    Logger::getInstance()->info("Added theater: " + name + " at " + location);
    return theater;
}

std::shared_ptr<Theater> TheaterService::getTheater(const std::string& theaterId) {
    std::lock_guard<std::mutex> readLock(theatersMutex);
    auto it = theaters.find(theaterId);
    
    if (it != theaters.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Theater>> TheaterService::getAllTheaters() {
    std::lock_guard<std::mutex> readLock(theatersMutex);
    std::vector<std::shared_ptr<Theater>> result;
    
    for (const auto& [id, theater] : theaters) {
        result.push_back(theater);
    }
    
    return result;
}

std::shared_ptr<Screen> TheaterService::addScreenToTheater(const std::string& theaterId,
                                                           const std::string& screenName) {
    auto theater = getTheater(theaterId);
    if (!theater) {
        Logger::getInstance()->error("Theater not found: " + theaterId);
        return nullptr;
    }
    
    auto screen = std::make_shared<Screen>(screenName);
    theater->addScreen(screen);
    
    Logger::getInstance()->info("Added screen " + screenName + " to theater " + theater->getName());
    
    return screen;
}

bool TheaterService::addSeatsToScreen(const std::string& theaterId,
                                      const std::string& screenId,
                                      int rows, int cols,
                                      SeatType type, double price) {
    
    auto theater = getTheater(theaterId);
    if (!theater) {
        Logger::getInstance()->error("Theater not found: " + theaterId);
        return false;
    }
    
    auto screen = theater->getScreen(screenId);
    if (!screen) {
        Logger::getInstance()->error("Screen not found: " + screenId);
        return false;
    }
    
    screen->addSeats(rows, cols, type, price);
    
    Logger::getInstance()->info("Added " + std::to_string(rows * cols) + 
                               " seats to screen " + screen->getScreenName());
    
    return true;
}

std::vector<std::shared_ptr<Theater>> TheaterService::findTheatersByLocation(
    const std::string& location) {
    
    std::lock_guard<std::mutex> readLock(theatersMutex);
    std::vector<std::shared_ptr<Theater>> result;
    
    for (const auto& [id, theater] : theaters) {
        if (theater->getLocation().find(location) != std::string::npos) {
            result.push_back(theater);
        }
    }
    
    return result;
}

void TheaterService::displayAllTheaters() {
    std::lock_guard<std::mutex> readLock(theatersMutex);
    
    std::cout << "\n=== All Theaters ===\n";
    for (const auto& [id, theater] : theaters) {
        theater->displayInfo();
    }
}