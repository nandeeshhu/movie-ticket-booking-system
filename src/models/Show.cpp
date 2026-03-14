#include "models/Show.h"
#include <sstream>
#include <iomanip>
#include <ctime>

Show::Show(const std::shared_ptr<Movie>& movie, 
           const std::shared_ptr<Screen>& screen,
           const std::chrono::system_clock::time_point& startTime,
           double basePrice)
    : movie(movie)
    , screen(screen)
    , startTime(startTime)
    , basePrice(basePrice) {
    
    endTime = startTime + std::chrono::minutes(movie->getDurationMinutes());
    
    std::ostringstream oss;
    oss << "SHOW_" << movie->getTitle().substr(0, 3) << "_" 
        << screen->getScreenName() << "_" << std::to_string(rand() % 10000);
    showId = oss.str();
}

std::string Show::getShowId() const {
    return showId;
}

std::shared_ptr<Movie> Show::getMovie() const {
    return movie;
}

std::shared_ptr<Screen> Show::getScreen() const {
    return screen;
}

std::chrono::system_clock::time_point Show::getStartTime() const {
    return startTime;
}

std::chrono::system_clock::time_point Show::getEndTime() const {
    return endTime;
}

double Show::getBasePrice() const {
    return basePrice;
}

std::shared_ptr<Seat> Show::getSeat(const std::string& seatId) {
    return screen->getSeat(seatId);
}

std::vector<std::shared_ptr<Seat>> Show::getAllSeats() {
    return screen->getAllSeats();
}

std::vector<std::shared_ptr<Seat>> Show::getAvailableSeats() {
    return screen->getAvailableSeats();
}

std::string Show::getFormattedTime() const {
    auto time = std::chrono::system_clock::to_time_t(startTime);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M");
    return ss.str();
}

bool Show::isRunning() const {
    auto now = std::chrono::system_clock::now();
    return now >= startTime && now <= endTime;
}