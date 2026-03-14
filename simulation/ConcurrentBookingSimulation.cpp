#include "models/User.h"
#include "models/Movie.h"
#include "services/TheaterService.h"
#include "services/ShowService.h"
#include "services/BookingService.h"
#include "services/SeatLockService.h"
#include "utils/Logger.h"
#include "utils/TimeUtils.h"
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include "utils/Config.h"

/**
 * Simulates concurrent users trying to book tickets simultaneously
 * Demonstrates thread safety and concurrency handling
 */
class ConcurrentBookingSimulation {
private:
    std::shared_ptr<Show> testShow;
    std::atomic<int> successfulBookings{0};
    std::atomic<int> failedBookings{0};
    
    void setupTestEnvironment() {
        auto* theaterService = TheaterService::getInstance();
        
        // Create a test theater with one screen
        auto theater = theaterService->addTheater("Test Theater", "Simulation Center");
        auto screen = theaterService->addScreenToTheater(theater->getTheaterId(), "Test Screen");
        
        // Add a small set of seats (10 seats) to create contention
        theaterService->addSeatsToScreen(theater->getTheaterId(), screen->getScreenId(),
                                         2, 5, SeatType::NORMAL, 100.0);
        
        // Create a movie
        auto movie = std::make_shared<Movie>("Test Movie", "English", "Test", 120);
        
        // Create a show for tomorrow
        auto tomorrow = std::chrono::system_clock::now() + std::chrono::hours(24);
        auto* showService = ShowService::getInstance();
        testShow = showService->createShow(movie, screen, tomorrow, 150.0);
        
        std::cout << "Test environment setup complete. Show ID: " << testShow->getShowId() << "\n";
        std::cout << "Total seats available: " << testShow->getAvailableSeats().size() << "\n";
    }
    
    void userBookingSimulation(int userId, const std::vector<std::string>& seatChoices) {
        // Create a user
        auto user = std::make_shared<User>("User" + std::to_string(userId), 
                                           "user" + std::to_string(userId) + "@test.com",
                                           "1234567890");
        
        std::this_thread::sleep_for(std::chrono::milliseconds(rand() % 100)); // Random delay
        
        auto* bookingService = BookingService::getInstance();
        
        // Try to create booking
        auto booking = bookingService->createBooking(user, testShow, seatChoices);
        
        if (booking) {
            std::cout << "User " << userId << " created booking for seat(s): ";
            for (const auto& seat : seatChoices) std::cout << seat << " ";
            std::cout << "\n";
            
            // Simulate payment (50% success rate to show concurrency)
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            
            if (rand() % 2 == 0) {
                if (bookingService->confirmBooking(booking->getBookingId())) {
                    successfulBookings++;
                    std::cout << "✅ User " << userId << " payment successful!\n";
                } else {
                    failedBookings++;
                    std::cout << "❌ User " << userId << " payment failed (booking expired)\n";
                }
            } else {
                // Simulate payment failure
                bookingService->cancelBooking(booking->getBookingId());
                failedBookings++;
                std::cout << "❌ User " << userId << " payment cancelled\n";
            }
        } else {
            failedBookings++;
            std::cout << "❌ User " << userId << " could not book seats\n";
        }
    }

public:
    void runSimulation() {
        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "🎬 CONCURRENT BOOKING SIMULATION 🎬\n";
        std::cout << std::string(60, '=') << "\n\n";
        
        setupTestEnvironment();
        
        // Get all available seats
        auto allSeats = testShow->getAllSeats();
        std::vector<std::string> seatIds;
        for (const auto& seat : allSeats) {
            seatIds.push_back(seat->getSeatId());
        }
        
        std::cout << "\nStarting simulation with 20 concurrent users...\n";
        std::cout << "Each user will try to book 1-2 seats\n\n";
        
        std::vector<std::thread> threads;
        const int numUsers = 20;
        
        // Create threads for concurrent users
        for (int i = 1; i <= numUsers; i++) {
            // Each user tries to book 1-2 random seats
            std::vector<std::string> userSeats;
            int numSeatsToBook = rand() % 2 + 1;
            
            for (int j = 0; j < numSeatsToBook; j++) {
                if (!seatIds.empty()) {
                    int seatIndex = rand() % seatIds.size();
                    userSeats.push_back(seatIds[seatIndex]);
                }
            }
            
            if (!userSeats.empty()) {
                threads.emplace_back(&ConcurrentBookingSimulation::userBookingSimulation, 
                                    this, i, userSeats);
            }
            
            // Small delay between thread creation
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        // Wait for all threads to complete
        for (auto& thread : threads) {
            thread.join();
        }
        
        // Print results
        std::cout << "\n" << std::string(60, '-') << "\n";
        std::cout << "SIMULATION RESULTS\n";
        std::cout << std::string(60, '-') << "\n";
        std::cout << "Total Users: " << numUsers << "\n";
        std::cout << "Successful Bookings: " << successfulBookings << "\n";
        std::cout << "Failed Bookings: " << failedBookings << "\n";
        std::cout << "Success Rate: " << (successfulBookings * 100.0 / numUsers) << "%\n";
        
        // Show final seat status
        std::cout << "\nFinal Seat Status:\n";
        for (const auto& seat : allSeats) {
            std::cout << seat->getSeatId() << ": ";
            if (seat->getStatus() == SeatStatus::AVAILABLE) {
                std::cout << "AVAILABLE";
            } else if (seat->getStatus() == SeatStatus::BOOKED) {
                std::cout << "BOOKED";
            } else {
                std::cout << "LOCKED";
            }
            std::cout << "\n";
        }
    }
};

int main() {
    // Seed random number generator
    srand(time(nullptr));
    
    // Configure logging
    Config::getInstance()->setSeatLockTimeoutMinutes(1); // 1 minute timeout for simulation
    
    // Start cleanup thread
    std::thread cleanupThread([]() {
        auto* lockService = SeatLockService::getInstance();
        auto* bookingService = BookingService::getInstance();
        
        for (int i = 0; i < 10; i++) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            lockService->cleanupExpiredLocks();
            bookingService->processExpiredBookings();
        }
    });
    
    // Run simulation
    ConcurrentBookingSimulation simulation;
    simulation.runSimulation();
    
    cleanupThread.join();
    
    return 0;
}