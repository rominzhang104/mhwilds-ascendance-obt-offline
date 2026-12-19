#pragma once
#include <SDL3/SDL.h>
#include <cmath>

namespace motion {
struct Vector {
    float x{}, y{}, z{};
    float length() const { return std::sqrt(x*x + y*y + z*z); }
    Vector operator-(Vector b) const { return {x-b.x, y-b.y, z-b.z}; }
};

struct Sample {
    Vector gyro; // rad/s, before optional bias correction
    Vector acceleration; // m/s^2
    Uint64 gyroTimeNs{}, accelTimeNs{};
    float l2{};
};

// Caller initializes SDL and owns the event loop and gamepad lifetime.
bool enable(SDL_Gamepad* pad);
bool update(SDL_JoystickID id, float l2, const SDL_Event& event, Sample& sample);
}
