#include "sensor.hpp"

bool motion::enable(SDL_Gamepad* pad) {
    if (!SDL_GamepadHasSensor(pad, SDL_SENSOR_GYRO) ||
        !SDL_GamepadHasSensor(pad, SDL_SENSOR_ACCEL)) {
        return SDL_SetError("Missing gyro or accelerometer");
    }
    if (!SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_ACCEL, true)) return false;
    return SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_GYRO, true);
}

bool motion::update(SDL_JoystickID id, float l2, const SDL_Event& event, Sample& sample) {
    if (event.type != SDL_EVENT_GAMEPAD_SENSOR_UPDATE) return false;
    const auto& e = event.gsensor;
    if (e.which != id) return false;
    const Vector data{e.data[0], e.data[1], e.data[2]};
    if (!std::isfinite(data.length())) return false;
    const auto time = e.sensor_timestamp ? e.sensor_timestamp : e.timestamp;
    if (e.sensor == SDL_SENSOR_ACCEL) {
        sample.acceleration = data;
        sample.accelTimeNs = time;
    } else if (e.sensor == SDL_SENSOR_GYRO) {
        sample.gyro = data;
        sample.gyroTimeNs = time;
    } else return false;
    sample.l2 = l2;
    return true;
}
