#ifndef MOVIE_H
#define MOVIE_H

#include <string>
#include <chrono>

class Movie {
private:
    std::string movieId;
    std::string title;
    std::string language;
    std::string genre;
    int durationMinutes; // in minutes
    std::string description;
    double rating;

public:
    Movie(const std::string& title, const std::string& language, 
          const std::string& genre, int durationMinutes);
    
    // Getters
    std::string getMovieId() const;
    std::string getTitle() const;
    std::string getLanguage() const;
    std::string getGenre() const;
    int getDurationMinutes() const;
    std::string getDescription() const;
    double getRating() const;
    
    // Setters
    void setDescription(const std::string& desc);
    void setRating(double rating);
    
    std::string toString() const;
};

#endif