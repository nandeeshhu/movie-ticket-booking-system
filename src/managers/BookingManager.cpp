#include "managers/BookingManager.h"
#include "utils/Logger.h"
#include "utils/IdGenerator.h"
#include "utils/TimeUtils.h"
#include <sstream>
#include <iomanip>
#include <algorithm>

BookingManager* BookingManager::instance = nullptr;
std::mutex BookingManager::instanceMutex;

BookingManager* BookingManager::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new BookingManager();
    }
    return instance;
}

double BookingManager::calculateFinalPrice(double basePrice, int seatCount, 
                                           const std::shared_ptr<User>& user) {
    double subtotal = basePrice * seatCount;
    
    // Apply taxes (18% GST)
    double tax = subtotal * 0.18;
    
    // Apply convenience fee
    double convenienceFee = 20.0 * seatCount;
    
    // Check for first booking discount (10% off for new users)
    if (user->getBookingHistory().empty()) {
        subtotal = subtotal * 0.9; // 10% discount
        Logger::getInstance()->debug("Applied first booking discount for user: " + user->getUserId());
    }
    
    return subtotal + tax + convenienceFee;
}

std::shared_ptr<Booking> BookingManager::createBooking(
    const std::shared_ptr<User>& user,
    const std::shared_ptr<Show>& show,
    const std::vector<std::shared_ptr<Seat>>& seats) {
    
    if (seats.empty()) {
        Logger::getInstance()->warning("Attempted to create booking with no seats");
        return nullptr;
    }
    
    // Check if user already has active booking for this show
    if (hasActiveBooking(user->getUserId(), show->getShowId())) {
        Logger::getInstance()->warning("User already has active booking for this show");
        return nullptr;
    }
    
    // Calculate final price
    double totalAmount = calculateFinalPrice(show->getBasePrice(), seats.size(), user);
    
    // Create booking
    auto booking = std::make_shared<Booking>(user, show, seats);
    
    // Store booking
    {
        std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
        bookings[booking->getBookingId()] = booking;
        userBookings[user->getUserId()].push_back(booking->getBookingId());
        showBookings[show->getShowId()].push_back(booking->getBookingId());
    }
    
    Logger::getInstance()->info("Created booking " + booking->getBookingId() + 
                                " for user " + user->getUserId());
    
    return booking;
}

bool BookingManager::processPayment(const std::string& bookingId, const std::string& paymentMethod) {
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    
    auto it = bookings.find(bookingId);
    if (it == bookings.end()) {
        Logger::getInstance()->warning("Payment failed: Booking not found - " + bookingId);
        return false;
    }
    
    auto booking = it->second;
    
    // Check if booking is expired
    if (booking->isExpired()) {
        Logger::getInstance()->warning("Payment failed: Booking expired - " + bookingId);
        return false;
    }
    
    // Simulate payment processing
    Logger::getInstance()->info("Processing payment for booking " + bookingId + 
                                " via " + paymentMethod);
    
    // Random success/failure for simulation (90% success rate)
    bool paymentSuccess = (rand() % 100) < 90;
    
    if (paymentSuccess) {
        if (booking->confirm()) {
            Logger::getInstance()->logBooking(bookingId, "PAYMENT_SUCCESS");
            return true;
        }
    } else {
        Logger::getInstance()->warning("Payment failed for booking " + bookingId);
    }
    
    return false;
}

bool BookingManager::cancelBooking(const std::string& bookingId, const std::string& reason) {
    std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
    
    auto it = bookings.find(bookingId);
    if (it == bookings.end()) {
        return false;
    }
    
    auto booking = it->second;
    
    // Check if cancellation is allowed (only pending or confirmed bookings)
    if (booking->getStatus() != BookingStatus::PENDING && 
        booking->getStatus() != BookingStatus::CONFIRMED) {
        Logger::getInstance()->warning("Cannot cancel booking " + bookingId + 
                                       " - invalid status");
        return false;
    }
    
    if (booking->cancel()) {
        Logger::getInstance()->logBooking(bookingId, "CANCELLED - " + reason);
        return true;
    }
    
    return false;
}

std::shared_ptr<Booking> BookingManager::getBooking(const std::string& bookingId) {
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    
    auto it = bookings.find(bookingId);
    if (it != bookings.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Booking>> BookingManager::getUserBookings(
    const std::string& userId, int limit) {
    
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    std::vector<std::shared_ptr<Booking>> result;
    
    auto it = userBookings.find(userId);
    if (it != userBookings.end()) {
        // Get most recent bookings first
        auto& bookingIds = it->second;
        int count = 0;
        
        for (auto rit = bookingIds.rbegin(); rit != bookingIds.rend() && count < limit; ++rit) {
            auto bookingIt = bookings.find(*rit);
            if (bookingIt != bookings.end()) {
                result.push_back(bookingIt->second);
                count++;
            }
        }
    }
    
    return result;
}

std::vector<std::shared_ptr<Booking>> BookingManager::getShowBookings(const std::string& showId) {
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    std::vector<std::shared_ptr<Booking>> result;
    
    auto it = showBookings.find(showId);
    if (it != showBookings.end()) {
        for (const auto& bookingId : it->second) {
            auto bookingIt = bookings.find(bookingId);
            if (bookingIt != bookings.end()) {
                result.push_back(bookingIt->second);
            }
        }
    }
    
    return result;
}

bool BookingManager::applyDiscount(const std::string& bookingId, const std::string& couponCode) {
    std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
    
    auto it = bookings.find(bookingId);
    if (it == bookings.end()) {
        return false;
    }
    
    auto booking = it->second;
    
    // Check if discount can be applied
    if (booking->getStatus() != BookingStatus::PENDING) {
        Logger::getInstance()->warning("Cannot apply discount to non-pending booking");
        return false;
    }
    
    // Simulate coupon validation
    if (couponCode == "FIRST10" || couponCode == "WELCOME20") {
        // In a real system, you'd recalculate the price
        Logger::getInstance()->info("Applied coupon " + couponCode + " to booking " + bookingId);
        return true;
    }
    
    Logger::getInstance()->warning("Invalid coupon code: " + couponCode);
    return false;
}

bool BookingManager::sendConfirmation(const std::string& bookingId,
                                       const std::function<void(const std::string&)>& sendCallback) {
    auto booking = getBooking(bookingId);
    if (!booking) {
        return false;
    }
    
    // Generate confirmation message
    std::ostringstream message;
    message << "Booking Confirmed!\n"
            << "Booking ID: " << booking->getBookingId() << "\n"
            << "Movie: " << booking->getShow()->getMovie()->getTitle() << "\n"
            << "Time: " << booking->getShow()->getFormattedTime() << "\n"
            << "Seats: ";
    
    for (const auto& seat : booking->getSeats()) {
        message << seat->getRow() << seat->getNumber() << " ";
    }
    
    // Send via callback
    sendCallback(message.str());
    
    Logger::getInstance()->info("Sent confirmation for booking " + bookingId);
    return true;
}

std::string BookingManager::generateBookingReport(const std::string& bookingId) {
    auto booking = getBooking(bookingId);
    if (!booking) {
        return "Booking not found";
    }
    
    std::ostringstream report;
    report << "\n" << std::string(50, '=') << "\n";
    report << "BOOKING REPORT\n";
    report << std::string(50, '=') << "\n\n";
    
    report << "Booking ID: " << booking->getBookingId() << "\n";
    report << "Status: " << static_cast<int>(booking->getStatus()) << "\n";
    report << "User: " << booking->getUser()->getName() << "\n";
    report << "Email: " << booking->getUser()->getEmail() << "\n\n";
    
    report << "Show Details:\n";
    report << "  Movie: " << booking->getShow()->getMovie()->getTitle() << "\n";
    report << "  Language: " << booking->getShow()->getMovie()->getLanguage() << "\n";
    report << "  Date & Time: " << booking->getShow()->getFormattedTime() << "\n";
    report << "  Screen: " << booking->getShow()->getScreen()->getScreenName() << "\n\n";
    
    report << "Seats Booked:\n";
    for (const auto& seat : booking->getSeats()) {
        report << "  " << seat->getRow() << seat->getNumber() 
               << " (₹" << std::fixed << std::setprecision(2) << seat->getPrice() << ")\n";
    }
    
    report << "\nTotal Amount: ₹" << std::fixed << std::setprecision(2) 
           << booking->getTotalAmount() << "\n";
    
    report << "Booking Time: " << TimeUtils::toString(booking->getBookingTime()) << "\n";
    
    return report.str();
}

int BookingManager::cancelShowBookings(const std::string& showId, const std::string& reason) {
    std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
    
    int cancelledCount = 0;
    
    auto it = showBookings.find(showId);
    if (it != showBookings.end()) {
        auto bookingIds = it->second; // Copy because we'll modify the original
        
        for (const auto& bookingId : bookingIds) {
            auto bookingIt = bookings.find(bookingId);
            if (bookingIt != bookings.end()) {
                if (bookingIt->second->cancel()) {
                    cancelledCount++;
                    Logger::getInstance()->logBooking(bookingId, 
                        "CANCELLED (Show Cancelled) - " + reason);
                }
            }
        }
        
        // Clear show bookings
        showBookings.erase(it);
    }
    
    Logger::getInstance()->info("Cancelled " + std::to_string(cancelledCount) + 
                                " bookings for show " + showId);
    
    return cancelledCount;
}

bool BookingManager::hasActiveBooking(const std::string& userId, const std::string& showId) {
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    
    auto it = userBookings.find(userId);
    if (it == userBookings.end()) {
        return false;
    }
    
    for (const auto& bookingId : it->second) {
        auto bookingIt = bookings.find(bookingId);
        if (bookingIt != bookings.end()) {
            auto booking = bookingIt->second;
            if (booking->getShow()->getShowId() == showId &&
                (booking->getStatus() == BookingStatus::PENDING ||
                 booking->getStatus() == BookingStatus::CONFIRMED)) {
                return true;
            }
        }
    }
    
    return false;
}