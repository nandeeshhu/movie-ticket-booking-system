cmake_minimum_required(VERSION 3.16)
project(MovieTicketBookingSystem)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(include)
include_directories(include/models)
include_directories(include/services)
include_directories(include/managers)
include_directories(include/utils)
include_directories(include/concurrency)

# Source files
set(SOURCES
    src/models/Seat.cpp
    src/models/Screen.cpp
    src/models/Movie.cpp
    src/models/Show.cpp
    src/models/Theater.cpp
    src/models/User.cpp
    src/models/Booking.cpp
    src/services/SeatLockService.cpp
    src/services/BookingService.cpp
    src/services/ShowService.cpp
    src/services/TheaterService.cpp
    src/managers/SeatManager.cpp
    src/managers/BookingManager.cpp
    src/managers/ShowManager.cpp
    src/utils/IdGenerator.cpp
    src/utils/Logger.cpp
    src/utils/TimeUtils.cpp
    src/utils/Config.cpp
)

# CLI executable
add_executable(booking_cli ${SOURCES} cli/BookingCLI.cpp)
target_compile_options(booking_cli PRIVATE -Wall /W4 -pthread)
target_link_libraries(booking_cli pthread)

# Simulation executable
add_executable(booking_sim ${SOURCES} simulation/ConcurrentBookingSimulation.cpp)
target_compile_options(booking_sim PRIVATE -Wall /W4 -pthread)
target_link_libraries(booking_sim pthread)

# Tests (if you want to include testing)
enable_testing()
add_executable(concurrency_test ${SOURCES} tests/ConcurrencyTest.cpp)
target_link_libraries(concurrency_test pthread)