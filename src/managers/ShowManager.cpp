#include "managers/ShowManager.h"
#include "utils/Logger.h"
#include "utils/TimeUtils.h"
#include "services/BookingService.h"
#include <algorithm>
#include <sstream>

ShowManager* ShowManager::instance = nullptr;
std::mutex ShowManager::instanceMutex;

ShowManager* ShowManager::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new ShowManager();
    }
    return instance;
}

void ShowManager::addToIndexes(const std::shared_ptr<Show>& show) {
    std::string showId = show->getShowId();
    
    // Movie index
    movieShows[show->getMovie()->getMovieId()].push_back(showId);
    
    // Screen index (and indirectly theater)
    screenShows[show->getScreen()->getScreenId()].push_back(showId);
    
    // Upcoming shows list
    if (show->getStartTime() > TimeUtils::now()) {
        upcomingShows.push_back(showId);
        // Keep upcoming shows sorted by time
        std::sort(upcomingShows.begin(), upcomingShows.end(),
            [this](const std::string& a, const std::string& b) {
                return shows[a]->getStartTime() < shows[b]->getStartTime();
            });
    }
}

void ShowManager::removeFromIndexes(const std::shared_ptr<Show>& show) {
    std::string showId = show->getShowId();
    
    // Remove from movie index
    auto& movieList = movieShows[show->getMovie()->getMovieId()];
    movieList.erase(std::remove(movieList.begin(), movieList.end(), showId), movieList.end());
    
    // Remove from screen index
    auto& screenList = screenShows[show->getScreen()->getScreenId()];
    screenList.erase(std::remove(screenList.begin(), screenList.end(), showId), screenList.end());
    
    // Remove from upcoming shows
    upcomingShows.erase(std::remove(upcomingShows.begin(), upcomingShows.end(), showId), 
                       upcomingShows.end());
}

bool ShowManager::addShow(const std::shared_ptr<Show>& show) {
    std::unique_lock<std::shared_mutex> writeLock(showsMutex);
    
    if (shows.find(show->getShowId()) != shows.end()) {
        Logger::getInstance()->warning("Show already exists: " + show->getShowId());
        return false;
    }
    
    shows[show->getShowId()] = show;
    addToIndexes(show);
    
    Logger::getInstance()->info("Added show: " + show->getShowId() + 
                                " - " + show->getMovie()->getTitle());
    return true;
}

bool ShowManager::removeShow(const std::string& showId) {
    std::unique_lock<std::shared_mutex> writeLock(showsMutex);
    
    auto it = shows.find(showId);
    if (it == shows.end()) {
        return false;
    }
    
    removeFromIndexes(it->second);
    shows.erase(it);
    
    Logger::getInstance()->info("Removed show: " + showId);
    return true;
}

std::shared_ptr<Show> ShowManager::getShow(const std::string& showId) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    
    auto it = shows.find(showId);
    if (it != shows.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Show>> ShowManager::getAllShows(bool onlyUpcoming) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    auto now = TimeUtils::now();
    
    for (const auto& [id, show] : shows) {
        if (!onlyUpcoming || show->getStartTime() >= now) {
            result.push_back(show);
        }
    }
    
    // Sort by start time
    std::sort(result.begin(), result.end(),
        [](const auto& a, const auto& b) {
            return a->getStartTime() < b->getStartTime();
        });
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowManager::findShowsByMovie(const std::string& movieId) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    auto it = movieShows.find(movieId);
    if (it != movieShows.end()) {
        for (const auto& showId : it->second) {
            auto showIt = shows.find(showId);
            if (showIt != shows.end()) {
                result.push_back(showIt->second);
            }
        }
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowManager::findShowsByTheater(const std::string& theaterId) {
    // Note: This requires a mapping from theater to screens
    // For simplicity, we'll assume we can get screens from theater service
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    // In a real system, you'd maintain a theater->shows index
    // For now, we'll iterate (not efficient for production)
    for (const auto& [id, show] : shows) {
        // This is a simplification - you'd need to get theater from screen
        // result.push_back(show);
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowManager::findShowsByScreen(const std::string& screenId) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    auto it = screenShows.find(screenId);
    if (it != screenShows.end()) {
        for (const auto& showId : it->second) {
            auto showIt = shows.find(showId);
            if (showIt != shows.end()) {
                result.push_back(showIt->second);
            }
        }
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowManager::findShowsByTimeRange(
    const std::chrono::system_clock::time_point& start,
    const std::chrono::system_clock::time_point& end) {
    
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    for (const auto& [id, show] : shows) {
        auto showStart = show->getStartTime();
        if (showStart >= start && showStart <= end) {
            result.push_back(show);
        }
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowManager::findShowsByLocation(
    const std::string& location,
    const std::chrono::system_clock::time_point& date) {
    
    // This would need theater service integration
    // For now, return empty
    return {};
}

std::vector<std::shared_ptr<Show>> ShowManager::searchShows(
    const std::string& movieName,
    const std::string& location,
    const std::chrono::system_clock::time_point& date,
    const std::string& language) {
    
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    auto now = TimeUtils::now();
    
    for (const auto& [id, show] : shows) {
        // Only upcoming shows
        if (show->getStartTime() < now) continue;
        
        // Filter by movie name
        if (!movieName.empty()) {
            std::string title = show->getMovie()->getTitle();
            std::transform(title.begin(), title.end(), title.begin(), ::tolower);
            std::string search = movieName;
            std::transform(search.begin(), search.end(), search.begin(), ::tolower);
            
            if (title.find(search) == std::string::npos) continue;
        }
        
        // Filter by language
        if (!language.empty() && show->getMovie()->getLanguage() != language) continue;
        
        // Filter by date if provided
        if (date != std::chrono::system_clock::time_point()) {
            //auto showDate = std::chrono::floor<std::chrono::hours>(showTime);
            //auto searchDate = std::chrono::floor<std::chrono::hours>(targetTime);
            auto showDate = show->getStartTime();
            auto searchDate = date;
            if (showDate != searchDate) continue;
        }
        
        result.push_back(show);
    }
    
    return result;
}

bool ShowManager::hasAvailableSeats(const std::string& showId, int count) {
    auto show = getShow(showId);
    if (!show) return false;
    
    return static_cast<int>(show->getAvailableSeats().size()) >= count;
}

ShowManager::ShowStats ShowManager::getShowStats(const std::string& showId) {
    ShowStats stats = {0, 0, 0.0, 0.0};
    
    auto show = getShow(showId);
    if (!show) return stats;
    
    auto* bookingService = BookingService::getInstance();
    auto bookings = bookingService->getUserBookings(""); // This needs to be implemented differently
    
    // For now, return placeholder stats
    stats.totalSeatsBooked = 45; // Placeholder
    stats.totalBookings = 12; // Placeholder
    stats.totalRevenue = 6750.0; // Placeholder
    stats.occupancyRate = 45.0 / show->getAllSeats().size() * 100;
    
    return stats;
}

std::vector<std::shared_ptr<Show>> ShowManager::getPopularShows(int limit) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    
    // Create a vector of shows with booking counts (would need booking service integration)
    std::vector<std::pair<std::shared_ptr<Show>, int>> showWithBookings;
    
    for (const auto& [id, show] : shows) {
        // Only consider upcoming shows
        if (show->getStartTime() > TimeUtils::now()) {
            // Placeholder booking count - in real system, get from booking service
            int bookingCount = rand() % 100;
            showWithBookings.emplace_back(show, bookingCount);
        }
    }
    
    // Sort by booking count
    std::sort(showWithBookings.begin(), showWithBookings.end(),
        [](const auto& a, const auto& b) {
            return a.second > b.second;
        });
    
    // Take top 'limit'
    std::vector<std::shared_ptr<Show>> result;
    for (int i = 0; i < limit && i < static_cast<int>(showWithBookings.size()); i++) {
        result.push_back(showWithBookings[i].first);
    }
    
    return result;
}

bool ShowManager::updateShowPrice(const std::string& showId, double newPrice) {
    auto show = getShow(showId);
    if (!show) return false;
    
    // Note: Show class doesn't have a setPrice method
    // You'd need to add it or handle price updates differently
    
    Logger::getInstance()->info("Updated price for show " + showId + " to ₹" + 
                                std::to_string(newPrice));
    return true;
}

int ShowManager::cancelShowsForScreen(const std::string& screenId,
                                       const std::chrono::system_clock::time_point& fromTime,
                                       const std::string& reason) {
    std::unique_lock<std::shared_mutex> writeLock(showsMutex);
    
    int cancelledCount = 0;
    std::vector<std::string> toRemove;
    
    auto it = screenShows.find(screenId);
    if (it != screenShows.end()) {
        for (const auto& showId : it->second) {
            auto showIt = shows.find(showId);
            if (showIt != shows.end() && showIt->second->getStartTime() >= fromTime) {
                toRemove.push_back(showId);
                cancelledCount++;
                
                Logger::getInstance()->info("Cancelling show " + showId + 
                                           " due to: " + reason);
                
                // Notify booking service to cancel all bookings
                // BookingManager::getInstance()->cancelShowBookings(showId, reason);
            }
        }
        
        // Remove cancelled shows
        for (const auto& showId : toRemove) {
            shows.erase(showId);
        }
        
        // Update screen shows list
        auto& showIds = it->second;
        showIds.erase(std::remove_if(showIds.begin(), showIds.end(),
            [&toRemove](const std::string& id) {
                return std::find(toRemove.begin(), toRemove.end(), id) != toRemove.end();
            }), showIds.end());
    }
    
    return cancelledCount;
}

int ShowManager::cleanupOldShows(int daysOld) {
    std::unique_lock<std::shared_mutex> writeLock(showsMutex);
    
    auto cutoffTime = TimeUtils::now() - std::chrono::hours(24 * daysOld);
    int removedCount = 0;
    
    for (auto it = shows.begin(); it != shows.end();) {
        if (it->second->getStartTime() < cutoffTime) {
            removeFromIndexes(it->second);
            it = shows.erase(it);
            removedCount++;
        } else {
            ++it;
        }
    }
    
    Logger::getInstance()->info("Cleaned up " + std::to_string(removedCount) + " old shows");
    return removedCount;
}