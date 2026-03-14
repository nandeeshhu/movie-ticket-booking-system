#ifndef SHOW_MANAGER_H
#define SHOW_MANAGER_H

#include "models/Show.h"
#include "models/Theater.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <shared_mutex>
#include <functional>

/**
 * Manages show scheduling, availability, and search operations
 * Handles complex queries like finding shows by movie, time, location
 */
class ShowManager {
private:
    static ShowManager* instance;
    static std::mutex instanceMutex;
    
    // All shows by ID
    std::unordered_map<std::string, std::shared_ptr<Show>> shows;
    
    // Indexes for fast lookup
    std::unordered_map<std::string, std::vector<std::string>> movieShows;     // movieId -> showIds
    std::unordered_map<std::string, std::vector<std::string>> theaterShows;   // theaterId -> showIds
    std::unordered_map<std::string, std::vector<std::string>> screenShows;    // screenId -> showIds
    
    // Time-based index (simplified - in real system would use a time-series DB)
    std::vector<std::string> upcomingShows;
    
    std::shared_mutex showsMutex;
    
    ShowManager() = default;
    
    // Helper to maintain indexes
    void addToIndexes(const std::shared_ptr<Show>& show);
    void removeFromIndexes(const std::shared_ptr<Show>& show);

public:
    static ShowManager* getInstance();
    
    // Add/Remove shows
    bool addShow(const std::shared_ptr<Show>& show);
    bool removeShow(const std::string& showId);
    
    // Get shows by various criteria
    std::shared_ptr<Show> getShow(const std::string& showId);
    std::vector<std::shared_ptr<Show>> getAllShows(bool onlyUpcoming = true);
    
    // Search functionality
    std::vector<std::shared_ptr<Show>> findShowsByMovie(const std::string& movieId);
    std::vector<std::shared_ptr<Show>> findShowsByTheater(const std::string& theaterId);
    std::vector<std::shared_ptr<Show>> findShowsByScreen(const std::string& screenId);
    
    std::vector<std::shared_ptr<Show>> findShowsByTimeRange(
        const std::chrono::system_clock::time_point& start,
        const std::chrono::system_clock::time_point& end);
    
    std::vector<std::shared_ptr<Show>> findShowsByLocation(
        const std::string& location,
        const std::chrono::system_clock::time_point& date);
    
    // Advanced search
    std::vector<std::shared_ptr<Show>> searchShows(
        const std::string& movieName = "",
        const std::string& location = "",
        const std::chrono::system_clock::time_point& date = {},
        const std::string& language = "");
    
    // Check availability
    bool hasAvailableSeats(const std::string& showId, int count = 1);
    
    // Get show statistics
    struct ShowStats {
        int totalBookings;
        int totalSeatsBooked;
        double totalRevenue;
        double occupancyRate;
    };
    
    ShowStats getShowStats(const std::string& showId);
    
    // Get popular shows
    std::vector<std::shared_ptr<Show>> getPopularShows(int limit = 5);
    
    // Update show price
    bool updateShowPrice(const std::string& showId, double newPrice);
    
    // Cancel all shows for a screen (maintenance)
    int cancelShowsForScreen(const std::string& screenId, 
                             const std::chrono::system_clock::time_point& fromTime,
                             const std::string& reason);
    
    // Clean up old shows
    int cleanupOldShows(int daysOld = 7);
};

#endif