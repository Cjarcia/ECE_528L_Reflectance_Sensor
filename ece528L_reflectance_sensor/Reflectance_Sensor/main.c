/**
 * @file main.c
 * @brief Main source code for the Reflectance Sensor program.
 *
 * Reads the 8-channel QTRX reflectance sensor array, prints the value in
 * binary on the serial terminal, and shows the detected line maze
 * possibility using LED1 and the RGB LED.
 *
 * @author Cristian Garcia
 */

#include <stdint.h>
#include <stdio.h>
#include "msp.h"
#include "inc/Clock.h"
#include "inc/GPIO.h"
#include "inc/EUSCI_A0_UART.h"
#include "inc/Print_Binary.h"
#include "inc/Reflectance_Sensor.h"

// Line maze possibilities (sensor bit 7 = leftmost on the printout)
#define CENTER          0x18    // 0001_1000
#define SLIGHTLY_LEFT   0x1C    // 0001_1100
#define SLIGHTLY_RIGHT  0x38    // 0011_1000
#define FAR_LEFT        0x01    // 0000_0001
#define FAR_RIGHT       0x80    // 1000_0000
#define LEFT_TURN       0xF8    // 1111_1000
#define RIGHT_TURN      0x1F    // 0001_1111
#define T_INTERSECTION  0xFF    // 1111_1111
#define DEAD_END        0x00    // 0000_0000

/**
 * @brief Shows which line maze possibility was detected using LED1 and the RGB LED.
 *
 * Possibility                 Value        LED1   RGB LED
 * Center                      0001_1000    Off    Green
 * Slightly Left from Center   0001_1100    Off    Yellow
 * Slightly Right from Center  0011_1000    Off    Pink
 * Far Left from Center        0000_0001    Off    White
 * Far Right from Center       1000_0000    Off    Sky Blue
 * Left Turn                   1111_1000    On     White
 * Right Turn                  0001_1111    On     Sky Blue
 * T-Intersection              1111_1111    Off    Blue
 * Dead End                    0000_0000    Off    Red
 * Default                     ---          Off    Off
 *
 * @param reflectance_sensor_data 8-bit value returned by Reflectance_Sensor_Read
 *
 * @return None
 */
void Detect_Line_Position(uint8_t reflectance_sensor_data)
{
    switch (reflectance_sensor_data)
    {
        case CENTER:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_GREEN);
            break;

        case SLIGHTLY_LEFT:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_YELLOW);
            break;

        case SLIGHTLY_RIGHT:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_PINK);
            break;

        case FAR_LEFT:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_WHITE);
            break;

        case FAR_RIGHT:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_SKY_BLUE);
            break;

        case LEFT_TURN:
            LED1_Output(RED_LED_ON);
            LED2_Output(RGB_LED_WHITE);
            break;

        case RIGHT_TURN:
            LED1_Output(RED_LED_ON);
            LED2_Output(RGB_LED_SKY_BLUE);
            break;

        case T_INTERSECTION:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_BLUE);
            break;

        case DEAD_END:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_RED);
            break;

        default:
            LED1_Output(RED_LED_OFF);
            LED2_Output(RGB_LED_OFF);
            break;
    }
}

int main(void)
{


    // Initialize the 48 MHz Clock
    Clock_Init48MHz();

    // Initialize the built-in red LED and the RGB LED (both off by default)
    LED1_Init();
    LED2_Init();
    LED1_Output(RED_LED_OFF);
    LED2_Output(RGB_LED_OFF);

    // Initialize the EUSCI_A0_UART module for printf
    EUSCI_A0_UART_Init_Printf();

    // Initialize the 8-channel QTRX reflectance sensor array
    Reflectance_Sensor_Init();


    while (1)
    {
        // Sample the sensors 1000 us after releasing them
        uint8_t reflectance_sensor_data = Reflectance_Sensor_Read(1000);

        printf("Line Sensor: ");
        Print_Binary(reflectance_sensor_data);

        Detect_Line_Position(reflectance_sensor_data);

        Clock_Delay1ms(100);
    }
}
