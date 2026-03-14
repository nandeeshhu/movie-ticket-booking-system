#include "models/Booking.h"
#include <sstream>
#include <iomanip>

Booking::Booking(const std::shared_ptr<User>& user, 
                 const std::shared_ptr<Show>& show,
                 const std::vector<std::shared_ptr<Seat>>& seats)
    : user(user)
    , show(show)
    , seats(seats)
    , status(BookingStatus::PENDING)
    , bookingTime(std::chrono::system_clock::now()) {
    
    // Calculate total amount
    totalAmount = 0.0;
    for (const auto& seat : seats) {
        totalAmount += seat->getPrice();
    }
    
    // Set payment deadline to 2 minutes from booking time
    paymentDeadline = bookingTime + std::chrono::minutes(2);
    
    // Generate booking ID
    std::ostringstream oss;
    auto now = std::chrono::system_clock::to_time_t(bookingTime);
    oss << "BKG_" << user->getUserId().substr(4, 3) << "_" 
        << std::put_time(std::localtime(&now), "%H%M%S");
    bookingId = oss.str();
}

std::string Booking::getBookingId() const {
    return bookingId;
}

std::shared_ptr<User> Booking::getUser() const {
    return user;
}

std::shared_ptr<Show> Booking::getShow() const {
    return show;
}

std::vector<std::shared_ptr<Seat>> Booking::getSeats() const {
    return seats;
}

BookingStatus Booking::getStatus() const {
    return status;
}

double Booking::getTotalAmount() const {
    return totalAmount;
}

std::chrono::system_clock::time_point Booking::getBookingTime() const {
    return bookingTime;
}

bool Booking::confirm() {
    if (status == BookingStatus::PENDING && !isExpired()) {
        bool allBooked = true;
        for (const auto& seat : seats) {
            if (!seat->book()) {
                allBooked = false;
            }
        }
        
        if (allBooked) {
            status = BookingStatus::CONFIRMED;
            user->addBooking(bookingId);
            return true;
        } else {
            // Rollback
            for (const auto& seat : seats) {
                seat->release();
            }
            status = BookingStatus::FAILED;
        }
    }
    return false;
}

bool Booking::cancel() {
    if (status == BookingStatus::PENDING || status == BookingStatus::CONFIRMED) {
        for (const auto& seat : seats) {
            seat->release();
        }
        status = BookingStatus::CANCELLED;
        return true;
    }
    return false;
}

bool Booking::isPaymentPending() const {
    return status == BookingStatus::PENDING;
}

bool Booking::isExpired() const {
    return std::chrono::system_clock::now() > paymentDeadline;
}

std::string Booking::toString() const {
    std::ostringstream oss;
    oss << "Booking ID: " << bookingId << "\n";
    oss << "Status: " << static_cast<int>(status) << "\n";
    oss << "Show: " << show->getMovie()->getTitle() << "\n";
    oss << "Time: " << show->getFormattedTime() << "\n";
    oss << "Seats: ";
    for (const auto& seat : seats) {
        oss << seat->getRow() << seat->getNumber() << " ";
    }
    oss << "\n";
    oss << "Total: ₹" << std::fixed << std::setprecision(2) << totalAmount;
    return oss.str();
}

void Booking::printTicket() const {
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "🎬 MOVIE TICKET\n";
    std::cout << std::string(50, '=') << "\n\n";
    std::cout << "Booking ID: " << bookingId << "\n";
    std::cout << "Movie: " << show->getMovie()->getTitle() << "\n";
    std::cout << "Language: " << show->getMovie()->getLanguage() << "\n";
    std::cout << "Date & Time: " << show->getFormattedTime() << "\n";
    std::cout << "Screen: " << show->getScreen()->getScreenName() << "\n\n";
    
    std::cout << "Seats: ";
    for (const auto& seat : seats) {
        std::cout << seat->getRow() << seat->getNumber() << " ";
    }
    std::cout << "\n\n";
    
    std::cout << "Total Amount: ₹" << std::fixed << std::setprecision(2) << totalAmount << "\n";
    std::cout << "Status: " << (status == BookingStatus::CONFIRMED ? "CONFIRMED" : "PENDING") << "\n";
    std::cout << std::string(50, '=') << "\n\n";
}