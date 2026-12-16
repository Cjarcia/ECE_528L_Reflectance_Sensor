# ECE 528L Lab 4: Wireless Control

**Author:** Cristian Garcia
**Board:** TI MSP432P401R LaunchPad on the TI-RSLK MAX chassis
**Module:** Adafruit Bluefruit LE UART Friend

This lab adds a UART driver for the Adafruit BLE module on EUSCI_A3. A phone running the Bluefruit Connect app sends commands to the robot over BLE. The tasks check the UART signal on an oscilloscope and use the app's control pad to drive the motors.

---

## Hardware Connections

### Adafruit BLE UART module

| BLE Module | MSP432 LaunchPad |
|---|---|
| MOD | P1.6 |
| CTS | GND |
| TXO | P9.6 (UCA3RXD) |
| RXI | P9.7 (UCA3TXD) |
| VIN | 3.3V |
| RTS | Not connected |
| GND | GND |
| DFU | Not connected |

CTS has to be tied to GND. If it's left floating, the module never sends data to the MSP432.

### PMOD SWT (Task 6.1 Part B)

| PMOD SWT | MSP432 LaunchPad |
|---|---|
| SWT1 | P10.0 |
| SWT2 | P10.1 |
| SWT3 | P10.2 |
| SWT4 | P10.3 |
| Pin 5 | GND |
| Pin 6 | 3.3V |

### Oscilloscope (Task 6.1)

Channel 1 probe on **P9.7 (UCA3TXD)**, ground clip on **GND**.

---

## UART Configuration

The lab uses two UARTs:

| UART | Connected to | Pins | Baud | BRW |
|---|---|---|---|---|
| EUSCI_A0 | PC terminal (printf) | P1.2 / P1.3 | 115200 | 104 |
| EUSCI_A3 | Adafruit BLE module | P9.6 / P9.7 | 9600 | 1250 |

The BLE UART uses 8 data bits, no parity, 1 stop bit and LSB first, clocked from SMCLK (12 MHz).

$$N = \frac{12{,}000{,}000}{9600} = 1250$$

$$\text{Bit period} = \frac{1}{9600} = 104.2\ \mu s$$

One frame is 10 bits (start + 8 data + stop), which takes $10 \times 104.2\ \mu s = 1.04\ ms$.

**Note on the handout:** the combined `EUSCI_A3_UART_Init` listing on page 13 has `CTLW0 |= 0x2000`, which sets MSB first. Step 7 says to clear that bit, and step 7 is right. The driver here uses `CTLW0 &= ~0x2000`. The scope captures below confirm the bytes go out LSB first.

---

## Procedure Result

Sending `RGB LED GREEN` from the Bluefruit Connect UART screen turns the LaunchPad RGB LED green. `RGB LED OFF` turns it off. Each received command is also printed to the serial terminal.

<img src="images/procedure_bluefruit_uart.png" width="300" alt="Bluefruit Connect UART screen sending RGB LED GREEN and RGB LED OFF">

---

## Code Structure

All three tasks are in one `main.c`. Set `TASK` at the top and rebuild:

```c
#define TASK 1   // 1 = 6.1 Part A, 2 = 6.1 Part B, 3 = 6.2
```

| File | What changed |
|---|---|
| `main.c` | `Task_6_1_A`, `Select_UART_Byte`, `Task_6_1_B`, `Decode_Controller_Packet`, `Task_6_2` |
| `src/BLE_UART.c` | Added `BLE_UART_InPacket` |
| `inc/BLE_UART.h` | Added `BLE_UART_PACKET_SIZE` and the `BLE_UART_InPacket` prototype |

---

## Task 6.1: UART Protocol Verification with Oscilloscope

**Scope settings:** 1 V/div, 200 µs/div, trigger on the falling edge at 1.6 V, single-shot mode.

The UART line sits high when idle. Every frame starts with a **start bit (0)**, then sends **D0 to D7 with the least significant bit first**, then ends with a **stop bit (1)**.

On each image below:
- the cyan dashed lines mark the bit boundaries,
- the labels on top name each bit,
- the numbers under the trace give each bit's value,
- the pink arrow marks one bit period,
- the strip at the bottom shows the byte in binary and the order it goes out on the wire.

### Part A: Fixed byte transmission

`Task_6_1_A` sends 0xAA, 0x55, 0xFF and 0x00 in a loop, with a 100 ms delay after each byte.

```c
const uint8_t test_bytes[4] = {0xAA, 0x55, 0xFF, 0x00};

for (int i = 0; i < 4; i++)
{
    BLE_UART_OutChar(test_bytes[i]);
    Clock_Delay1ms(TX_DELAY_MS);
}
```

#### 0xAA (1010_1010)
![0xAA waveform](images/6_1A_0xAA.png)

D0 is 0, so it merges with the start bit into one low pulse twice as wide. After that the line alternates for D1 to D7.

#### 0x55 (0101_0101)
![0x55 waveform](images/6_1A_0x55.png)

Every bit flips, so this capture is a clean square wave. It's the easiest one to measure the bit period on.

#### 0xFF (1111_1111)
![0xFF waveform](images/6_1A_0xFF.png)

Only the start bit goes low. All eight data bits and the stop bit are high, so the line returns to idle right after the start bit.

#### 0x00 (0000_0000)
![0x00 waveform](images/6_1A_0x00.png)

The start bit and all eight data bits are low, so the line stays low for 9 bit periods (about 937 µs) before the stop bit.

#### Bit period

| | Value |
|---|---|
| Expected | $1 / 9600 = 104.2\ \mu s$ |
| Measured (cursors on one 0x55 pulse) | ___ µs |

### Part B: Byte selected by the PMOD SWT

`Task_6_1_B` reads the four switches and sends one byte based on which switch is on. If none or more than one switch is on, it sends 0x00. The pins are set as inputs with pull-down resistors, so a switch that's off always reads 0.

```c
PMOD_SWT_Init();
P10->REN |= 0x0F;    // enable resistors on P10.0 - P10.3
P10->OUT &= ~0x0F;   // select pull-down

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
```

| Active switch | Byte sent |
|---|---|
| SW1 | 0xAA |
| SW2 | 0x10 |
| SW3 | 0xF0 |
| SW4 | 0x0F |
| Any other combination | 0x00 |

#### SW1: 0xAA
![SW1 0xAA waveform](images/6_1B_SW1_0xAA.png)

The same shape as the Part A 0xAA capture.

#### SW2: 0x10 (0001_0000)
![SW2 0x10 waveform](images/6_1B_SW2_0x10.png)

Only bit 4 is set. The line stays low through D0 to D3, goes high for D4 alone, then goes low again for D5 to D7.

#### SW3: 0xF0 (1111_0000)
![SW3 0xF0 waveform](images/6_1B_SW3_0xF0.png)

The low nibble (all zeros) goes out first, so the line stays low for the start bit plus D0 to D3, then goes high for D4 to D7 and the stop bit.

#### SW4: 0x0F (0000_1111)
![SW4 0x0F waveform](images/6_1B_SW4_0x0F.png)

This is the mirror of 0xF0. After the start bit, D0 to D3 are high and D4 to D7 are low.

#### Other combination: 0x00
![Other combination 0x00 waveform](images/6_1B_Other_0x00.png)

The same shape as the Part A 0x00 capture.

**Bit order check:** 0xF0 and 0x0F appear "backwards" on the scope because D0 is sent first. If the UART were set to MSB first, the two waveforms would swap.

---

## Task 6.2: BLE Controller Arrow Button Motor Control

### Packet format

When an arrow is pressed or released on the Control Pad screen, Bluefruit Connect sends a 5-byte packet:

| Byte | Field | Value |
|---|---|---|
| 0 | Header | `'!'` (0x21) |
| 1 | Packet type | `'B'` (0x42), button |
| 2 | Button | `'5'` Up, `'6'` Down, `'7'` Left, `'8'` Right |
| 3 | State | `'1'` pressed, `'0'` released |
| 4 | Checksum | Not checked, but still read |

The packet has no line feed at the end, so `BLE_UART_InString` would wait forever for one. A separate reader was added.

### BLE_UART_InPacket

```c
int BLE_UART_InPacket(char *buffer_pointer)
{
    char character;

    // Skip anything until the start of a packet
    do
    {
        character = BLE_UART_InChar();
    } while (character != '!');

    buffer_pointer[0] = character;

    // Read type, button, state and checksum
    for (int i = 1; i < BLE_UART_PACKET_SIZE; i++)
    {
        buffer_pointer[i] = BLE_UART_InChar();
    }

    buffer_pointer[BLE_UART_PACKET_SIZE] = '\0';

    return BLE_UART_PACKET_SIZE;
}
```

The function discards bytes until it sees `'!'`, so every read starts at the beginning of a packet, even if the program started partway through one. It reads the checksum too, so that byte can't be mistaken for the start of the next packet.

### Decode_Controller_Packet

1. Check that byte 0 is `'!'` and byte 1 is `'B'`. Anything else is ignored.
2. If the state is `'0'` (released), call `Motor_Stop()` right away, whatever the button was.
3. If the state is `'1'` (pressed), pick the motor function from the button.

| Button | Pressed | Released |
|---|---|---|
| Up (`'5'`) | `Motor_Forward` at 30% | `Motor_Stop` |
| Down (`'6'`) | `Motor_Backward` at 30% | `Motor_Stop` |
| Left (`'7'`) | `Motor_Left` at 30% | `Motor_Stop` |
| Right (`'8'`) | `Motor_Right` at 30% | `Motor_Stop` |

The PWM period is 15000, so 30% duty cycle is $0.30 \times 15000 = 4500$.

The buttons and states are compared as characters (`'5'` is 0x35), not as the numbers 5 or 1. There are no blocking delays anywhere in the packet path. The motors keep the last command until a release packet stops them, so the robot stops as soon as the arrow is let go.

### Testing

1. Set `#define TASK 3`, then build and flash.
2. In Bluefruit Connect, connect to the module and open Controller → Control Pad.
3. Hold each arrow and check the direction, then let go and check that the robot stops.
4. The serial terminal prints each decoded button, for example `Up pressed: FORWARD` and `Button 5 released: STOP`.

---

## Running the Project

1. Import the `BLE_UART` project into Code Composer Studio.
2. Set `TASK` in `main.c`.
3. Build, then flash `BLE_UART.out`.
4. Open a serial terminal on the XDS110 Application/User UART port at 115200 baud, 8N1.
5. Make sure the robot has batteries before running Task 6.2.
