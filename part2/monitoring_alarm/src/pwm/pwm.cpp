#include "PwmOut.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "pwm.h"

static mbed::PwmOut led_r(p23);
static mbed::PwmOut led_g(p24);
static mbed::PwmOut led_b(p25);
static mbed::PwmOut buzzer(p26);

static SemaphoreHandle_t pwm_mutex;

static int current_period_us = PWM_DEFAULT_PERIOD_US;

// RGB LED is active-low: duty cycle 1 means off
static float red_duty = 1.0f;
static float green_duty = 1.0f;
static float blue_duty = 1.0f;

bool pwm_output_init(void)
{
    pwm_mutex = xSemaphoreCreateMutex();

    if (pwm_mutex == NULL)
        return false;

    buzzer.period_us(current_period_us);
    buzzer.write(0.0f);

    led_r.write(red_duty);
    led_g.write(green_duty);
    led_b.write(blue_duty);

    return true;
}

void pwm_set_rgb(float r, float g, float b)
{
    xSemaphoreTake(pwm_mutex, portMAX_DELAY);

    red_duty = r;
    green_duty = g;
    blue_duty = b;

    led_r.write(r);
    led_g.write(g);
    led_b.write(b);

    xSemaphoreGive(pwm_mutex);
}

void pwm_set_buzzer(int period_us, float duty_cycle)
{
    xSemaphoreTake(pwm_mutex, portMAX_DELAY);

    if (current_period_us != period_us) {
        buzzer.period_us(period_us);
        current_period_us = period_us;

        // Restore RGB duty cycles after changing the shared period
        led_r.write(red_duty);
        led_g.write(green_duty);
        led_b.write(blue_duty);
    }

    buzzer.write(duty_cycle);

    xSemaphoreGive(pwm_mutex);
}