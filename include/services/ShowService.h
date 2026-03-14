#ifndef SHOW_SERVICE_H
#define SHOW_SERVICE_H

#include "models/Show.h"
#include "models/Theater.h"
#include <string>
#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>

class ShowService {
private:
    static ShowService* instance;
    static std::mutex instanceMutex;
    
    std::unordered_map<std::string, std::shared_ptr<Show>> shows;
    std::unordered_map<std::string, std::vector<std::string>> theaterShows;
    std::mutex showsMutex;
    
    ShowService() = default;

public:
    static ShowService* getInstance();
    
    // Create a new show
    std::shared_ptr<Show> createShow(const std::shared_ptr<Movie>& movie,
                                     const std::shared_ptr<Screen>& screen,
                                     const std::chrono::system_clock::time_point& startTime,
                                     double basePrice);
    
    // Get shows
    std::shared_ptr<Show> getShow(const std::string& showId);
    std::vector<std::shared_ptr<Show>> getAllShows();
    std::vector<std::shared_ptr<Show>> getShowsByTheater(const std::string& theaterId);
    std::vector<std::shared_ptr<Show>> getShowsByMovie(const std::string& movieId);
    std::vector<std::shared_ptr<Show>> getShowsByDate(const std::chrono::system_clock::time_point& date);
    
    // Check for scheduling conflicts
    bool hasScheduleConflict(const std::shared_ptr<Screen>& screen,
                            const std::chrono::system_clock::time_point& startTime,
                            int durationMinutes);
    
    // Cancel show
    bool cancelShow(const std::string& showId);
    
    // Update show price
    bool updateShowPrice(const std::string& showId, double newPrice);
};

#endif