#ifndef LOCK_GUARD_H
#define LOCK_GUARD_H

#include "SeatMutex.h"
#include <vector>
#include <string>
#include <chrono>
#include <mutex>
#include <atomic>

/**
 * RAII wrapper for multiple seat locks
 * Automatically releases locks when going out of scope
 */
class MultiSeatLock {
private:
    SeatMutex& mutexManager;
    std::vector<std::string> lockedSeats;
    bool locked;

public:
    MultiSeatLock(SeatMutex& manager, 
                  const std::vector<std::string>& seatIds,
                  std::chrono::milliseconds timeout = std::chrono::seconds(5))
        : mutexManager(manager)
        , locked(false) {
        
        locked = mutexManager.tryLockSeats(seatIds, timeout);
        if (locked) {
            lockedSeats = seatIds;
        }
    }
    
    ~MultiSeatLock() {
        if (locked) {
            mutexManager.unlockSeats(lockedSeats);
        }
    }
    
    bool isLocked() const { return locked; }
    
    // Prevent copying
    MultiSeatLock(const MultiSeatLock&) = delete;
    MultiSeatLock& operator=(const MultiSeatLock&) = delete;
    
    // Allow moving
    MultiSeatLock(MultiSeatLock&& other) noexcept
        : mutexManager(other.mutexManager)
        , lockedSeats(std::move(other.lockedSeats))
        , locked(other.locked) {
        other.locked = false;
    }
};

#endif