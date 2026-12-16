# ECE 528L Lab 2: Reflectance Sensor

**Author:** Cristian Garcia
**Board:** TI MSP432P401R LaunchPad on the TI-RSLK MAX chassis
**Sensor:** Pololu 8-Channel QTRX Reflectance Sensor Array

This lab reads the 8-channel QTRX reflectance sensor array with GPIO. It prints the 8-bit reading to the serial terminal in binary, and shows which line maze position was detected using LED1 and the RGB LED.

---

## Pre-Lab

### 1. What a reflectance sensor consists of

Each sensor is an infrared LED paired with a phototransistor. The LED shines IR light at the surface, and the phototransistor measures how much reflects back. The QTRX array has **8 sensors** and operates from **2.9 V to 5.5 V**. On the TI-RSLK MAX it runs from 5 V.

### 2. Control pins

The IR LEDs are enabled by the **CTRL ODD** and **CTRL EVEN** pins. Both are pulled up on the sensor board, so if nothing drives them, they sit high and the IR LEDs are on.

| Control pin | MSP432 pin |
|---|---|
| CTRL EVEN | P5.3 |
| CTRL ODD | P9.2 |

### 3. P5_0_and_P9_7_Init

```c
/**
 * @brief Configures P5.0 and P9.7 as output GPIO pins and sets both to 0.
 */
void P5_0_and_P9_7_Init()
{
    // P5.0: GPIO function, output, start low
    P5->SEL0 &= ~0x01;
    P5->SEL1 &= ~0x01;
    P5->DIR  |=  0x01;
    P5->OUT  &= ~0x01;

    // P9.7: GPIO function, output, start low
    P9->SEL0 &= ~0x80;
    P9->SEL1 &= ~0x80;
    P9->DIR  |=  0x80;
    P9->OUT  &= ~0x80;
}
```

### 4. Print_Binary

The full program is in `print_binary.c`. The function prints bits 7 down to 0, with an underscore after bit 4.

```c
void Print_Binary(uint8_t value_to_convert)
{
    if (value_to_convert == 0)
    {
        printf("Binary: 0000_0000\n");
        return;
    }

    printf("Binary: ");

    // Print from bit 7 (MSB) down to bit 0 (LSB)
    for (int i = 7; i >= 0; i--)
    {
        printf("%d", (value_to_convert >> i) & 0x01);

        // Underscore after the upper 4 bits
        if (i == 4)
        {
            printf("_");
        }
    }

    printf("\n");
}
```

Output:

```
Decimal: 170
Binary: 1010_1010
```

**Reference:** Pololu, QTRX-MD-08RC Reflectance Sensor Array product page (pololu.com/product/4348).

---

## Sensor Pinout

| QTRX Sensor Array | MSP432 Pin |
|---|---|
| Output 0 – 7 | P7.0 – P7.7 |
| CTRL EVEN | P5.3 |
| CTRL ODD | P9.2 |
| VCC | 5V |
| GND | GND |

The sensor plugs into the female header under the chassis, so no jumper wires are needed. The chassis **Power** button has to be on to supply its 5 V.

---

## Driver

### Reflectance_Sensor_Init

1. Sets P5.3 and P9.2 as output GPIO pins.
2. Turns both off, so the IR LEDs start off.
3. Sets P7.0 – P7.7 as input GPIO pins.

### Reflectance_Sensor_Read(time)

```c
uint8_t Reflectance_Sensor_Read(uint32_t time)
{
    // Turn on the even and odd IR LEDs
    P5->OUT |= 0x08;
    P9->OUT |= 0x04;

    // Make P7.0 - P7.7 outputs and drive them high to charge the capacitors
    P7->DIR |= 0xFF;
    P7->OUT |= 0xFF;

    // Wait 10 us for the sensor outputs to rise
    Clock_Delay1us(10);

    // Make P7.0 - P7.7 inputs so the capacitors start to discharge
    P7->DIR &= ~0xFF;

    // Wait the sample time
    Clock_Delay1us(time);

    // Read all 8 sensors at once
    uint8_t reflectance_value = P7->IN;

    // Turn off the even and odd IR LEDs
    P5->OUT &= ~0x08;
    P9->OUT &= ~0x04;

    return reflectance_value;
}
```

Each sensor output is charged high, then released. A white surface reflects more IR light, so the phototransistor drains the capacitor quickly and the pin reads **0**. A black surface reflects little light, so the capacitor drains slowly and the pin still reads **1**. `main` samples 1000 µs after release.

---

## Task: Detect_Line_Position

`Detect_Line_Position` uses a switch-case on the sensor value to set LED1 and the RGB LED. Both LEDs are off by default.

| Line maze position | Sensor value | LED1 | RGB LED |
|---|---|---|---|
| Center | 0001_1000 | Off | Green |
| Slightly Left from Center | 0001_1100 | Off | Yellow |
| Slightly Right from Center | 0011_1000 | Off | Pink |
| Far Left from Center | 0000_0001 | Off | White |
| Far Right from Center | 1000_0000 | Off | Sky Blue |
| Left Turn | 1111_1000 | On | White |
| Right Turn | 0001_1111 | On | Sky Blue |
| T-Intersection | 1111_1111 | Off | Blue |
| Dead End | 0000_0000 | Off | Red |
| Anything else | --- | Off | Off |

```c
void Detect_Line_Position(uint8_t reflectance_sensor_data)
{
    switch (reflectance_sensor_data)
    {
        case CENTER:         LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_GREEN);    break;
        case SLIGHTLY_LEFT:  LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_YELLOW);   break;
        case SLIGHTLY_RIGHT: LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_PINK);     break;
        case FAR_LEFT:       LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_WHITE);    break;
        case FAR_RIGHT:      LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_SKY_BLUE); break;
        case LEFT_TURN:      LED1_Output(RED_LED_ON);  LED2_Output(RGB_LED_WHITE);    break;
        case RIGHT_TURN:     LED1_Output(RED_LED_ON);  LED2_Output(RGB_LED_SKY_BLUE); break;
        case T_INTERSECTION: LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_BLUE);     break;
        case DEAD_END:       LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_RED);      break;
        default:             LED1_Output(RED_LED_OFF); LED2_Output(RGB_LED_OFF);      break;
    }
}
```

The main loop reads the sensor, prints the value, calls `Detect_Line_Position`, and waits 100 ms.

---

## Results

Bit 7 is the leftmost digit printed and bit 0 is the rightmost.

| Position | Expected | Measured | Match |
|---|---|---|---|
| Center | 0001_1000 | 0001_1000 | Yes |
| T-Intersection | 1111_1111 | 1111_1111 | Yes |
| Dead End | 0000_0000 | 0000_0000 | Yes |
| Left Turn | 1111_1000 | 1111_1000 | Yes |
| Right Turn | 0001_1111 | 0111_1111 | Close |
| Left of Center | 0001_1100 | 0000_1100 | Close |
| Right of Center | 0011_1000 | 0110_0000 | Close |

The "Close" readings had the line under the right group of sensors, but the robot wasn't placed in exactly the handout's position. Since `Detect_Line_Position` only matches exact values, those readings fall to the default case and the LEDs stay off.

### Center
![Center reading 0001_1000](images/center.png)

The line sits under the two middle sensors (bits 4 and 3).

### T-Intersection
![T-Intersection reading 1111_1111](images/t_intersection.png)

All eight sensors are over the crossing line.

![T-Intersection second reading 1111_1111](images/t_intersection_2.png)

A second capture at the T-intersection, with the same result.

### Dead End
![Dead End reading 0000_0000](images/dead_end.png)

The robot is past the end of the line, so every sensor sees white.

### Left Turn
![Left Turn reading 1111_1000](images/left_turn.png)

The five left sensors (bits 7 to 3) see the line turning left.

### Right Turn
![Right Turn reading 0111_1111](images/right_turn.png)

Seven sensors on the right side see the line. The expected value is 0001_1111 (five sensors). The robot was sitting a little too far over the turn, so two extra sensors picked up the tape.

### Left of Center
![Left of Center reading 0000_1100](images/left_of_center.png)

The line is under bits 3 and 2, right of the middle on the printout, which means the robot is left of the line. This sits between Center (0001_1000) and Slightly Left (0001_1100).

### Right of Center
![Right of Center reading 0110_0000](images/right_of_center.png)

The line is under bits 6 and 5, so the robot is right of the line. This sits between Slightly Right (0011_1000) and Far Right (1000_0000).

---

## Files

| File | Purpose |
|---|---|
| `main.c` | Main loop and `Detect_Line_Position` |
| `src/Reflectance_Sensor.c` | `Reflectance_Sensor_Init` and `Reflectance_Sensor_Read` |
| `src/Print_Binary.c` | Prints the sensor value in binary |
| `print_binary.c` | Pre-lab Print_Binary program |

## Running

1. Import the `Reflectance_Sensor` project into Code Composer Studio.
2. Build, then flash `Reflectance_Sensor.out`.
3. Open a serial terminal on the XDS110 Application/User UART port at 115200 baud, 8N1.
4. Press the chassis **Power** button.
5. Move the robot by hand over the black tape and watch the terminal and the LEDs.
