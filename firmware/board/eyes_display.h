#ifndef EYES_DISPLAY_H
#define EYES_DISPLAY_H

#include <atomic>

#include <driver/spi_common.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "display/display.h"
#include "eye_shape.h"

class EyesDisplay : public Display {
public:
    EyesDisplay();
    bool SetEmotion(const char* emotion) override;
    // Eyes look the same way as the head turns. -1 .. 1, + is the robot's left.
    void SetGaze(float gaze) { gaze_ = gaze; }

protected:
    bool Lock(int timeout_ms = 0) override { return true; }
    void Unlock() override {}

private:
    struct Panel {
        esp_lcd_panel_handle_t handle = nullptr;
        SemaphoreHandle_t done = nullptr;
        uint16_t* buffer = nullptr;
    };
    Panel panels_[2];
    std::atomic<int> mood_{0};
    std::atomic<float> gaze_{0};

    bool InitPanel(Panel& p, spi_host_device_t host, gpio_num_t scl, gpio_num_t sda, gpio_num_t dc,
                   gpio_num_t cs, gpio_num_t rst);
    void Clear(Panel& p);
    void Draw(const EyeShape& shape, float blink);
    void Task();
};

#endif
