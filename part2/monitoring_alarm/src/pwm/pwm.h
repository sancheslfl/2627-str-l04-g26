#ifndef PWM_OUTPUT_H
#define PWM_OUTPUT_H

#define PWM_DEFAULT_PERIOD_US 1000

bool pwm_output_init(void);

void pwm_set_rgb(float r, float g, float b);
void pwm_set_buzzer(int period_us, float duty_cycle);

#endif