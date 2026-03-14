#ifndef SEAT_MANAGER_H
#define SEAT_MANAGER_H

#include "models/Seat.h"
#include "models/Show.h"
#include "concurrency/SeatMutex.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <shared_mutex>

/**
 * Manages seat inventory and availability across shows
 * Acts as a facade between services and seat models
 */
class SeatManager {
private:
    static SeatManager* instance;
    static std::mutex instanceMutex;
    
    // Cache seat status per show for quick lookups
    std::unordered_map<std::string, std::unordered_map<std::string, SeatStatus>> seatStatusCache;
    std::shared_mutex cacheMutex;
    
    SeatManager() = default;

public:
    static SeatManager* getInstance();
    
    // Initialize seats for a show
    void initializeShowSeats(const std::shared_ptr<Show>& show);
    
    // Check seat availability
    bool areSeatsAvailable(const std::shared_ptr<Show>& show, 
                           const std::vector<std::string>& seatIds);
    
    // Get available seats count
    int getAvailableSeatsCount(const std::shared_ptr<Show>& show);
    
    // Get seat layout for display
    std::vector<std::vector<std::string>> getSeatLayout(const std::shared_ptr<Show>& show);
    
    // Bulk seat operations
    bool lockSeats(const std::shared_ptr<Show>& show, 
                   const std::vector<std::string>& seatIds);
    
    bool bookSeats(const std::shared_ptr<Show>& show, 
                   const std::vector<std::string>& seatIds);
    
    void releaseSeats(const std::shared_ptr<Show>& show, 
                      const std::vector<std::string>& seatIds);
    
    // Get seat types and pricing
    std::unordered_map<std::string, double> getSeatPrices(const std::shared_ptr<Show>& show);
    
    // Find best available seats (for auto-assignment)
    std::vector<std::string> findBestAvailableSeats(const std::shared_ptr<Show>& show, 
                                                    int count, 
                                                    bool together = true);
    
    // Clear cache for a show (when show ends)
    void clearShowCache(const std::string& showId);
};

#endif