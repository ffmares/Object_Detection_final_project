/**
 * @file main.c
 * @brief Main source code for the ADC program.
 *
 * This file contains the main entry point for the ADC program.
 * The active controller (Controller_2) slows near obstacles and cruises when clear.
 *
 * It interfaces the following peripherals using the ADC14 module to demonstrate object detection:
 *  - Three Sharp GP2Y0A21YK0F Analog Distance Sensor (10-80cm)
 *
 * Timers are used in this lab:
 *  - SysTick:  Used to generate periodic interrupts at a specified rate (100 Hz)
 *  - Timer A0: Used to generate PWM signals that will be used to drive the DC motors
 *  - Timer A1: Used to generate periodic interrupts at a specified rate (2 kHz)
 *
 * @author Feranmi Falodun, Brendan Tran
 *
 */

#include <stdint.h>
#include <stdio.h>
#include "msp.h"
#include "inc/Clock.h"
#include "inc/CortexM.h"
#include "inc/GPIO.h"
#include "inc/EUSCI_A0_UART.h"
#include "inc/Motor.h"
#include "inc/SysTick_Interrupt.h"
#include "inc/Timer_A1_Interrupt.h"
#include "inc/LPF.h"
#include "inc/Analog_Distance_Sensors.h"

//#define CONTROLLER_1    1
#define CONTROLLER_2    1
//#define CONTROLLER_3    1

// Print ADC counts and distances over UART while normal control continues.
#define ADC_TELEMETRY_ACTIVE 1

// Uncomment to suppress motor commands during bench testing.
//#define DEBUG_ACTIVE    1

#if (defined(CONTROLLER_1) + defined(CONTROLLER_2) + defined(CONTROLLER_3)) != 1
#error "Define exactly one controller."
#endif

// Initialize constant distance values (in mm)
#define TOO_CLOSE_DISTANCE  200
#define TOO_FAR_DISTANCE    400
#define DESIRED_DISTANCE    250

// Initialize constant PWM duty cycle values for the motors
#define PWM_NOMINAL         2500
#define PWM_SWING           1000
#define PWM_MIN             (PWM_NOMINAL - PWM_SWING)
#define PWM_MAX             (PWM_NOMINAL + PWM_SWING)
#define PWM_SLOW_MIN        600
#define PWM_SLOW_MAX        1500

// Latest raw 14-bit ADC counts, published by the sampling interrupt.
volatile uint32_t Raw_ADC_Left;
volatile uint32_t Raw_ADC_Center;
volatile uint32_t Raw_ADC_Right;

// Declare global variables used to store filtered distance values from the Analog Distance Sensor
uint32_t Filtered_Distance_Left;
uint32_t Filtered_Distance_Center;
uint32_t Filtered_Distance_Right;

// Declare global variables used to store converted distance values from the Analog Distance Sensor
volatile int32_t Converted_Distance_Left;
volatile int32_t Converted_Distance_Center;
volatile int32_t Converted_Distance_Right;

// Declare global variable used to store the amount of error
int32_t Error;

// Proportional Controller Gain
int32_t Kp = 4;

// Initialize set point to 250 mm
int32_t Set_Point = 250;

// Declare global variables used to update PWM duty cycle values for the motors
int32_t Duty_Cycle_Left;
int32_t Duty_Cycle_Right;

/**
 * @brief This function enables ADC14 and samples the three Analog Distance Sensors.
 *
 * This function enables the ADC14 module and samples data from three Analog Distance Sensors (A17, A14, and A16).
 * It applies a low-pass filter to the raw sensor values and then calibrates them to obtain converted distance values.
 * The converted distance values are used for distance control and may be optionally printed if debug mode is active.
 *
 * @param None
 *
 * @return None
 */
void Sample_Analog_Distance_Sensor()
{
    // Declare local variables for the Sharp GP2Y0A21YK0F Analog Distance Sensors
    // before passing their addresses
    uint32_t Raw_A17;
    uint32_t Raw_A14;
    uint32_t Raw_A16;

    // Start conversion of Analog Distance Sensor raw values
    Analog_Distance_Sensor_Start_Conversion(&Raw_A17, &Raw_A14, &Raw_A16);

    Raw_ADC_Left = Raw_A16;
    Raw_ADC_Center = Raw_A14;
    Raw_ADC_Right = Raw_A17;

    // Apply low-pass filter to raw values
    Filtered_Distance_Right = LPF_Calc(Raw_A17);
    Filtered_Distance_Center = LPF_Calc2(Raw_A14);
    Filtered_Distance_Left = LPF_Calc3(Raw_A16);

    // Convert filtered distance values using the calibration formula
    Converted_Distance_Left = Analog_Distance_Sensor_Calibrate(Filtered_Distance_Left);
    Converted_Distance_Center = Analog_Distance_Sensor_Calibrate(Filtered_Distance_Center);
    Converted_Distance_Right = Analog_Distance_Sensor_Calibrate(Filtered_Distance_Right);
}

/**
 * @brief This function updates the PWM duty cycle values for the motors based on the measured distance values.
 *
 * This function calculates the error between the measured distances of the left and right sensors
 * and adjusts the motor duty cycles to maintain a desired distance. It also ensures that the
 * duty cycles remain within the defined range before conversion to motor PWM values.
 * Signed arithmetic prevents negative corrections from wrapping. Used for wall following.
 *
 * @param None
 *
 * @return None
 */
void Controller_1()
{
    // Check if both the left and right distance sensor readings are greater than the desired distance
    if ((Converted_Distance_Left > DESIRED_DISTANCE) && (Converted_Distance_Right > DESIRED_DISTANCE))
    {
        // Calculate the set point as the average of the left and right sensor distance readings
        Set_Point = (Converted_Distance_Left + Converted_Distance_Right) / 2;
    }
    else
    {
        // If at least one distance sensor reading is below the desired distance, assign the set point to the desired distance
        Set_Point = DESIRED_DISTANCE;
    }

    // Calculate the error based on the sensor readings
    if (Converted_Distance_Left < Converted_Distance_Right)
    {
        Error = Converted_Distance_Left - Set_Point;
    }
    else
    {
        Error = Set_Point - Converted_Distance_Right;
    }

    // Calculate the new duty cycle for the right motor based on the error and proportional constant (Kp)
    Duty_Cycle_Right = PWM_NOMINAL + (Kp * Error);

    // Calculate the new duty cycle for the left motor based on the error and proportional constant (Kp)
    Duty_Cycle_Left  = PWM_NOMINAL - (Kp * Error);

    // Ensure that the duty cycle for the right motor does not go below the minimum PWM value
    if (Duty_Cycle_Right < PWM_MIN) Duty_Cycle_Right = PWM_MIN;

    // Ensure that the duty cycle for the right motor does not exceed the maximum PWM value
    if (Duty_Cycle_Right > PWM_MAX) Duty_Cycle_Right = PWM_MAX;

    // Ensure that the duty cycle for the left motor does not go below the minimum PWM value
    if (Duty_Cycle_Left  < PWM_MIN) Duty_Cycle_Left  = PWM_MIN;

    // Ensure that the duty cycle for the left motor does not exceed the maximum PWM value
    if (Duty_Cycle_Left  > PWM_MAX) Duty_Cycle_Left  = PWM_MAX;

#ifndef DEBUG_ACTIVE
    // Apply the updated PWM duty cycle values to the motors
    Motor_Forward(Duty_Cycle_Left, Duty_Cycle_Right);
#endif
}

/**
 * @brief Clamp a signed PWM command before passing it to the motor driver.
 * @param duty Requested PWM timer counts.
 * @return PWM timer counts between zero and PWM_SLOW_MAX.
 */
static uint16_t Slow_Duty(int32_t duty)
{
    if (duty < 0) return 0;
    if (duty > PWM_SLOW_MAX) return PWM_SLOW_MAX;
    return (uint16_t)duty;
}

/**
 * @brief Drive straight, slowing as the nearest IR obstacle approaches.
 *
 * Stop at or below 250 mm. Between 250 and 400 mm, increase the PWM
 * command linearly from PWM_SLOW_MIN toward PWM_NOMINAL as clearance
 * increases. At or above 400 mm, cruise at PWM_NOMINAL.
 * All three sensors participate; the nearest reading determines speed.
 * DEBUG_ACTIVE suppresses motor commands.
 */
void Controller_2(void)
{
    int32_t left = Converted_Distance_Left;
    int32_t center = Converted_Distance_Center;
    int32_t right = Converted_Distance_Right;
    int32_t nearest = center;
    int32_t speed;

    if (left < nearest) nearest = left;
    if (right < nearest) nearest = right;
    if (nearest <= DESIRED_DISTANCE)
    {
        Duty_Cycle_Left = 0;
        Duty_Cycle_Right = 0;
#ifndef DEBUG_ACTIVE
        Motor_Stop();
#endif
        return;
    }

    if (nearest >= TOO_FAR_DISTANCE)
    {
        speed = PWM_NOMINAL;
    }
    else
    {
        speed = PWM_SLOW_MIN
              + (PWM_NOMINAL - PWM_SLOW_MIN) * (nearest - DESIRED_DISTANCE)
              / (TOO_FAR_DISTANCE - DESIRED_DISTANCE);
    }
    Duty_Cycle_Left = speed;
    Duty_Cycle_Right = speed;
#ifndef DEBUG_ACTIVE
    Motor_Forward((uint16_t)Duty_Cycle_Left, (uint16_t)Duty_Cycle_Right);
#endif
}

/**
 * @brief Reverse slowly when any front-facing sensor detects less than 200 mm.
 *
 * Continue reversing until all three readings reach at least 250 mm, then
 * stop. This hysteresis avoids repeated starts at the 200 mm threshold.
 * DEBUG_ACTIVE suppresses motor commands.
 * @param None
 * @return None
 */
void Controller_3(void)
{
    static uint8_t reversing = 0;
    int32_t nearest = Converted_Distance_Center;
    int32_t left = Converted_Distance_Left;
    int32_t right = Converted_Distance_Right;

    if (left < nearest) nearest = left;
    if (right < nearest) nearest = right;
    if (nearest < TOO_CLOSE_DISTANCE) reversing = 1;
    else if (nearest >= DESIRED_DISTANCE) reversing = 0;

    if (reversing)
    {
        Duty_Cycle_Left = Slow_Duty(PWM_SLOW_MIN + Kp * (DESIRED_DISTANCE - nearest));
        Duty_Cycle_Right = Duty_Cycle_Left;
#ifndef DEBUG_ACTIVE
        Motor_Backward(Duty_Cycle_Left, Duty_Cycle_Right);
#endif
    }
    else
    {
        Duty_Cycle_Left = 0;
        Duty_Cycle_Right = 0;
#ifndef DEBUG_ACTIVE
        Motor_Stop();
#endif
    }
}


/**
 * @brief This function is the handler for the SysTick periodic interrupt with a rate of 100 Hz.
 *
 * The SysTick_Handler generates a periodic interrupt that calls a specific controller function based on the selected
 * active configuration. Only one of the options can be defined at a time: CONTROLLER_1, CONTROLLER_2, or CONTROLLER_3.
 *
 * @param None
 *
 * @return None
 */
void SysTick_Handler(void)
{
#if defined(CONTROLLER_1)
    Controller_1();
#elif defined(CONTROLLER_2)
    Controller_2();
#elif defined(CONTROLLER_3)
    Controller_3();
#endif
}

/**
 * @brief User-defined function executed by Timer A1 using a periodic interrupt at a rate of 2 kHz.
 *
 * The Timer_A1_Periodic_Task function generates a periodic interrupt with a rate of 2 kHz. It samples the
 * distance values measured by three Sharp GP2Y0A21YK0F analog distance sensors.
 *
 * @param None
 *
 * @return None
 */
void Timer_A1_Periodic_Task(void)
{
    Sample_Analog_Distance_Sensor();
}

/**
 * @brief Initialize sensors, filters and motors before enabling periodic control.
 * @return Does not return.
 */
int main(void)
{
    // Declare local variables for the Sharp GP2Y0A21YK0F Analog Distance Sensors
    // before passing their addresses
    uint32_t Raw_A17;
    uint32_t Raw_A14;
    uint32_t Raw_A16;

    // Initialize the 48 MHz Clock
    Clock_Init48MHz();

    // Ensure that interrupts are disabled during initialization
    DisableInterrupts();

    // Initialize EUSCI_A0_UART to use the printf function
    EUSCI_A0_UART_Init_Printf();

    // Initialize the DC motors
    Motor_Init();

    // Initialize motor duty cycle values
    Duty_Cycle_Left  = PWM_NOMINAL;
    Duty_Cycle_Right = PWM_NOMINAL;

    // Initialize the Analog Distance Sensor using the ADC14 module
    Analog_Distance_Sensor_Init();

    // Start conversion of Analog Distance Sensor raw values
    Analog_Distance_Sensor_Start_Conversion(&Raw_A17, &Raw_A14, &Raw_A16);

    // Initialize low-pass filters for the Analog Distance Sensor
    LPF_Init(Raw_A17, 64);
    LPF_Init2(Raw_A14, 64);
    LPF_Init3(Raw_A16, 64);

    // Publish initial distances before either periodic interrupt can run.
    Sample_Analog_Distance_Sensor();

    // Initialize SysTick periodic interrupt with a rate of 100 Hz
    SysTick_Interrupt_Init(SYSTICK_INT_NUM_CLK_CYCLES, SYSTICK_INT_PRIORITY);

    // Initialize Timer A1 with interrupts enabled and an interrupt rate of 2 kHz
    Timer_A1_Interrupt_Init(&Timer_A1_Periodic_Task, TIMER_A1_INT_CCR0_VALUE);

    // Enable the interrupts used by Timer A1 and other modules
    EnableInterrupts();

    while(1)
    {
#if defined(ADC_TELEMETRY_ACTIVE) || defined(DEBUG_ACTIVE)
        uint32_t raw_left, raw_center, raw_right;
        int32_t distance_left, distance_center, distance_right;

        // This foreground loop runs with interrupts enabled. Copy one complete
        // sample before printing; never block UART output inside an ISR.
        DisableInterrupts();
        raw_left = Raw_ADC_Left;
        raw_center = Raw_ADC_Center;
        raw_right = Raw_ADC_Right;
        distance_left = Converted_Distance_Left;
        distance_center = Converted_Distance_Center;
        distance_right = Converted_Distance_Right;
        EnableInterrupts();

        printf("ADC raw L(A16)=%lu C(A14)=%lu R(A17)=%lu | "
               "Distance mm L=%ld C=%ld R=%ld\n",
               (unsigned long)raw_left, (unsigned long)raw_center,
               (unsigned long)raw_right, (long)distance_left,
               (long)distance_center, (long)distance_right);
        // Print a snapshot about ten times per second, not every ADC sample.
        Clock_Delay1ms(100);
#endif
    }
}
