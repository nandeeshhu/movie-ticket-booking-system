#ifndef SEAT_LOCK_SERVICE_H
#define SEAT_LOCK_SERVICE_H

#include "models/Seat.h"
#include "models/Show.h"
#include "concurrency/SeatMutex.h"
#include "concurrency/LockGuard.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <shared_mutex>
#include <atomic>

struct LockInfo {
    std::string userId;
    std::chrono::system_clock::time_point lockTime;
    std::vector<std::string> seatIds;
};

class SeatLockService {
private:
    static SeatLockService* instance;
    static std::mutex instanceMutex;
    
    SeatMutex seatMutexManager;
    
    // Track active locks: showId -> seatId -> LockInfo
    std::unordered_map<std::string, 
                       std::unordered_map<std::string, LockInfo>> activeLocks;
    std::shared_mutex locksMutex;
    
    // Background thread for cleaning expired locks
    std::thread cleanupThread;
    std::atomic<bool> running;
    
    SeatLockService();
    ~SeatLockService();

public:
    static SeatLockService* getInstance();
    
    // Lock seats for a user
    bool lockSeats(const std::string& showId, 
                   const std::string& userId,
                   const std::vector<std::string>& seatIds);
    
    // Release locks
    bool releaseLocks(const std::string& showId, const std::string& userId);
    bool releaseSeat(const std::string& showId, const std::string& seatId);
    
    // Check if seats are available
    bool areSeatsAvailable(const std::string& showId, 
                          const std::vector<std::string>& seatIds);
    
    // Get locked seats for a user
    std::vector<std::string> getUserLocks(const std::string& showId, 
                                          const std::string& userId);
    
    // Cleanup expired locks
    void cleanupExpiredLocks();
    
    // Check if lock is valid
    bool isLockValid(const std::string& showId, 
                     const std::string& seatId,
                     const std::string& userId);
};

#endif