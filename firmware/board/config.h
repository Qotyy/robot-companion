#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// INMP441 (same pins as before)
#define AUDIO_I2S_MIC_GPIO_WS   GPIO_NUM_4
#define AUDIO_I2S_MIC_GPIO_SCK  GPIO_NUM_5
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_6
// MAX98357A (same pins as before)
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_7
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_15
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_16

#define BUILTIN_LED_GPIO GPIO_NUM_48
#define BOOT_BUTTON_GPIO GPIO_NUM_0

// Left eye, GC9A01
#define EYE_L_SCL GPIO_NUM_12
#define EYE_L_SDA GPIO_NUM_11
#define EYE_L_DC  GPIO_NUM_9
#define EYE_L_CS  GPIO_NUM_13
#define EYE_L_RST GPIO_NUM_10
// Right eye, GC9A01
#define EYE_R_SCL GPIO_NUM_17
#define EYE_R_SDA GPIO_NUM_18
#define EYE_R_DC  GPIO_NUM_8
#define EYE_R_CS  GPIO_NUM_14
#define EYE_R_RST GPIO_NUM_2
#define EYE_SPI_HZ (40 * 1000 * 1000)
// 1 = picture turned by 180 degrees (if the smile looks upside down)
#define EYES_ROTATE_180 0

// Neck servo
#define SERVO_GPIO       GPIO_NUM_21
#define SERVO_MIN_US     500    // 0 degrees
#define SERVO_MAX_US     2400   // 180 degrees
#define SERVO_CENTER_DEG 90
#define SERVO_LIMIT_DEG  40     // never turn further than this to either side

#endif  // _BOARD_CONFIG_H_
