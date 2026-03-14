#ifndef THEATER_SERVICE_H
#define THEATER_SERVICE_H

#include "models/Theater.h"
#include "models/Screen.h"
#include <string>
#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>

class TheaterService {
private:
    static TheaterService* instance;
    static std::mutex instanceMutex;
    
    std::unordered_map<std::string, std::shared_ptr<Theater>> theaters;
    std::mutex theatersMutex;
    
    TheaterService() = default;

public:
    static TheaterService* getInstance();
    
    // Theater management
    std::shared_ptr<Theater> addTheater(const std::string& name, const std::string& location);
    std::shared_ptr<Theater> getTheater(const std::string& theaterId);
    std::vector<std::shared_ptr<Theater>> getAllTheaters();
    
    // Screen management
    std::shared_ptr<Screen> addScreenToTheater(const std::string& theaterId,
                                               const std::string& screenName);
    bool addSeatsToScreen(const std::string& theaterId,
                         const std::string& screenId,
                         int rows, int cols,
                         SeatType type, double price);
    
    // Search
    std::vector<std::shared_ptr<Theater>> findTheatersByLocation(const std::string& location);
    
    // Display
    void displayAllTheaters();
};

#endif