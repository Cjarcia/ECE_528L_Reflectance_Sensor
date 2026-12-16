/**
 * @file main.c
 * @brief Main source code for the Lab 4 tasks (Wireless Control).
 *
 * Set TASK below to choose which program runs:
 *   1 = Task 6.1 Part A: fixed byte transmission (0xAA, 0x55, 0xFF, 0x00)
 *   2 = Task 6.1 Part B: PMOD SWT selects the byte that is transmitted
 *   3 = Task 6.2:        Bluefruit Controller arrow buttons drive the motors
 *
 * UART settings for EUSCI_A3: 9600 baud, 8 data bits, no parity, 1 stop bit, LSB first.
 * Bit period = 1 / 9600 = 104.17 us. One frame (start + 8 data + stop) = 1.04 ms.
 *
 * @author Cristian Garcia
 */

#include "msp.h"
#include <stdint.h>
#include <stdio.h>
#include <math.h>

#include "inc/Clock.h"
#include "inc/CortexM.h"
#include "inc/GPIO.h"
#include "inc/EUSCI_A0_UART.h"
#include "inc/Motor.h"
#include "inc/BLE_UART.h"

// Select the task to run: 1 = 6.1A, 2 = 6.1B, 3 = 6.2
#define TASK 3

// PWM period is 15000, so 30% duty cycle = 0.30 * 15000 = 4500
#define PWM_30_PERCENT 4500

// Delay between UART bytes so the oscilloscope can capture each frame
#define TX_DELAY_MS 100

// Controller packet constants (Bluefruit Connect)
#define PACKET_HEADER    '!'   // 0x21
#define PACKET_BUTTON    'B'   // 0x42
#define BUTTON_UP        '5'
#define BUTTON_DOWN      '6'
#define BUTTON_LEFT      '7'
#define BUTTON_RIGHT     '8'
#define BUTTON_PRESSED   '1'
#define BUTTON_RELEASED  '0'

/**
 * @brief Task 6.1 Part A. Transmits 0xAA, 0x55, 0xFF and 0x00 over EUSCI_A3
 *        in a loop, with a short delay after each byte.
 *
 * Probe P9.7 (UCA3TXD) and GND. Set the scope to about 200 us/div and trigger
 * on the falling edge (the start bit), single-shot mode.
 *
 * @return None (never returns)
 */
void Task_6_1_A(void)
{
    const uint8_t test_bytes[4] = {0xAA, 0x55, 0xFF, 0x00};

    while (1)
    {
        for (int i = 0; i < 4; i++)
        {
            BLE_UART_OutChar(test_bytes[i]);
            printf("Sent: 0x%02X\n", test_bytes[i]);
            Clock_Delay1ms(TX_DELAY_MS);
        }
    }
}

/**
 * @brief Converts the PMOD SWT switch state into the byte to transmit.
 *
 * Exactly one switch on selects a byte. Any other combination (none on,
 * or more than one on) returns 0x00.
 *
 * @param switch_state 4-bit value, Bit 0 = SW1 ... Bit 3 = SW4 (1 = ON)
 *
 * @return The UART byte selected by the switches
 */
uint8_t Select_UART_Byte(uint8_t switch_state)
{
    switch (switch_state & 0x0F)
    {
        case 0x01: return 0xAA;   // SW1 only
        case 0x02: return 0x10;   // SW2 only
        case 0x04: return 0xF0;   // SW3 only
        case 0x08: return 0x0F;   // SW4 only
        default:   return 0x00;   // any other combination
    }
}

/**
 * @brief Task 6.1 Part B. Reads the PMOD SWT switches and transmits one byte
 *        over EUSCI_A3 based on the active switch, with a short delay after each.
 *
 * @return None (never returns)
 */
void Task_6_1_B(void)
{
    PMOD_SWT_Init();

    // Enable pull-down resistors on P10.0 - P10.3 (REN = 1, OUT = 0)
    P10->REN |= 0x0F;
    P10->OUT &= ~0x0F;

    while (1)
    {
        uint8_t switch_state = Get_PMOD_SWT_Status();
        uint8_t tx_byte = Select_UART_Byte(switch_state);

        BLE_UART_OutChar(tx_byte);
        printf("Switches: 0x%X  Sent: 0x%02X\n", switch_state, tx_byte);

        Clock_Delay1ms(TX_DELAY_MS);
    }
}

/**
 * @brief Decodes a 5-byte Bluefruit Controller button packet and drives the
 *        motors. Any release stops both motors right away.
 *
 * Packet format: [0] '!'  [1] 'B'  [2] button '5'-'8'  [3] state '1'/'0'  [4] checksum
 *
 * @param BLE_UART_Buffer Buffer holding the packet read by BLE_UART_InPacket
 *
 * @return None
 */
void Decode_Controller_Packet(char BLE_UART_Buffer[])
{
    // Check that this is a valid button packet
    if (BLE_UART_Buffer[0] != PACKET_HEADER || BLE_UART_Buffer[1] != PACKET_BUTTON)
    {
        printf("Invalid packet\n");
        return;
    }

    char button = BLE_UART_Buffer[2];
    char state  = BLE_UART_Buffer[3];

    // Any released button stops the robot
    if (state == BUTTON_RELEASED)
    {
        Motor_Stop();
        printf("Button %c released: STOP\n", button);
        return;
    }

    if (state != BUTTON_PRESSED)
    {
        printf("Unknown state %c\n", state);
        return;
    }

    switch (button)
    {
        case BUTTON_UP:
            Motor_Forward(PWM_30_PERCENT, PWM_30_PERCENT);
            printf("Up pressed: FORWARD\n");
            break;

        case BUTTON_DOWN:
            Motor_Backward(PWM_30_PERCENT, PWM_30_PERCENT);
            printf("Down pressed: BACKWARD\n");
            break;

        case BUTTON_LEFT:
            Motor_Left(PWM_30_PERCENT, PWM_30_PERCENT);
            printf("Left pressed: ROTATE LEFT\n");
            break;

        case BUTTON_RIGHT:
            Motor_Right(PWM_30_PERCENT, PWM_30_PERCENT);
            printf("Right pressed: ROTATE RIGHT\n");
            break;

        default:
            // Other Control Pad buttons (1-4) are ignored
            printf("Button %c not used\n", button);
            break;
    }
}

/**
 * @brief Task 6.2. Reads Controller packets from the BLE module and drives
 *        the robot. No blocking delays are used while handling a packet.
 *
 * @return None (never returns)
 */
void Task_6_2(void)
{
    char BLE_UART_Buffer[BLE_UART_BUFFER_SIZE] = {0};

    Motor_Stop();

    while (1)
    {
        BLE_UART_InPacket(BLE_UART_Buffer);
        Decode_Controller_Packet(BLE_UART_Buffer);
    }
}

int main(void)
{
    // Ensure that interrupts are disabled during initialization
    DisableInterrupts();

    // Initialize the 48 MHz Clock
    Clock_Init48MHz();

    // Initialize the RGB LED on the MSP432 microcontroller
    LED2_Init();

    // Initialize the EUSCI_A0_UART module (printf to PC at 115200)
    EUSCI_A0_UART_Init_Printf();

    // Initialize the Adafruit Bluefruit LE UART Friend module (9600)
    BLE_UART_Init();

    // Initialize the DC motors
    Motor_Init();

    // Enable the interrupts used by the modules
    EnableInterrupts();

    // Short delay, then reset the BLE module (leaves it in DATA mode)
    Clock_Delay1ms(1000);
    BLE_UART_Reset();
    Clock_Delay1ms(1000);

#if TASK == 1
    printf("Task 6.1 Part A: fixed bytes\n");
    Task_6_1_A();
#elif TASK == 2
    printf("Task 6.1 Part B: PMOD SWT byte select\n");
    Task_6_1_B();
#else
    printf("Task 6.2: Controller arrow buttons\n");
    Task_6_2();
#endif

    while (1);
}
