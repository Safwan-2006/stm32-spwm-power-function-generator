/*
 * spwm_app.c  -  Programmable SPWM function generator (STM32G070RB)
 *
 * Put this file in Core/Src. It contains ALL application logic, so CubeMX
 * regeneration cannot overwrite it. main.c only calls App_Init() and App_Loop().
 *
 * CubeMX handles used: htim1 (SPWM), htim3 (encoder), hi2c1 (OLED)
 */
#include "main.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>

/* ---------------------------- Configuration ------------------------------ */
#define PWM_MAX             1600U    /* TIM1 ARR: 64MHz / (2*1600) = 20 kHz   */
#define SAMPLE_RATE         20000U   /* ISR rate = 20 kHz (needs RCR = 1)     */
#define LUT_SIZE            256U

#define DUTY_MID            800      /* 50 % duty = 0 V differential          */
#define DUTY_AMP            700      /* duty swings 100..1500 (6%..94%)       */
                                     /* keeps bootstrap caps charged          */
#define FREQ_MIN            1U
#define FREQ_MAX            500U

#define ENC_COUNTS_PER_STEP 4        /* EC11: 4 counts per detent. If you get */
                                     /* 2 Hz per click, change to 2 or 1.     */
#define BTN_PORT            GPIOC
#define BTN_PIN             GPIO_PIN_13   /* active low, pull-up              */

/* ------------------------------- Types ----------------------------------- */
typedef enum {
    WAVE_SINE = 0,
    WAVE_TRIANGLE,
    WAVE_SQUARE
} Waveform_t;

/* ------------------------------ Handles ---------------------------------- */
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim3;
extern I2C_HandleTypeDef hi2c1;

/* ------------------------------ Variables -------------------------------- */
static uint16_t SINE_LUT[LUT_SIZE];
static uint16_t TRIANGLE_LUT[LUT_SIZE];

static volatile uint32_t   phase_accumulator = 0;
static volatile uint32_t   phase_increment   = 0;
static volatile Waveform_t current_waveform  = WAVE_SINE;
static volatile uint32_t   output_frequency  = 50;   /* Hz */

static uint16_t last_encoder_count = 0;
static uint32_t last_button_tick   = 0;
static uint8_t  button_was_down    = 0;
static volatile uint8_t oled_dirty = 1;
static uint8_t  oled_ok            = 0;

/* ------------------------------ Prototypes ------------------------------- */
static void Build_LUTs(void);
static void Update_DDS_Frequency(uint32_t freq_hz);
static void Handle_Encoder(void);
static void Update_OLED(void);

/* ------------------------------------------------------------------------- */
/* TIM1 update interrupt: runs at 20 kHz (once per PWM period with RCR = 1)  */
/* ------------------------------------------------------------------------- */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1) {
        uint16_t pwm_val;

        phase_accumulator += phase_increment;
        uint8_t index = (uint8_t)(phase_accumulator >> 24);

        switch (current_waveform) {
        case WAVE_TRIANGLE:
            pwm_val = TRIANGLE_LUT[index];
            break;
        case WAVE_SQUARE:
            pwm_val = (phase_accumulator & 0x80000000UL)
                      ? (DUTY_MID + DUTY_AMP) : (DUTY_MID - DUTY_AMP);
            break;
        case WAVE_SINE:
        default:
            pwm_val = SINE_LUT[index];
            break;
        }

        /* Bipolar SPWM: leg A gets the signal, leg B the inverse */
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pwm_val);
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, PWM_MAX - pwm_val);
    }
}

/* ------------------------------------------------------------------------- */
static void Build_LUTs(void)
{
    for (uint32_t i = 0; i < LUT_SIZE; i++) {
        /* Sine: 800 +/- 700 */
        float s = sinf(2.0f * 3.14159265f * (float)i / (float)LUT_SIZE);
        SINE_LUT[i] = (uint16_t)((float)DUTY_MID + (float)DUTY_AMP * s + 0.5f);

        /* Triangle: rises 100 -> 1500 over first half, falls over second */
        uint32_t pos = (i < 128U) ? i : (255U - i);          /* 0..127 */
        TRIANGLE_LUT[i] = (uint16_t)((DUTY_MID - DUTY_AMP)
                                     + (pos * 2U * DUTY_AMP) / 127U);
    }
}

/* TuningWord = F_out * 2^32 / F_sample */
static void Update_DDS_Frequency(uint32_t freq_hz)
{
    phase_increment = (uint32_t)(((uint64_t)freq_hz << 32) / SAMPLE_RATE);
}

/* ------------------------------------------------------------------------- */
static void Handle_Encoder(void)
{
    uint16_t cnt   = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
    int16_t  steps = (int16_t)(cnt - last_encoder_count) / ENC_COUNTS_PER_STEP;

    if (steps != 0) {
        last_encoder_count = (uint16_t)(last_encoder_count
                                        + steps * ENC_COUNTS_PER_STEP);
        int32_t f = (int32_t)output_frequency + steps;
        if (f < (int32_t)FREQ_MIN) f = FREQ_MIN;
        if (f > (int32_t)FREQ_MAX) f = FREQ_MAX;
        output_frequency = (uint32_t)f;
        Update_DDS_Frequency(output_frequency);
        oled_dirty = 1;
    }

    /* Button: act once per press, with debounce */
    uint8_t down = (HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == GPIO_PIN_RESET);
    if (down && !button_was_down &&
        (HAL_GetTick() - last_button_tick) > 50U) {
        current_waveform = (Waveform_t)((current_waveform + 1) % 3);
        last_button_tick = HAL_GetTick();
        oled_dirty = 1;
    }
    button_was_down = down;
}

/* ------------------------------------------------------------------------- */
static void Update_OLED(void)
{
    char freq_str[16];

    ssd1306_Fill(Black);

    ssd1306_SetCursor(2, 6);
    ssd1306_WriteString("WAVE", Font_7x10, White);
    ssd1306_SetCursor(50, 2);
    switch (current_waveform) {
    case WAVE_SINE:     ssd1306_WriteString("SINE", Font_11x18, White); break;
    case WAVE_TRIANGLE: ssd1306_WriteString("TRI",  Font_11x18, White); break;
    case WAVE_SQUARE:   ssd1306_WriteString("SQR",  Font_11x18, White); break;
    }

    ssd1306_Line(0, 26, 127, 26, White);

    snprintf(freq_str, sizeof(freq_str), "%lu Hz", (unsigned long)output_frequency);
    ssd1306_SetCursor(2, 42);
    ssd1306_WriteString("FREQ", Font_7x10, White);
    ssd1306_SetCursor(50, 38);
    ssd1306_WriteString(freq_str, Font_11x18, White);

    ssd1306_UpdateScreen();
}

/* ------------------------------------------------------------------------- */
/* Called once from main() after all MX_xxx_Init() calls                      */
/* ------------------------------------------------------------------------- */
void App_Init(void)
{
    Build_LUTs();
    Update_DDS_Frequency(output_frequency);

    /* 1) Encoder FIRST, so it works even if the OLED is faulty */
    __HAL_TIM_SET_COUNTER(&htim3, 0);
    last_encoder_count = 0;
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);

    /* 2) OLED: only used if it answers on the I2C bus */
    if (HAL_I2C_IsDeviceReady(&hi2c1, SSD1306_I2C_ADDR, 3, 100) == HAL_OK) {
        oled_ok = 1;
        ssd1306_Init();
        ssd1306_Fill(Black);
        ssd1306_SetCursor(10, 22);
        ssd1306_WriteString("SPWM GEN", Font_11x18, White);
        ssd1306_UpdateScreen();
        HAL_Delay(1000);
        Update_OLED();
        oled_dirty = 0;
    }

    /* 3) Start SPWM at 0 V differential */
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, DUTY_MID);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, DUTY_MID);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_Base_Start_IT(&htim1);
}

/* Called repeatedly from while(1) in main() */
void App_Loop(void)
{
    Handle_Encoder();

    if (oled_dirty && oled_ok) {
        oled_dirty = 0;
        Update_OLED();
    }
    HAL_Delay(5);
}
