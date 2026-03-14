#include "models/User.h"
#include "models/Movie.h"
#include "services/TheaterService.h"
#include "services/ShowService.h"
#include "services/BookingService.h"
#include "utils/Logger.h"
#include "utils/TimeUtils.h"
#include <iostream>
#include <memory>
#include <thread>
#include <sstream>

class BookingCLI {
private:
    std::shared_ptr<User> currentUser;
    std::shared_ptr<Theater> selectedTheater;
    std::shared_ptr<Show> selectedShow;
    
    void printHeader() {
        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "🎬 MOVIE TICKET BOOKING SYSTEM 🎬\n";
        std::cout << std::string(60, '=') << "\n";
    }
    
    void printMainMenu() {
        std::cout << "\n1. Browse Movies\n";
        std::cout << "2. View Theaters\n";
        std::cout << "3. My Bookings\n";
        std::cout << "4. User Profile\n";
        std::cout << "5. Exit\n";
        std::cout << "\nEnter choice: ";
    }
    
    void handleBrowseMovies() {
        auto* showService = ShowService::getInstance();
        auto shows = showService->getAllShows();
        
        if (shows.empty()) {
            std::cout << "\nNo shows available at the moment.\n";
            return;
        }
        
        std::cout << "\n=== Available Shows ===\n";
        for (size_t i = 0; i < shows.size(); i++) {
            auto show = shows[i];
            std::cout << i + 1 << ". " << show->getMovie()->getTitle()
                      << " | " << show->getFormattedTime()
                      << " | Screen: " << show->getScreen()->getScreenName()
                      << " | Price: ₹" << show->getBasePrice() << "\n";
        }
        
        std::cout << "\nSelect show (0 to go back): ";
        int choice;
        std::cin >> choice;
        
        if (choice > 0 && choice <= static_cast<int>(shows.size())) {
            selectedShow = shows[choice - 1];
            handleShowDetails();
        }
    }
    
    void handleShowDetails() {
        if (!selectedShow) return;
        
        while (true) {
            std::cout << "\n=== Show Details ===\n";
            std::cout << "Movie: " << selectedShow->getMovie()->getTitle() << "\n";
            std::cout << "Time: " << selectedShow->getFormattedTime() << "\n";
            std::cout << "Screen: " << selectedShow->getScreen()->getScreenName() << "\n";
            std::cout << "Available Seats: " << selectedShow->getAvailableSeats().size() << "\n";
            
            std::cout << "\n1. View Seat Layout\n";
            std::cout << "2. Book Tickets\n";
            std::cout << "3. Go Back\n";
            std::cout << "Enter choice: ";
            
            int choice;
            std::cin >> choice;
            
            if (choice == 1) {
                selectedShow->getScreen()->displaySeatLayout();
            } else if (choice == 2) {
                handleBooking();
            } else {
                break;
            }
        }
    }
    
    void handleBooking() {
        if (!currentUser) {
            std::cout << "\nPlease create a user profile first.\n";
            handleCreateUser();
            if (!currentUser) return;
        }
        
        std::cout << "\n=== Book Tickets ===\n";
        std::cout << "Enter seat numbers (e.g., A1 A2 A3) or 'cancel' to go back: ";
        
        std::string input;
        std::cin.ignore();
        std::getline(std::cin, input);
        
        if (input == "cancel") return;
        
        // Parse seat IDs
        std::vector<std::string> seatIds;
        std::istringstream iss(input);
        std::string seatId;
        
        while (iss >> seatId) {
            seatIds.push_back(seatId);
        }
        
        if (seatIds.empty()) {
            std::cout << "No seats selected.\n";
            return;
        }
        
        // Check if seats are available
        auto* lockService = SeatLockService::getInstance();
        if (!lockService->areSeatsAvailable(selectedShow->getShowId(), seatIds)) {
            std::cout << "Some seats are already locked or booked. Please try different seats.\n";
            return;
        }
        
        // Create booking
        auto* bookingService = BookingService::getInstance();
        auto booking = bookingService->createBooking(currentUser, selectedShow, seatIds);
        
        if (!booking) {
            std::cout << "Failed to create booking. Please try again.\n";
            return;
        }
        
        std::cout << "\nBooking created! Booking ID: " << booking->getBookingId() << "\n";
        std::cout << "Total Amount: ₹" << booking->getTotalAmount() << "\n";
        std::cout << "Please complete payment within 2 minutes.\n";
        
        std::cout << "\nProceed to payment? (y/n): ";
        char payChoice;
        std::cin >> payChoice;
        
        if (payChoice == 'y' || payChoice == 'Y') {
            if (bookingService->confirmBooking(booking->getBookingId())) {
                std::cout << "\n✅ Payment successful! Booking confirmed.\n";
                booking->printTicket();
            } else {
                std::cout << "\n❌ Payment failed or booking expired.\n";
            }
        } else {
            std::cout << "\nBooking cancelled.\n";
            bookingService->cancelBooking(booking->getBookingId());
        }
    }
    
    void handleMyBookings() {
        if (!currentUser) {
            std::cout << "\nPlease create a user profile first.\n";
            handleCreateUser();
            return;
        }
        
        auto* bookingService = BookingService::getInstance();
        auto bookings = bookingService->getUserBookings(currentUser->getUserId());
        
        if (bookings.empty()) {
            std::cout << "\nNo bookings found.\n";
            return;
        }
        
        std::cout << "\n=== My Bookings ===\n";
        for (const auto& booking : bookings) {
            std::cout << "\n" << booking->toString() << "\n";
        }
    }
    
    void handleCreateUser() {
        std::cout << "\n=== Create User Profile ===\n";
        std::cout << "Enter your name: ";
        std::string name;
        std::cin.ignore();
        std::getline(std::cin, name);
        
        std::cout << "Enter your email: ";
        std::string email;
        std::getline(std::cin, email);
        
        std::cout << "Enter your phone: ";
        std::string phone;
        std::getline(std::cin, phone);
        
        currentUser = std::make_shared<User>(name, email, phone);
        
        std::cout << "\n✅ User created successfully!\n";
        currentUser->displayProfile();
    }
    
    void handleUserProfile() {
        if (!currentUser) {
            handleCreateUser();
        } else {
            currentUser->displayProfile();
        }
    }
    
    void initializeSampleData() {
        auto* theaterService = TheaterService::getInstance();
        auto* showService = ShowService::getInstance();
        
        // Create a theater
        auto theater = theaterService->addTheater("PVR Cinemas", "Downtown Mall");
        selectedTheater = theater;
        
        // Add screens
        auto screen1 = theaterService->addScreenToTheater(theater->getTheaterId(), "Screen 1");
        auto screen2 = theaterService->addScreenToTheater(theater->getTheaterId(), "Screen 2");
        auto screen3 = theaterService->addScreenToTheater(theater->getTheaterId(), "IMAX");
        
        // Add seats to screens
        theaterService->addSeatsToScreen(theater->getTheaterId(), screen1->getScreenId(),
                                         5, 10, SeatType::NORMAL, 150.0);
        theaterService->addSeatsToScreen(theater->getTheaterId(), screen1->getScreenId(),
                                         2, 8, SeatType::PREMIUM, 250.0);
        
        theaterService->addSeatsToScreen(theater->getTheaterId(), screen2->getScreenId(),
                                         6, 12, SeatType::NORMAL, 180.0);
        
        theaterService->addSeatsToScreen(theater->getTheaterId(), screen3->getScreenId(),
                                         4, 10, SeatType::VIP, 400.0);
        
        // Create movies
        auto movie1 = std::make_shared<Movie>("Oppenheimer", "English", "Biography", 180);
        movie1->setRating(8.5);
        
        auto movie2 = std::make_shared<Movie>("Jawan", "Hindi", "Action", 165);
        movie2->setRating(7.8);
        
        auto movie3 = std::make_shared<Movie>("Barbie", "English", "Comedy", 114);
        movie3->setRating(7.0);
        
        // Generate show timings
        auto timings = TimeUtils::generateShowTimings(3, 10, 180);
        
        // Create shows
        for (size_t i = 0; i < timings.size() && i < 5; i++) {
            showService->createShow(movie1, screen1, timings[i], 200.0);
            showService->createShow(movie2, screen2, timings[i] + std::chrono::hours(2), 180.0);
            showService->createShow(movie3, screen3, timings[i] + std::chrono::hours(4), 350.0);
        }
        
        Logger::getInstance()->info("Sample data initialized");
    }

public:
    void run() {
        initializeSampleData();
        
        while (true) {
            printHeader();
            printMainMenu();
            
            int choice;
            std::cin >> choice;
            
            switch (choice) {
                case 1:
                    handleBrowseMovies();
                    break;
                case 2:
                    if (selectedTheater) {
                        selectedTheater->displayInfo();
                    }
                    break;
                case 3:
                    handleMyBookings();
                    break;
                case 4:
                    handleUserProfile();
                    break;
                case 5:
                    std::cout << "\nThank you for using Movie Ticket Booking System!\n";
                    return;
                default:
                    std::cout << "\nInvalid choice. Please try again.\n";
            }
        }
    }
};

int main() {
    try {
        // Start background thread for cleaning expired locks
        std::thread cleanupThread([]() {
            auto* lockService = SeatLockService::getInstance();
            auto* bookingService = BookingService::getInstance();
            
            while (true) {
                std::this_thread::sleep_for(std::chrono::seconds(10));
                lockService->cleanupExpiredLocks();
                bookingService->processExpiredBookings();
            }
        });
        
        cleanupThread.detach(); // Let it run in background
        
        BookingCLI cli;
        cli.run();
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}