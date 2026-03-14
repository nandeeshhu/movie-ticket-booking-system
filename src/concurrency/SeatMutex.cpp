#include "concurrency/SeatMutex.h"
#include <algorithm>
#include <mutex>
#include <atomic>

std::timed_mutex& SeatMutex::getMutex(const std::string& seatId) {
    // First check with shared lock
    {
        std::shared_lock<std::shared_mutex> readLock(mapMutex);
        auto it = mutexMap.find(seatId);
        if (it != mutexMap.end()) {
            return *(it->second);
        }
    }
    
    // If not found, acquire exclusive lock to create
    std::unique_lock<std::shared_mutex> writeLock(mapMutex);
    auto [it, inserted] = mutexMap.emplace(
        seatId, std::make_unique<std::timed_mutex>()
    );
    return *(it->second);
}

bool SeatMutex::tryLockSeats(const std::vector<std::string>& seatIds, 
                            std::chrono::milliseconds timeout) {
    if (seatIds.empty()) return true;
    
    // Sort seatIds to ensure consistent locking order (prevents deadlock)
    std::vector<std::string> sortedSeats = seatIds;
    std::sort(sortedSeats.begin(), sortedSeats.end());
    
    std::vector<std::timed_mutex*> lockedMutexes;
    lockedMutexes.reserve(sortedSeats.size());
    
    auto startTime = std::chrono::steady_clock::now();
    
    // Try to lock all seats in order
    for (const auto& seatId : sortedSeats) {
        auto& mutex = getMutex(seatId);
        
        auto remainingTime = timeout - 
            (std::chrono::steady_clock::now() - startTime);
        
        if (remainingTime <= std::chrono::milliseconds(0)) {
            // Timeout, unlock what we've locked so far
            for (auto* lockedMutex : lockedMutexes) {
                lockedMutex->unlock();
            }
            return false;
        }
        
        if (mutex.try_lock_for(remainingTime)) {
            lockedMutexes.push_back(&mutex);
        } else {
            // Failed to lock, unlock previous locks
            for (auto* lockedMutex : lockedMutexes) {
                lockedMutex->unlock();
            }
            return false;
        }
    }
    
    return true;
}

void SeatMutex::unlockSeats(const std::vector<std::string>& seatIds) {
    // Sort to match locking order
    std::vector<std::string> sortedSeats = seatIds;
    std::sort(sortedSeats.begin(), sortedSeats.end());
    
    // Unlock in reverse order
    for (auto it = sortedSeats.rbegin(); it != sortedSeats.rend(); ++it) {
        auto& mutex = getMutex(*it);
        mutex.unlock();
    }
}