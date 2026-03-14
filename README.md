# Movie Ticket Booking System

A production-ready movie ticket booking system implemented in C++ demonstrating advanced object-oriented design, concurrency handling, and real-world system architecture.

## Features

- **Complete OOP Design**: Clean separation of concerns with models, services, and managers
- **Concurrency Handling**: Thread-safe seat booking with mutex locks
- **Seat Locking Mechanism**: 2-minute timeout for selected seats (configurable)
- **Multiple Screens & Shows**: Complex theater structure with multiple screens and shows
- **Real-time Seat Availability**: Atomic seat reservation system
- **Modular Architecture**: Easy to extend and maintain

## Tech Stack

- **Language**: C++17
- **Concurrency**: std::thread, std::mutex, std::condition_variable
- **Build System**: CMake
- **Testing**: Unit tests for concurrency scenarios

## Project Structure
movie-ticket-booking-system/
├── include/ # Header files
├── src/ # Implementation files
├── cli/ # Command-line interface
├── simulation/ # Concurrent booking simulation
└── tests/ # Unit tests


## Key Design Patterns Used

- **Singleton**: For service classes
- **RAII**: For lock management
- **Factory**: For creating bookings
- **Observer**: For seat availability updates
