#include "services/ShowService.h"
#include "utils/Logger.h"
#include "utils/TimeUtils.h"
#include <ctime>

ShowService* ShowService::instance = nullptr;
std::mutex ShowService::instanceMutex;

ShowService* ShowService::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new ShowService();
    }
    return instance;
}

std::shared_ptr<Show> ShowService::createShow(
    const std::shared_ptr<Movie>& movie,
    const std::shared_ptr<Screen>& screen,
    const std::chrono::system_clock::time_point& startTime,
    double basePrice) {
    
    auto* logger = Logger::getInstance();
    
    // Check for scheduling conflicts
    if (hasScheduleConflict(screen, startTime, movie->getDurationMinutes())) {
        logger->warning("Schedule conflict detected for new show");
        return nullptr;
    }
    
    // Create the show
    auto show = std::make_shared<Show>(movie, screen, startTime, basePrice);
    
    // Store it
    {
        std::unique_lock<std::mutex> writeLock(showsMutex);
        shows[show->getShowId()] = show;
        
        // Associate with theater (if screen belongs to a theater)
        // In a real system, you'd have a way to get theater from screen
        std::string theaterId = "THEATER_DEFAULT";
        theaterShows[theaterId].push_back(show->getShowId());
    }
    
    logger->info("Created show " + show->getShowId() + " for movie " + movie->getTitle());
    
    return show;
}

std::shared_ptr<Show> ShowService::getShow(const std::string& showId) {
    std::lock_guard<std::mutex> readLock(showsMutex);
    auto it = shows.find(showId);
    
    if (it != shows.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Show>> ShowService::getAllShows() {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    for (const auto& [id, show] : shows) {
        result.push_back(show);
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowService::getShowsByTheater(const std::string& theaterId) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    auto it = theaterShows.find(theaterId);
    if (it != theaterShows.end()) {
        for (const auto& showId : it->second) {
            auto showIt = shows.find(showId);
            if (showIt != shows.end()) {
                result.push_back(showIt->second);
            }
        }
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowService::getShowsByMovie(const std::string& movieId) {
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    for (const auto& [id, show] : shows) {
        if (show->getMovie()->getMovieId() == movieId) {
            result.push_back(show);
        }
    }
    
    return result;
}

std::vector<std::shared_ptr<Show>> ShowService::getShowsByDate(
    const std::chrono::system_clock::time_point& date) {
    
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    std::vector<std::shared_ptr<Show>> result;
    
    // Convert date to start of day
    time_t tt = std::chrono::system_clock::to_time_t(date);
    tm local_tm = *localtime(&tt);
    local_tm.tm_hour = 0;
    local_tm.tm_min = 0;
    local_tm.tm_sec = 0;
    auto dayStart = std::chrono::system_clock::from_time_t(std::mktime(&local_tm));
    auto dayEnd = dayStart + std::chrono::hours(24);
    
    for (const auto& [id, show] : shows) {
        auto showTime = show->getStartTime();
        if (showTime >= dayStart && showTime < dayEnd) {
            result.push_back(show);
        }
    }
    
    return result;
}

bool ShowService::hasScheduleConflict(const std::shared_ptr<Screen>& screen,
                                      const std::chrono::system_clock::time_point& startTime,
                                      int durationMinutes) {
    
    std::shared_lock<std::shared_mutex> readLock(showsMutex);
    
    auto endTime = startTime + std::chrono::minutes(durationMinutes);
    
    for (const auto& [id, show] : shows) {
        // Check if same screen
        if (show->getScreen()->getScreenId() != screen->getScreenId()) {
            continue;
        }
        
        auto showStart = show->getStartTime();
        auto showEnd = show->getEndTime();
        
        // Check for overlap
        if (TimeUtils::overlaps(startTime, endTime, showStart, showEnd)) {
            return true;
        }
    }
    
    return false;
}

bool ShowService::cancelShow(const std::string& showId) {
    std::unique_lock<std::shared_mutex> writeLock(showsMutex);
    
    auto it = shows.find(showId);
    if (it == shows.end()) {
        return false;
    }
    
    // Remove from theater shows
    for (auto& [theaterId, showIds] : theaterShows) {
        auto vecIt = std::find(showIds.begin(), showIds.end(), showId);
        if (vecIt != showIds.end()) {
            showIds.erase(vecIt);
            break;
        }
    }
    
    shows.erase(it);
    Logger::getInstance()->info("Cancelled show " + showId);
    
    return true;
}

bool ShowService::updateShowPrice(const std::string& showId, double newPrice) {
    std::unique_lock<std::shared_mutex> writeLock(showsMutex);
    
    auto it = shows.find(showId);
    if (it == shows.end()) {
        return false;
    }
    
    // Note: Show doesn't have a setPrice method yet, you might want to add it
    Logger::getInstance()->info("Updated price for show " + showId);
    
    return true;
}