#include "models/Movie.h"
#include <sstream>

Movie::Movie(const std::string& title, const std::string& language, 
             const std::string& genre, int durationMinutes)
    : title(title)
    , language(language)
    , genre(genre)
    , durationMinutes(durationMinutes)
    , rating(0.0) {
    std::ostringstream oss;
    oss << "MOV_" << title.substr(0, 3) << "_" << std::to_string(rand() % 1000);
    movieId = oss.str();
}

std::string Movie::getMovieId() const {
    return movieId;
}

std::string Movie::getTitle() const {
    return title;
}

std::string Movie::getLanguage() const {
    return language;
}

std::string Movie::getGenre() const {
    return genre;
}

int Movie::getDurationMinutes() const {
    return durationMinutes;
}

std::string Movie::getDescription() const {
    return description;
}

double Movie::getRating() const {
    return rating;
}

void Movie::setDescription(const std::string& desc) {
    description = desc;
}

void Movie::setRating(double rating) {
    if (rating >= 0 && rating <= 10) {
        this->rating = rating;
    }
}

std::string Movie::toString() const {
    std::ostringstream oss;
    oss << title << " (" << language << ") - " << durationMinutes << "min";
    if (rating > 0) {
        oss << " | Rating: " << rating << "/10";
    }
    return oss.str();
}