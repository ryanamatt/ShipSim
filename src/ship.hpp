// src/ship.hpp

#include <ostream>
#include <string>

#include "vec.hpp"

class Ship {
public:
    Ship() = default;
    ~Ship() = default;

    Ship(std::string name, int num_cannons, int max_hull_strength, Vec2 start_position)
        : name_(std::move(name)), num_cannons_(num_cannons), max_hull_strength_(max_hull_strength),
          position_(start_position) {}

    void update(double delta_time);
    void apply_force(Vec2 force);
    void draw() const;

    friend std::ostream &operator<<(std::ostream &os, const Ship &ship) {
        os << "Ship{"
           << "name=\"" << ship.name_ << "\""
           << ", alive=" << std::boolalpha << ship.is_alive_ << ", hull=" << ship.hull_strength_ << "/"
           << ship.max_hull_strength_ << ", cannons=" << ship.num_cannons_ << ", pos=" << ship.position_
           << ", vel=" << ship.velocity_ << ", acc=" << ship.acceleration_ << "}";
        return os;
    }

private:
    std::string name_;
    int num_cannons_;
    int max_hull_strength_;
    double hull_strength_ = static_cast<double>(max_hull_strength_);
    bool is_alive_ = true;

    Vec2 position_;
    Vec2 velocity_;
    Vec2 acceleration_;
};
