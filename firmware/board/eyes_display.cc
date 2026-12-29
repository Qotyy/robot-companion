#include "eyes_display.h"

#include <cstring>

#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_lcd_gc9a01.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/task.h>

#include "application.h"
#include "config.h"

#define TAG "Eyes"

namespace {

constexpr int kPanel = 240;
constexpr int kRows = 23;  // kEyeBox / 8

enum Mood { kNeutral, kHappy, kSad, kAngry, kSurprised, kThinking, kSleepy, kLove, kWink };

struct EmotionName {
    const char* name;
    Mood mood;
};

const EmotionName kEmotions[] = {
    {"happy", kHappy},         {"laughing", kHappy},   {"funny", kHappy},
    {"silly", kHappy},         {"delicious", kHappy},  {"relaxed", kHappy},
    {"confident", kHappy},     {"cool", kHappy},       {"sad", kSad},
    {"crying", kSad},          {"embarrassed", kSad},  {"angry", kAngry},
    {"surprised", kSurprised}, {"shocked", kSurprised}, {"thinking", kThinking},
    {"confused", kThinking},   {"sleepy", kSleepy},    {"loving", kLove},
    {"kissy", kLove},          {"winking", kWink},
};

EyeShape ShapeFor(int mood) {
    EyeShape s;
    switch (mood) {
        case kHappy:
            s.h = 100;
            s.smile = 0.85f;
            break;
        case kSad:
            s.h = 100;
            s.top = 26;
            s.slant = -0.35f;
            s.y = 8;
            break;
        case kAngry:
            s.h = 104;
            s.top = 34;
            s.slant = 0.45f;
            s.red = 255;
            s.green = 90;
            s.blue = 40;
            break;
        case kSurprised:
            s.w = 104;
            s.h = 132;
            s.r = 52;
            break;
        case kThinking:
            s.h = 92;
            s.y = -14;
            s.top = 14;
            break;
        case kSleepy:
            s.h = 100;
            s.top = 58;
            s.y = 6;
            break;
        case kLove:
            s.smile = 0.6f;
            s.red = 255;
            s.green = 110;
            s.blue = 170;
            break;
        default:
            break;
    }
    return s;
}

bool IRAM_ATTR OnColorDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void* ctx) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(static_cast<SemaphoreHandle_t>(ctx), &woken);
    return woken == pdTRUE;
}

}  // namespace

EyesDisplay::EyesDisplay() {
    width_ = kPanel;
    height_ = kPanel;
    bool left = InitPanel(panels_[0], SPI2_HOST, EYE_L_SCL, EYE_L_SDA, EYE_L_DC, EYE_L_CS, EYE_L_RST);
    bool right = InitPanel(panels_[1], SPI3_HOST, EYE_R_SCL, EYE_R_SDA, EYE_R_DC, EYE_R_CS, EYE_R_RST);
    ESP_LOGI(TAG, "left eye %s, right eye %s", left ? "OK" : "FAILED", right ? "OK" : "FAILED");
    if (left || right) {
        xTaskCreate([](void* arg) { static_cast<EyesDisplay*>(arg)->Task(); }, "eyes", 4096, this, 2,
                    nullptr);
    }
}

bool EyesDisplay::InitPanel(Panel& p, spi_host_device_t host, gpio_num_t scl, gpio_num_t sda,
                            gpio_num_t dc, gpio_num_t cs, gpio_num_t rst) {
    const size_t bytes = kEyeBox * kRows * sizeof(uint16_t);
    p.buffer = static_cast<uint16_t*>(heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    p.done = xSemaphoreCreateBinary();
    if (p.buffer == nullptr || p.done == nullptr) {
        return false;
    }

    spi_bus_config_t bus = {};
    bus.sclk_io_num = scl;
    bus.mosi_io_num = sda;
    bus.miso_io_num = -1;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = bytes;
    if (spi_bus_initialize(host, &bus, SPI_DMA_CH_AUTO) != ESP_OK) {
        return false;
    }

    esp_lcd_panel_io_spi_config_t io_config = {};
    io_config.cs_gpio_num = cs;
    io_config.dc_gpio_num = dc;
    io_config.spi_mode = 0;
    io_config.pclk_hz = EYE_SPI_HZ;
    io_config.trans_queue_depth = 4;
    io_config.on_color_trans_done = OnColorDone;
    io_config.user_ctx = p.done;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    esp_lcd_panel_io_handle_t io = nullptr;
    if (esp_lcd_new_panel_io_spi(host, &io_config, &io) != ESP_OK) {
        return false;
    }

    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.reset_gpio_num = rst;
    panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
    panel_config.bits_per_pixel = 16;
    if (esp_lcd_new_panel_gc9a01(io, &panel_config, &p.handle) != ESP_OK) {
        p.handle = nullptr;
        return false;
    }
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_reset(p.handle));
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_init(p.handle));
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_invert_color(p.handle, true));
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_mirror(p.handle, !EYES_ROTATE_180, EYES_ROTATE_180));
    Clear(p);
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_disp_on_off(p.handle, true));
    return true;
}

void EyesDisplay::Clear(Panel& p) {
    constexpr int kLines = kEyeBox * kRows / kPanel;
    memset(p.buffer, 0, kEyeBox * kRows * sizeof(uint16_t));
    for (int y = 0; y < kPanel; y += kLines) {
        int end = y + kLines > kPanel ? kPanel : y + kLines;
        if (esp_lcd_panel_draw_bitmap(p.handle, 0, y, kPanel, end, p.buffer) == ESP_OK) {
            xSemaphoreTake(p.done, pdMS_TO_TICKS(100));
        }
    }
}

void EyesDisplay::Draw(const EyeShape& shape, float blink) {
    constexpr int kOffset = (kPanel - kEyeBox) / 2;
    const bool wink = mood_ == kWink;
    for (int y = 0; y < kEyeBox; y += kRows) {
        bool sent[2] = {false, false};
        for (int e = 0; e < 2; e++) {
            Panel& p = panels_[e];
            if (p.handle == nullptr) {
                continue;
            }
            // Seen from the front: panel 0 is on the viewer's left, its inner corner is on the right.
            DrawEyeRows(p.buffer, y, kRows, shape, (wink && e == 1) ? 0.0f : blink,
                        e == 0 ? 1.0f : -1.0f);
            sent[e] = esp_lcd_panel_draw_bitmap(p.handle, kOffset, kOffset + y, kOffset + kEyeBox,
                                                kOffset + y + kRows, p.buffer) == ESP_OK;
        }
        for (int e = 0; e < 2; e++) {
            if (sent[e]) {
                xSemaphoreTake(panels_[e].done, pdMS_TO_TICKS(100));
            }
        }
    }
}

bool EyesDisplay::SetEmotion(const char* emotion) {
    if (emotion == nullptr) {
        return false;
    }
    ESP_LOGI(TAG, "Emotion: %s", emotion);
    int mood = kNeutral;
    for (const auto& item : kEmotions) {
        if (strcmp(item.name, emotion) == 0) {
            mood = item.mood;
            break;
        }
    }
    mood_ = mood;
    return true;
}

void EyesDisplay::Task() {
    EyeShape current;
    int64_t next_blink = 2000, blink_start = -1000, next_glance = 3000;
    float glance_x = 0, glance_y = 0;
    float drawn_blink = -1;
    int drawn_mood = -1;

    while (true) {
        const int64_t now = esp_timer_get_time() / 1000;
        const DeviceState state = Application::GetInstance().GetDeviceState();
        const int mood = mood_;
        EyeShape target = ShapeFor(mood);

        if (state == kDeviceStateWifiConfiguring || state == kDeviceStateActivating) {
            target.red = 255;  // orange: needs your attention
            target.green = 170;
            target.blue = 30;
        } else if (state == kDeviceStateListening) {
            target.h += 10;  // wide awake
            target.w += 4;
        } else if (state == kDeviceStateSpeaking) {
            target.h += 5.0f * sinf(now * 0.012f);
        }

        if (state == kDeviceStateIdle) {
            if (now > next_glance) {
                glance_x = (int)(esp_random() % 45) - 22;
                glance_y = (int)(esp_random() % 17) - 8;
                next_glance = now + 1500 + esp_random() % 3500;
            }
        } else {
            glance_x = glance_y = 0;
        }
        const float turn = gaze_;
        target.x += (fabsf(turn) > 0.05f) ? turn * 22 : glance_x;
        target.y += glance_y;

        if (now > next_blink) {
            blink_start = now;
            next_blink = now + 2200 + esp_random() % 3800;
        }
        const float t = (now - blink_start) / 220.0f;
        const float blink = t < 1 ? fabsf(2 * t - 1) : 1;

        if (EyeDistance(current, target) > 1.0f) {
            EyeApproach(current, target, 0.35f);
            drawn_blink = -1;
        }
        if (drawn_blink != blink || drawn_mood != mood) {
            Draw(current, blink);
            drawn_blink = blink;
            drawn_mood = mood;
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}
