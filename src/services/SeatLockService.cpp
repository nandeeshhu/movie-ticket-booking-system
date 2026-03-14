#include "services/SeatLockService.h"
#include "utils/Logger.h"
#include "utils/Config.h"
#include <thread>
#include <chrono>
#include <shared_mutex>
#include <mutex>
#include <atomic>

SeatLockService* SeatLockService::instance = nullptr;
std::mutex SeatLockService::instanceMutex;

SeatLockService::SeatLockService() : running(true) {
    // Start cleanup thread
    cleanupThread = std::thread([this]() {
        while (running) {
            std::this_thread::sleep_for(std::chrono::seconds(30));
            cleanupExpiredLocks();
        }
    });
}

SeatLockService::~SeatLockService() {
    running = false;
    if (cleanupThread.joinable()) {
        cleanupThread.join();
    }
}

SeatLockService* SeatLockService::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new SeatLockService();
    }
    return instance;
}

bool SeatLockService::lockSeats(const std::string& showId,
                                const std::string& userId,
                                const std::vector<std::string>& seatIds) {
    if (seatIds.empty()) return false;
    
    auto* logger = Logger::getInstance();
    auto* config = Config::getInstance();
    
    // First try to acquire the mutex locks
    if (!seatMutexManager.tryLockSeats(seatIds, std::chrono::seconds(5))) {
        logger->warning("Failed to acquire mutex locks for seats");
        return false;
    }
    
    // Check if seats are available and not locked by others
    {
        std::unique_lock<std::shared_mutex> writeLock(locksMutex);
        
        for (const auto& seatId : seatIds) {
            auto& showLocks = activeLocks[showId];
            auto it = showLocks.find(seatId);
            
            if (it != showLocks.end()) {
                // Check if lock is expired
                auto now = std::chrono::system_clock::now();
                auto expiryTime = it->second.lockTime + 
                    std::chrono::minutes(config->getSeatLockTimeoutMinutes());
                
                if (now < expiryTime && it->second.userId != userId) {
                    // Seat locked by another user
                    seatMutexManager.unlockSeats(seatIds);
                    logger->debug("Seat " + seatId + " locked by another user");
                    return false;
                }
            }
        }
        
        // All seats are available, create locks
        auto now = std::chrono::system_clock::now();
        
        for (const auto& seatId : seatIds) {
            LockInfo info;
            info.userId = userId;
            info.lockTime = now;
            info.seatIds.push_back(seatId);
            
            activeLocks[showId][seatId] = info;
            
            if (config->isConcurrencyLoggingEnabled()) {
                logger->logSeatLock(seatId, userId);
            }
        }
    }
    
    // Don't unlock the mutex - it will be released when booking completes or expires
    return true;
}

bool SeatLockService::releaseLocks(const std::string& showId, const std::string& userId) {
    std::unique_lock<std::shared_mutex> writeLock(locksMutex);
    
    auto showIt = activeLocks.find(showId);
    if (showIt == activeLocks.end()) {
        return false;
    }
    
    std::vector<std::string> seatsToRelease;
    auto& showLocks = showIt->second;
    
    // Find all locks for this user
    for (auto it = showLocks.begin(); it != showLocks.end();) {
        if (it->second.userId == userId) {
            seatsToRelease.push_back(it->first);
            it = showLocks.erase(it);
        } else {
            ++it;
        }
    }
    
    if (!seatsToRelease.empty()) {
        seatMutexManager.unlockSeats(seatsToRelease);
        Logger::getInstance()->debug("Released " + std::to_string(seatsToRelease.size()) + 
                                     " locks for user " + userId);
    }
    
    return !seatsToRelease.empty();
}

bool SeatLockService::releaseSeat(const std::string& showId, const std::string& seatId) {
    std::unique_lock<std::shared_mutex> writeLock(locksMutex);
    
    auto showIt = activeLocks.find(showId);
    if (showIt == activeLocks.end()) {
        return false;
    }
    
    auto& showLocks = showIt->second;
    auto seatIt = showLocks.find(seatId);
    
    if (seatIt != showLocks.end()) {
        showLocks.erase(seatIt);
        seatMutexManager.unlockSeats({seatId});
        return true;
    }
    
    return false;
}

bool SeatLockService::areSeatsAvailable(const std::string& showId,
                                        const std::vector<std::string>& seatIds) {
    std::shared_lock<std::shared_mutex> readLock(locksMutex);
    
    auto showIt = activeLocks.find(showId);
    if (showIt == activeLocks.end()) {
        return true;
    }
    
    const auto& showLocks = showIt->second;
    auto now = std::chrono::system_clock::now();
    auto* config = Config::getInstance();
    
    for (const auto& seatId : seatIds) {
        auto it = showLocks.find(seatId);
        if (it != showLocks.end()) {
            auto expiryTime = it->second.lockTime + 
                std::chrono::minutes(config->getSeatLockTimeoutMinutes());
            
            if (now < expiryTime) {
                // Lock is still valid
                return false;
            }
        }
    }
    
    return true;
}

std::vector<std::string> SeatLockService::getUserLocks(const std::string& showId,
                                                       const std::string& userId) {
    std::shared_lock<std::shared_mutex> readLock(locksMutex);
    std::vector<std::string> userSeats;
    
    auto showIt = activeLocks.find(showId);
    if (showIt == activeLocks.end()) {
        return userSeats;
    }
    
    const auto& showLocks = showIt->second;
    auto now = std::chrono::system_clock::now();
    auto* config = Config::getInstance();
    
    for (const auto& [seatId, lockInfo] : showLocks) {
        if (lockInfo.userId == userId) {
            auto expiryTime = lockInfo.lockTime + 
                std::chrono::minutes(config->getSeatLockTimeoutMinutes());
            
            if (now < expiryTime) {
                userSeats.push_back(seatId);
            }
        }
    }
    
    return userSeats;
}

void SeatLockService::cleanupExpiredLocks() {
    std::unique_lock<std::shared_mutex> writeLock(locksMutex);
    
    auto now = std::chrono::system_clock::now();
    auto* config = Config::getInstance();
    auto* logger = Logger::getInstance();
    
    int expiredCount = 0;
    
    for (auto& [showId, showLocks] : activeLocks) {
        for (auto it = showLocks.begin(); it != showLocks.end();) {
            auto expiryTime = it->second.lockTime + 
                std::chrono::minutes(config->getSeatLockTimeoutMinutes());
            
            if (now >= expiryTime) {
                // Lock expired, release it
                seatMutexManager.unlockSeats({it->first});
                it = showLocks.erase(it);
                expiredCount++;
            } else {
                ++it;
            }
        }
    }
    
    if (expiredCount > 0) {
        logger->debug("Cleaned up " + std::to_string(expiredCount) + " expired locks");
    }
}

bool SeatLockService::isLockValid(const std::string& showId,
                                  const std::string& seatId,
                                  const std::string& userId) {
    std::shared_lock<std::shared_mutex> readLock(locksMutex);
    
    auto showIt = activeLocks.find(showId);
    if (showIt == activeLocks.end()) {
        return false;
    }
    
    const auto& showLocks = showIt->second;
    auto it = showLocks.find(seatId);
    
    if (it == showLocks.end()) {
        return false;
    }
    
    if (it->second.userId != userId) {
        return false;
    }
    
    auto now = std::chrono::system_clock::now();
    auto expiryTime = it->second.lockTime + 
        std::chrono::minutes(Config::getInstance()->getSeatLockTimeoutMinutes());
    
    return now < expiryTime;
}