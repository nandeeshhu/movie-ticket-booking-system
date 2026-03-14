#include "services/BookingService.h"
#include "utils/Logger.h"
#include "utils/IdGenerator.h"
#include <algorithm>

BookingService* BookingService::instance = nullptr;
std::mutex BookingService::instanceMutex;

BookingService* BookingService::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new BookingService();
    }
    return instance;
}

std::shared_ptr<Booking> BookingService::createBooking(
    const std::shared_ptr<User>& user,
    const std::shared_ptr<Show>& show,
    const std::vector<std::string>& seatIds) {
    
    auto* logger = Logger::getInstance();
    auto* lockService = SeatLockService::getInstance();
    
    logger->info("Creating booking for user " + user->getUserId() + 
                 " with " + std::to_string(seatIds.size()) + " seats");
    
    // First, try to lock the seats
    if (!lockService->lockSeats(show->getShowId(), user->getUserId(), seatIds)) {
        logger->warning("Failed to lock seats for booking");
        return nullptr;
    }
    
    // Get the actual seat objects
    std::vector<std::shared_ptr<Seat>> seats;
    for (const auto& seatId : seatIds) {
        auto seat = show->getSeat(seatId);
        if (seat) {
            seats.push_back(seat);
        } else {
            logger->error("Seat " + seatId + " not found");
            // Release locks if any seat not found
            lockService->releaseLocks(show->getShowId(), user->getUserId());
            return nullptr;
        }
    }
    
    // Create booking object
    auto booking = std::make_shared<Booking>(user, show, seats);
    
    // Store booking
    {
        std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
        bookings[booking->getBookingId()] = booking;
    }
    
    logger->logBooking(booking->getBookingId(), "CREATED");
    
    return booking;
}

bool BookingService::confirmBooking(const std::string& bookingId) {
    auto* logger = Logger::getInstance();
    auto* lockService = SeatLockService::getInstance();
    
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    auto it = bookings.find(bookingId);
    
    if (it == bookings.end()) {
        logger->warning("Booking " + bookingId + " not found for confirmation");
        return false;
    }
    
    auto booking = it->second;
    
    // Check if booking is expired
    if (booking->isExpired()) {
        logger->warning("Booking " + bookingId + " expired");
        booking->cancel();
        lockService->releaseLocks(booking->getShow()->getShowId(), 
                                  booking->getUser()->getUserId());
        return false;
    }
    
    // Confirm the booking
    if (booking->confirm()) {
        logger->logBooking(bookingId, "CONFIRMED");
        
        // Release locks after successful booking
        lockService->releaseLocks(booking->getShow()->getShowId(),
                                  booking->getUser()->getUserId());
        
        return true;
    }
    
    logger->warning("Failed to confirm booking " + bookingId);
    return false;
}

bool BookingService::cancelBooking(const std::string& bookingId) {
    auto* logger = Logger::getInstance();
    auto* lockService = SeatLockService::getInstance();
    
    std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
    auto it = bookings.find(bookingId);
    
    if (it == bookings.end()) {
        return false;
    }
    
    auto booking = it->second;
    
    if (booking->cancel()) {
        logger->logBooking(bookingId, "CANCELLED");
        
        // Release locks
        lockService->releaseLocks(booking->getShow()->getShowId(),
                                  booking->getUser()->getUserId());
        
        return true;
    }
    
    return false;
}

std::shared_ptr<Booking> BookingService::getBooking(const std::string& bookingId) {
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    auto it = bookings.find(bookingId);
    
    if (it != bookings.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Booking>> BookingService::getUserBookings(
    const std::string& userId) {
    
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    std::vector<std::shared_ptr<Booking>> userBookings;
    
    for (const auto& [id, booking] : bookings) {
        if (booking->getUser()->getUserId() == userId) {
            userBookings.push_back(booking);
        }
    }
    
    return userBookings;
}

void BookingService::processExpiredBookings() {
    std::unique_lock<std::shared_mutex> writeLock(bookingsMutex);
    auto* lockService = SeatLockService::getInstance();
    auto* logger = Logger::getInstance();
    
    int expiredCount = 0;
    
    for (auto it = bookings.begin(); it != bookings.end();) {
        auto booking = it->second;
        
        if (booking->isPaymentPending() && booking->isExpired()) {
            logger->logBooking(it->first, "EXPIRED - AUTO CANCELLED");
            booking->cancel();
            
            lockService->releaseLocks(booking->getShow()->getShowId(),
                                      booking->getUser()->getUserId());
            
            expiredCount++;
            it = bookings.erase(it);
        } else {
            ++it;
        }
    }
    
    if (expiredCount > 0) {
        logger->info("Processed " + std::to_string(expiredCount) + " expired bookings");
    }
}

bool BookingService::bookingExists(const std::string& bookingId) {
    std::shared_lock<std::shared_mutex> readLock(bookingsMutex);
    return bookings.find(bookingId) != bookings.end();
}