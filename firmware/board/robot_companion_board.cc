#include <esp_log.h>

#include "application.h"
#include "button.h"
#include "codecs/no_audio_codec.h"
#include "config.h"
#include "eyes_display.h"
#include "led/single_led.h"
#include "mcp_server.h"
#include "neck_servo.h"
#include "wifi_board.h"

#define TAG "RobotCompanion"

class RobotCompanionBoard : public WifiBoard {
private:
    Button boot_button_;
    EyesDisplay* eyes_ = nullptr;
    NeckServo* neck_ = nullptr;

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });
    }

    void InitializeTools() {
        auto& mcp = McpServer::GetInstance();
        mcp.AddTool("self.head.turn",
                    "Turn the robot's head. angle in degrees: positive = the robot's left, "
                    "negative = the robot's right, 0 = straight ahead. The head returns to the "
                    "centre by itself after a few seconds.",
                    PropertyList({Property("angle", kPropertyTypeInteger, 0, -SERVO_LIMIT_DEG,
                                           SERVO_LIMIT_DEG)}),
                    [this](const PropertyList& properties) -> ReturnValue {
                        neck_->Turn(properties["angle"].value<int>());
                        return true;
                    });
        mcp.AddTool("self.head.look_around", "Look left and right with the robot's head",
                    PropertyList(), [this](const PropertyList& properties) -> ReturnValue {
                        neck_->LookAround();
                        return true;
                    });
    }

public:
    RobotCompanionBoard() : boot_button_(BOOT_BUTTON_GPIO) {
        eyes_ = new EyesDisplay();
        neck_ = new NeckServo([this](float gaze) { eyes_->SetGaze(gaze); });
        InitializeButtons();
        InitializeTools();
    }

    Led* GetLed() override {
        static SingleLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    AudioCodec* GetAudioCodec() override {
        static NoAudioCodecSimplex audio_codec(
            AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE, AUDIO_I2S_SPK_GPIO_BCLK,
            AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT, AUDIO_I2S_MIC_GPIO_SCK,
            AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
        return &audio_codec;
    }

    Display* GetDisplay() override { return eyes_; }
};

DECLARE_BOARD(RobotCompanionBoard);
