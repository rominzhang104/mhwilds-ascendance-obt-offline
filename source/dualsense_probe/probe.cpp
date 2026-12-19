#include "sensor.hpp"
#include <cstdio>
#include <cstring>
#include <algorithm>

static int measure(SDL_Gamepad* pad, bool quick) {
    if (!motion::enable(pad)) {
        std::printf("Sensor access failed: %s\n", SDL_GetError());
        return 3;
    }
    std::printf("Device: %s | %04x:%04x\n", SDL_GetGamepadName(pad),
                SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad));
    std::puts("Keep the controller still for 2 seconds.");
    motion::Sample sample{};
    motion::Vector bias{};
    int count = 0, accel = 0, quiet = 0;
    float peak = 0, peakL2 = 0, peakWhileHeld = 0;
    bool calibrated = false;
    const auto start = SDL_GetTicks();
    Uint64 nextPrint = 0;
    while (SDL_GetTicks() - start < (quick ? 3000u : 15000u)) {
        SDL_Event e;
        if (!SDL_WaitEventTimeout(&e, 50)) continue;
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED && e.gdevice.which == SDL_GetGamepadID(pad)) {
            std::puts("Disconnected.");
            return 4;
        }
        if (e.type != SDL_EVENT_GAMEPAD_SENSOR_UPDATE) continue;
        const float l2 = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
        if (!motion::update(SDL_GetGamepadID(pad), l2, e, sample)) continue;
        if (e.gsensor.sensor == SDL_SENSOR_ACCEL) {
            ++accel;
            continue;
        }
        ++count;
        const auto elapsed = SDL_GetTicks() - start;
        const auto v = sample.gyro;
        if (elapsed < 2000) {
            if (v.length() < 0.06f && std::abs(sample.acceleration.length()-9.81f) < 1.0f) {
                ++quiet;
                bias.x += (v.x-bias.x)/quiet;
                bias.y += (v.y-bias.y)/quiet;
                bias.z += (v.z-bias.z)/quiet;
            }
            continue;
        }
        if (!calibrated) {
            if (quiet < 20) {
                bias = {};
                std::puts("No stable baseline. Showing uncorrected values.");
            }
            std::printf("Bias rad/s: %.4f %.4f %.4f\n",bias.x,bias.y,bias.z);
            if (!quick) std::puts("Hold L2 and turn the controller left/right, then tilt it.");
            calibrated = true;
        }
        auto g = v-bias;
        peak = std::max(peak,g.length());
        peakL2 = std::max(peakL2,sample.l2);
        if (sample.l2 > 0.5f) peakWhileHeld = std::max(peakWhileHeld,g.length());
        if (elapsed >= nextPrint) {
            auto a = sample.acceleration;
            std::printf("%5llu ms  Gyro %7.3f %7.3f %7.3f  Accel %6.2f %6.2f %6.2f  L2 %.2f\n",
                        static_cast<unsigned long long>(elapsed),g.x,g.y,g.z,a.x,a.y,a.z,sample.l2);
            nextPrint = elapsed + 250;
        }
    }
    const double seconds = (SDL_GetTicks()-start)/1000.0;
    std::printf("Gyro %.1f Hz, accel %.1f Hz | peak %.3f rad/s | L2 %.2f | held peak %.3f rad/s\n",
                count/seconds,accel/seconds,peak,peakL2,peakWhileHeld);
    if (count < 2 || accel < 2 || !calibrated) {
        std::puts("Incomplete sensor stream.");
        return 5;
    }
    std::puts("PASS: gyro and accelerometer events received.");
    if (!quick && peakWhileHeld < 0.2f) {
        std::puts("INCONCLUSIVE: no clear motion while holding L2.");
        return 6;
    }
    if (!quick) std::puts("PASS: motion detected while holding L2.");
    return 0;
}

static int selfTest() {
    motion::Sample sample{};
    SDL_Event event{};
    auto& e = event.gsensor;
    e.type = SDL_EVENT_GAMEPAD_SENSOR_UPDATE;
    e.which = 42;
    e.sensor = SDL_SENSOR_ACCEL;
    e.data[1] = 9.81f;
    e.timestamp = 100;
    if (motion::update(41, 0, event, sample)) return 10;
    if (!motion::update(42, 0, event, sample)) return 11;
    e.sensor = SDL_SENSOR_GYRO;
    e.data[1] = -1.5f;
    e.sensor_timestamp = 200;
    if (!motion::update(42, 1, event, sample)) return 12;
    if (sample.gyro.y != -1.5f || sample.acceleration.y != 9.81f ||
        sample.l2 != 1 || sample.gyroTimeNs != 200 || sample.accelTimeNs != 100) return 13;
    e.data[1] = NAN;
    if (motion::update(42, 1, event, sample)) return 14;
    std::puts("PASS: simulated gyro, accel, L2, timestamps, device filtering, invalid data.");
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1],"--self-test")==0) return selfTest();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5,"1");
    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_SENSOR)) {
        std::puts(SDL_GetError());
        return 1;
    }
    int n = 0;
    auto ids = SDL_GetGamepads(&n);
    int result = 2;
    for (int i = 0; i < n; ++i) {
        if (SDL_GetGamepadTypeForID(ids[i]) != SDL_GAMEPAD_TYPE_PS5) continue;
        auto pad = SDL_OpenGamepad(ids[i]);
        if (!pad) {
            std::puts(SDL_GetError());
            continue;
        }
        result = measure(pad, argc > 1 && std::strcmp(argv[1],"--quick")==0);
        SDL_CloseGamepad(pad);
        break;
    }
    if (result == 2) std::printf("No accessible DualSense. SDL gamepads: %d\n",n);
    SDL_free(ids);
    SDL_Quit();
    return result;
}
