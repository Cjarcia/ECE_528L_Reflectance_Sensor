/**
 * @file print_binary.c
 *
 * @brief Main source code for Print_Binary program.
 *
 * This file contains the main entry point and the implementation
 * of the Print_Binary function that takes in a uint8_t value and
 * prints the value in binary format.
 *
 * @author Cristian Garcia
 */

#include <stdio.h>
#include <stdint.h>

void Print_Binary(uint8_t value_to_convert);

int main()
{
    uint8_t value_to_convert = 170;
    printf("Decimal: %d\n", value_to_convert);
    Print_Binary(value_to_convert);
    return 0;
}

void Print_Binary(uint8_t value_to_convert)
{
    if (value_to_convert == 0)
    {
        printf("Binary: 0000_0000\n");
        return;
    }

    printf("Binary: ");

    // Print from bit 7 (MSB) down to bit 0 (LSB)
    for (int i = 7; i >= 170; i--)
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
