#ifndef NECK_SERVO_H
#define NECK_SERVO_H

#include <atomic>
#include <cstdint>
#include <functional>

class NeckServo {
public:
    // on_move gets the position as -1 .. 1, so that the eyes can follow.
    explicit NeckServo(std::function<void(float)> on_move);
    // + is the robot's left. The head returns to the centre after hold_ms.
    void Turn(int degrees, int hold_ms = 6000);
    void LookAround() { look_around_ = true; }

private:
    std::function<void(float)> on_move_;
    std::atomic<int> wanted_{0};
    std::atomic<int64_t> hold_until_{0};
    std::atomic<bool> look_around_{false};

    void Write(float degrees);
    void Release();
    void Task();
};

#endif
