#include "models/Screen.h"
#include <sstream>
#include <iomanip>

Screen::Screen(const std::string& screenName) 
    : screenName(screenName)
    , totalSeats(0) {
    std::ostringstream oss;
    oss << "SCR_" << std::to_string(rand() % 10000);
    screenId = oss.str();
}

void Screen::addSeats(int rows, int cols, SeatType type, double price) {
    char rowChar = 'A';
    for (int i = 0; i < rows; i++) {
        for (int j = 1; j <= cols; j++) {
            std::string rowStr(1, rowChar + i);
            auto seat = std::make_shared<Seat>(rowStr, j, type, price);
            addSeat(seat);
        }
    }
}

void Screen::addSeat(const std::shared_ptr<Seat>& seat) {
    seats.push_back(seat);
    seatMap[seat->getSeatId()] = seat;
    totalSeats++;
}

std::string Screen::getScreenId() const {
    return screenId;
}

std::string Screen::getScreenName() const {
    return screenName;
}

int Screen::getTotalSeats() const {
    return totalSeats;
}

std::shared_ptr<Seat> Screen::getSeat(const std::string& seatId) {
    auto it = seatMap.find(seatId);
    if (it != seatMap.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<Seat>> Screen::getAllSeats() const {
    return seats;
}

std::vector<std::shared_ptr<Seat>> Screen::getAvailableSeats() const {
    std::vector<std::shared_ptr<Seat>> available;
    for (const auto& seat : seats) {
        if (seat->isAvailable()) {
            available.push_back(seat);
        }
    }
    return available;
}

void Screen::displaySeatLayout() const {
    std::cout << "\n=== Seat Layout for " << screenName << " ===\n";
    std::cout << "    ";
    for (int i = 1; i <= 10; i++) {
        std::cout << std::setw(3) << i;
    }
    std::cout << "\n";
    
    char currentRow = 'A';
    int seatCount = 0;
    
    for (const auto& seat : seats) {
        if (seat->getRow()[0] != currentRow) {
            currentRow = seat->getRow()[0];
            std::cout << "\n";
        }
        
        if (seat->getNumber() == 1) {
            std::cout << currentRow << "   ";
        }
        
        SeatStatus status = seat->getStatus();
        if (status == SeatStatus::AVAILABLE) {
            std::cout << " ✓ ";
        } else if (status == SeatStatus::LOCKED) {
            std::cout << " ⏳ ";
        } else {
            std::cout << " ✗ ";
        }
    }
    std::cout << "\n\n✓ Available  ⏳ Locked  ✗ Booked\n";
}