#include "managers/SeatManager.h"
#include "utils/Logger.h"
#include <algorithm>
#include <random>

SeatManager* SeatManager::instance = nullptr;
std::mutex SeatManager::instanceMutex;

SeatManager* SeatManager::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new SeatManager();
    }
    return instance;
}

void SeatManager::initializeShowSeats(const std::shared_ptr<Show>& show) {
    std::unique_lock<std::shared_mutex> writeLock(cacheMutex);
    
    auto& showCache = seatStatusCache[show->getShowId()];
    auto seats = show->getAllSeats();
    
    for (const auto& seat : seats) {
        showCache[seat->getSeatId()] = seat->getStatus();
    }
    
    Logger::getInstance()->debug("Initialized seat cache for show: " + show->getShowId());
}

bool SeatManager::areSeatsAvailable(const std::shared_ptr<Show>& show, 
                                     const std::vector<std::string>& seatIds) {
    std::shared_lock<std::shared_mutex> readLock(cacheMutex);
    
    auto showIt = seatStatusCache.find(show->getShowId());
    if (showIt == seatStatusCache.end()) {
        // Cache miss, initialize and try again
        readLock.unlock();
        initializeShowSeats(show);
        return areSeatsAvailable(show, seatIds);
    }
    
    const auto& showCache = showIt->second;
    
    for (const auto& seatId : seatIds) {
        auto seatIt = showCache.find(seatId);
        if (seatIt == showCache.end()) {
            Logger::getInstance()->warning("Seat not found: " + seatId);
            return false;
        }
        
        if (seatIt->second != SeatStatus::AVAILABLE) {
            return false;
        }
    }
    
    return true;
}

int SeatManager::getAvailableSeatsCount(const std::shared_ptr<Show>& show) {
    std::shared_lock<std::shared_mutex> readLock(cacheMutex);
    
    auto showIt = seatStatusCache.find(show->getShowId());
    if (showIt == seatStatusCache.end()) {
        readLock.unlock();
        initializeShowSeats(show);
        return getAvailableSeatsCount(show);
    }
    
    int count = 0;
    for (const auto& [seatId, status] : showIt->second) {
        if (status == SeatStatus::AVAILABLE) {
            count++;
        }
    }
    
    return count;
}

std::vector<std::vector<std::string>> SeatManager::getSeatLayout(const std::shared_ptr<Show>& show) {
    std::vector<std::vector<std::string>> layout;
    std::unordered_map<std::string, std::vector<std::string>> rows;
    
    auto seats = show->getAllSeats();
    
    // Group seats by row
    for (const auto& seat : seats) {
        std::string row = seat->getRow();
        std::string seatInfo = seat->getSeatId() + ":" + 
                               std::to_string(static_cast<int>(seat->getStatus()));
        rows[row].push_back(seatInfo);
    }
    
    // Convert to 2D vector
    for (auto& [row, rowSeats] : rows) {
        layout.push_back(rowSeats);
    }
    
    return layout;
}

bool SeatManager::lockSeats(const std::shared_ptr<Show>& show, 
                             const std::vector<std::string>& seatIds) {
    bool allLocked = true;
    std::vector<std::string> lockedSeats;
    
    // First try to lock all seats
    for (const auto& seatId : seatIds) {
        auto seat = show->getSeat(seatId);
        if (seat && seat->lock()) {
            lockedSeats.push_back(seatId);
        } else {
            allLocked = false;
            break;
        }
    }
    
    // Update cache
    if (allLocked) {
        std::unique_lock<std::shared_mutex> writeLock(cacheMutex);
        auto& showCache = seatStatusCache[show->getShowId()];
        for (const auto& seatId : seatIds) {
            showCache[seatId] = SeatStatus::LOCKED;
        }
        Logger::getInstance()->debug("Locked " + std::to_string(seatIds.size()) + " seats for show: " + show->getShowId());
        return true;
    } else {
        // Rollback
        for (const auto& seatId : lockedSeats) {
            auto seat = show->getSeat(seatId);
            if (seat) {
                seat->release();
            }
        }
        Logger::getInstance()->warning("Failed to lock all requested seats");
        return false;
    }
}

bool SeatManager::bookSeats(const std::shared_ptr<Show>& show, 
                             const std::vector<std::string>& seatIds) {
    bool allBooked = true;
    
    for (const auto& seatId : seatIds) {
        auto seat = show->getSeat(seatId);
        if (seat) {
            // Can only book if currently locked
            if (seat->getStatus() == SeatStatus::LOCKED) {
                if (!seat->book()) {
                    allBooked = false;
                }
            } else {
                allBooked = false;
            }
        } else {
            allBooked = false;
        }
        
        if (!allBooked) break;
    }
    
    if (allBooked) {
        std::unique_lock<std::shared_mutex> writeLock(cacheMutex);
        auto& showCache = seatStatusCache[show->getShowId()];
        for (const auto& seatId : seatIds) {
            showCache[seatId] = SeatStatus::BOOKED;
        }
        Logger::getInstance()->info("Booked " + std::to_string(seatIds.size()) + " seats for show: " + show->getShowId());
    }
    
    return allBooked;
}

void SeatManager::releaseSeats(const std::shared_ptr<Show>& show, 
                                const std::vector<std::string>& seatIds) {
    for (const auto& seatId : seatIds) {
        auto seat = show->getSeat(seatId);
        if (seat) {
            seat->release();
        }
    }
    
    std::unique_lock<std::shared_mutex> writeLock(cacheMutex);
    auto& showCache = seatStatusCache[show->getShowId()];
    for (const auto& seatId : seatIds) {
        showCache[seatId] = SeatStatus::AVAILABLE;
    }
    
    Logger::getInstance()->debug("Released " + std::to_string(seatIds.size()) + " seats for show: " + show->getShowId());
}

std::unordered_map<std::string, double> SeatManager::getSeatPrices(const std::shared_ptr<Show>& show) {
    std::unordered_map<std::string, double> prices;
    auto seats = show->getAllSeats();
    
    for (const auto& seat : seats) {
        prices[seat->getSeatId()] = seat->getPrice();
    }
    
    return prices;
}

std::vector<std::string> SeatManager::findBestAvailableSeats(const std::shared_ptr<Show>& show, 
                                                              int count, 
                                                              bool together) {
    std::vector<std::string> bestSeats;
    
    if (count <= 0) return bestSeats;
    
    auto seats = show->getAllSeats();
    std::vector<std::shared_ptr<Seat>> availableSeats;
    
    // Filter available seats
    for (const auto& seat : seats) {
        if (seat->isAvailable()) {
            availableSeats.push_back(seat);
        }
    }
    
    if (availableSeats.size() < static_cast<size_t>(count)) {
        return bestSeats; // Not enough seats
    }
    
    if (together) {
        // Find consecutive seats in same row
        std::unordered_map<std::string, std::vector<std::shared_ptr<Seat>>> seatsByRow;
        
        for (const auto& seat : availableSeats) {
            seatsByRow[seat->getRow()].push_back(seat);
        }
        
        // Sort seats in each row by number
        for (auto& [row, rowSeats] : seatsByRow) {
            std::sort(rowSeats.begin(), rowSeats.end(), 
                [](const auto& a, const auto& b) {
                    return a->getNumber() < b->getNumber();
                });
            
            // Find consecutive block
            for (size_t i = 0; i <= rowSeats.size() - count; i++) {
                bool consecutive = true;
                for (int j = 1; j < count; j++) {
                    if (rowSeats[i + j]->getNumber() != rowSeats[i]->getNumber() + j) {
                        consecutive = false;
                        break;
                    }
                }
                
                if (consecutive) {
                    for (int j = 0; j < count; j++) {
                        bestSeats.push_back(rowSeats[i + j]->getSeatId());
                    }
                    return bestSeats;
                }
            }
        }
        
        // If no consecutive seats found, just take any available
        together = false;
    }
    
    if (!together) {
        // Take any available seats (prefer center seats)
        std::sort(availableSeats.begin(), availableSeats.end(),
            [](const auto& a, const auto& b) {
                // Prioritize center seats (row A-E, numbers 5-8)
                int aScore = (a->getRow()[0] - 'A') * 100 + abs(a->getNumber() - 8);
                int bScore = (b->getRow()[0] - 'A') * 100 + abs(b->getNumber() - 8);
                return aScore < bScore;
            });
        
        for (int i = 0; i < count && i < static_cast<int>(availableSeats.size()); i++) {
            bestSeats.push_back(availableSeats[i]->getSeatId());
        }
    }
    
    return bestSeats;
}

void SeatManager::clearShowCache(const std::string& showId) {
    std::unique_lock<std::shared_mutex> writeLock(cacheMutex);
    seatStatusCache.erase(showId);
    Logger::getInstance()->debug("Cleared seat cache for show: " + showId);
}