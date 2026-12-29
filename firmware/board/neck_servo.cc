#include "neck_servo.h"

#include <cmath>
#include <utility>

#include <driver/ledc.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "application.h"
#include "config.h"

#define TAG "Neck"

namespace {
constexpr ledc_timer_t kTimer = LEDC_TIMER_3;
constexpr ledc_channel_t kChannel = LEDC_CHANNEL_7;
constexpr int kTickMs = 20;
constexpr float kSpeed = 1.1f;  // degrees per tick, about 55 degrees per second

int64_t NowMs() { return esp_timer_get_time() / 1000; }

int Clamp(int degrees) {
    if (degrees > SERVO_LIMIT_DEG) return SERVO_LIMIT_DEG;
    if (degrees < -SERVO_LIMIT_DEG) return -SERVO_LIMIT_DEG;
    return degrees;
}
}  // namespace

NeckServo::NeckServo(std::function<void(float)> on_move) : on_move_(std::move(on_move)) {
    ledc_timer_config_t timer = {};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.duty_resolution = LEDC_TIMER_14_BIT;
    timer.timer_num = kTimer;
    timer.freq_hz = 50;
    timer.clk_cfg = LEDC_AUTO_CLK;
    ledc_channel_config_t channel = {};
    channel.gpio_num = SERVO_GPIO;
    channel.speed_mode = LEDC_LOW_SPEED_MODE;
    channel.channel = kChannel;
    channel.timer_sel = kTimer;
    if (ledc_timer_config(&timer) != ESP_OK || ledc_channel_config(&channel) != ESP_OK) {
        ESP_LOGE(TAG, "servo PWM FAILED");
        return;
    }
    ESP_LOGI(TAG, "servo PWM OK on GPIO %d", SERVO_GPIO);
    xTaskCreate([](void* arg) { static_cast<NeckServo*>(arg)->Task(); }, "neck", 3072, this, 2,
                nullptr);
}

void NeckServo::Write(float degrees) {
    const float us = SERVO_MIN_US +
                     (SERVO_MAX_US - SERVO_MIN_US) * (SERVO_CENTER_DEG + degrees) / 180.0f;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, kChannel, (uint32_t)(us * 16384.0f / 20000.0f));
    ledc_update_duty(LEDC_LOW_SPEED_MODE, kChannel);
}

// No pulses: the servo stops humming, which the microphone would hear.
void NeckServo::Release() {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, kChannel, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, kChannel);
}

void NeckServo::Turn(int degrees, int hold_ms) {
    wanted_ = Clamp(degrees);
    hold_until_ = NowMs() + hold_ms;
}

void NeckServo::Task() {
    float position = 0;
    int64_t still_since = 0;
    bool active = true;
    int64_t next_own_move = NowMs() + 20000;
    int step = -1;
    int64_t step_at = 0;

    // Self-test on power-up: left, right, centre.
    vTaskDelay(pdMS_TO_TICKS(1500));
    Write(0);
    vTaskDelay(pdMS_TO_TICKS(600));
    look_around_ = true;

    while (true) {
        const int64_t now = NowMs();
        const DeviceState state = Application::GetInstance().GetDeviceState();

        if (look_around_.exchange(false)) {
            step = 0;
            step_at = now;
        }
        if (step >= 0 && now >= step_at) {
            static const int kAngles[] = {30, -30, 0};
            if (step < 3) {
                Turn(kAngles[step], 1700);
                step_at = now + 1600;
                step++;
            } else {
                step = -1;
            }
        }

        if (state == kDeviceStateSpeaking && now > hold_until_ && now > next_own_move) {
            Turn((int)(esp_random() % 21) - 10, 1200);  // small gestures while talking
            next_own_move = now + 1500 + esp_random() % 2000;
        } else if (state == kDeviceStateIdle && now > hold_until_ && now > next_own_move) {
            Turn((int)(esp_random() % 51) - 25, 2500);  // looks around when bored
            next_own_move = now + 20000 + esp_random() % 40000;
        } else if (state == kDeviceStateListening && step < 0 && now > hold_until_) {
            next_own_move = now;  // faces you and stays quiet
        }

        const float target = now < hold_until_ ? (float)wanted_.load() : 0.0f;
        const float diff = target - position;
        if (fabsf(diff) > 0.3f) {
            float delta = diff * 0.12f;
            if (delta > kSpeed) delta = kSpeed;
            if (delta < -kSpeed) delta = -kSpeed;
            if (fabsf(delta) < 0.15f) delta = delta < 0 ? -0.15f : 0.15f;
            position += delta;
            Write(position);
            if (on_move_) on_move_(position / SERVO_LIMIT_DEG);
            active = true;
            still_since = now;
        } else if (active && now - still_since > 500) {
            Release();
            active = false;
        }
        vTaskDelay(pdMS_TO_TICKS(kTickMs));
    }
}
