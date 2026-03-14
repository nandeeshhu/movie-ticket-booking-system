#ifndef SEAT_MUTEX_H
#define SEAT_MUTEX_H

#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <string>
#include <memory>
#include <mutex>
#include <atomic>

/**
 * Manages mutexes for seats to enable fine-grained locking
 * This prevents deadlocks and allows concurrent bookings for different seats
 */
class SeatMutex {
private:
    std::unordered_map<std::string, std::unique_ptr<std::timed_mutex>> mutexMap;
    std::shared_mutex mapMutex; // For protecting the mutex map itself

public:
    // Get or create mutex for a seat
    std::timed_mutex& getMutex(const std::string& seatId);
    
    // Try to lock multiple seats atomically (to prevent deadlocks)
    bool tryLockSeats(const std::vector<std::string>& seatIds, 
                     std::chrono::milliseconds timeout);
    
    // Unlock multiple seats
    void unlockSeats(const std::vector<std::string>& seatIds);
};

#endif