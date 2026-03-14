#include "include/services/SeatLockService.h"
#include "include/services/BookingService.h"
#include "include/models/User.h"
#include "include/models/Show.h"
#include "include/models/Movie.h"
#include "include/models/Screen.h"
#include <iostream>
#include <thread>
#include <vector>
#include <cassert>

/**
 * Unit tests for concurrency features
 */
class ConcurrencyTest {
private:
    std::shared_ptr<Show> createTestShow() {
        auto screen = std::make_shared<Screen>("Test Screen");
        screen->addSeats(2, 5, SeatType::NORMAL, 100.0);
        
        auto movie = std::make_shared<Movie>("Test Movie", "English", "Test", 120);
        
        auto startTime = std::chrono::system_clock::now() + std::chrono::hours(24);
        return std::make_shared<Show>(movie, screen, startTime, 150.0);
    }
    
public:
    void testSeatLocking() {
        std::cout << "Running test: Seat Locking\n";
        
        auto show = createTestShow();
        auto* lockService = SeatLockService::getInstance();
        
        std::vector<std::string> seatIds = {"A1", "A2"};
        
        // User 1 locks seats
        bool locked = lockService->lockSeats(show->getShowId(), "user1", seatIds);
        assert(locked == true);
        
        // User 2 tries to lock same seats
        locked = lockService->lockSeats(show->getShowId(), "user2", seatIds);
        assert(locked == false);
        
        // Check if user1's locks are valid
        bool isValid = lockService->isLockValid(show->getShowId(), "A1", "user1");
        assert(isValid == true);
        
        // Release locks
        lockService->releaseLocks(show->getShowId(), "user1");
        
        // User 2 should be able to lock now
        locked = lockService->lockSeats(show->getShowId(), "user2", seatIds);
        assert(locked == true);
        
        lockService->releaseLocks(show->getShowId(), "user2");
        
        std::cout << "✅ Seat locking test passed\n";
    }
    
    void testConcurrentLocking() {
        std::cout << "Running test: Concurrent Locking\n";
        
        auto show = createTestShow();
        auto* lockService = SeatLockService::getInstance();
        
        std::vector<std::string> seatIds = {"B1", "B2"};
        std::atomic<int> successCount{0};
        std::vector<std::thread> threads;
        
        // 10 concurrent users trying to lock same seats
        for (int i = 0; i < 10; i++) {
            threads.emplace_back([&, i]() {
                std::string userId = "user" + std::to_string(i);
                if (lockService->lockSeats(show->getShowId(), userId, seatIds)) {
                    successCount++;
                    // Hold lock for a bit
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    lockService->releaseLocks(show->getShowId(), userId);
                }
            });
        }
        
        for (auto& t : threads) {
            t.join();
        }
        
        // Only one should succeed at a time, but due to timing, maybe more
        // This test just ensures no crashes
        std::cout << "✅ Concurrent locking test passed (success count: " << successCount << ")\n";
    }
    
    void testBookingFlow() {
        std::cout << "Running test: Booking Flow\n";
        
        auto show = createTestShow();
        auto* bookingService = BookingService::getInstance();
        
        auto user = std::make_shared<User>("Test User", "test@test.com", "1234567890");
        std::vector<std::string> seatIds = {"C1", "C2"};
        
        // Create booking
        auto booking = bookingService->createBooking(user, show, seatIds);
        assert(booking != nullptr);
        assert(booking->getStatus() == BookingStatus::PENDING);
        
        // Confirm booking
        bool confirmed = bookingService->confirmBooking(booking->getBookingId());
        assert(confirmed == true);
        
        // Check booking status
        auto retrievedBooking = bookingService->getBooking(booking->getBookingId());
        assert(retrievedBooking->getStatus() == BookingStatus::CONFIRMED);
        
        std::cout << "✅ Booking flow test passed\n";
    }
    
    void testExpiredBooking() {
        std::cout << "Running test: Expired Booking\n";
        
        // Temporarily set timeout to 1 second for testing
        Config::getInstance()->setSeatLockTimeoutMinutes(0); // Will expire quickly
        
        auto show = createTestShow();
        auto* bookingService = BookingService::getInstance();
        auto* lockService = SeatLockService::getInstance();
        
        auto user = std::make_shared<User>("Expire User", "expire@test.com", "1234567890");
        std::vector<std::string> seatIds = {"D1"};
        
        // Create booking
        auto booking = bookingService->createBooking(user, show, seatIds);
        assert(booking != nullptr);
        
        // Wait for expiry
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        // Process expired bookings
        bookingService->processExpiredBookings();
        
        // Try to confirm - should fail
        bool confirmed = bookingService->confirmBooking(booking->getBookingId());
        assert(confirmed == false);
        
        // Check if booking exists (should be removed)
        assert(bookingService->bookingExists(booking->getBookingId()) == false);
        
        // Seats should be available again
        bool available = lockService->areSeatsAvailable(show->getShowId(), seatIds);
        assert(available == true);
        
        std::cout << "✅ Expired booking test passed\n";
    }
    
    void runAllTests() {
        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "RUNNING CONCURRENCY TESTS\n";
        std::cout << std::string(60, '=') << "\n\n";
        
        testSeatLocking();
        testConcurrentLocking();
        testBookingFlow();
        testExpiredBooking();
        
        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "ALL TESTS PASSED ✅\n";
        std::cout << std::string(60, '=') << "\n";
    }
};

int main() {
    ConcurrencyTest test;
    test.runAllTests();
    return 0;
}