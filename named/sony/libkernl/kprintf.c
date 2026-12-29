#include "ee.h"

#define FRACTION_BITS 52
#define EXP_BIAS 1023
#define OVERFLOW_RESULT 9999
#define PRINT_BUFSIZE 32

/* Poll the serial transmitter and send one byte. */
static int kputchar(int ch)
{
    int busy;
    do {
        busy = SIO_ISR & SIO_TX_FULL;
    } while (busy);
    SIO_TXFIFO = ch;
    return ch;
}

/* Extract the magnitude from the bits of a double, retaining two rounding bits. */
int ftoi(u_long mantissa)
{
    long exponent = mantissa << 1;
    exponent = (u_long)exponent >> 53;
    exponent -= EXP_BIAS + FRACTION_BITS;

    if (exponent < -53)
        return 0;
    if (exponent > 12)
        return OVERFLOW_RESULT;
    mantissa = ((mantissa << 12) >> 12) | (1UL << FRACTION_BITS);
    if (exponent < 0) {
        exponent = -exponent;
        mantissa >>= exponent - 2;
        if ((mantissa & 3) == 3)
            mantissa = (mantissa >> 2) + 1;
        else
            mantissa >>= 2;
    } else {
        mantissa <<= exponent;
    }
    return mantissa;
}

/* Normalize an integer and return the numeric conversion of the packed value. */
double itof(long value)
{
    long exponent = 0;
    u_long sign = 0;
    long magnitude;
    if (!value)
        return 0;
    magnitude = value;
    if (value < 0) {
        magnitude = -value;
        sign = 1UL << 63;
    }
    while (magnitude != 1) {
        exponent++;
        magnitude >>= 1;
    }
    magnitude = exponent + EXP_BIAS;
    if (exponent < 53) {
        value <<= 64 - exponent;
        value >>= 12;
    }
    return sign | (magnitude << FRACTION_BITS) | value;
}

extern int (*_putchar)(int);
extern void printfloat(double);

/* Arguments in the kernel format area occupy eight-byte slots. */
#define GET_ARG(type) (*(type *)((args += 8) - 8))
#define UNSIGNED_ARG() (modifier == 'l' ? GET_ARG(u_long) : \
                        modifier == 'h' ? GET_ARG(u_short) : GET_ARG(u_int))
#define SIGNED_ARG() (modifier == 'l' ? GET_ARG(long) : \
                      modifier == 'h' ? GET_ARG(short) : GET_ARG(int))
#define PRINT_DIGITS() do { \
    if (padding && padding < digits) digits = padding; \
    while (*digits) _putchar(*digits++); \
} while (0)

/* Format the kernel's integer, floating point, character and string conversions. */
void _printf(char *fmt, char *args)
{
    char buf[PRINT_BUFSIZE], *digits, *padding, *str;
    int modifier, width;
    u_long number;
    long signedNumber;
    float real;

    while (*fmt) {
        padding = 0;
        modifier = 0;
        if (*fmt != '%') {
            _putchar(*fmt++);
            continue;
        }
        fmt++;
        while (*fmt == '0' || *fmt == 'l' || *fmt == 'h') {
            if (*fmt == '0') {
                if ((u_char)(fmt[1] - '0') <= 9) {
                    width = *++fmt - '0';
                    if (fmt[1] >= '0' && fmt[1] <= '9') {
                        width = width * 10 + *++fmt - '0';
                        if (width >= PRINT_BUFSIZE)
                            width = PRINT_BUFSIZE - 1;
                    }
                    padding = buf + PRINT_BUFSIZE - 1 - width;
                    while (width > 0) {
                        buf[PRINT_BUFSIZE - 1 - width] = '0';
                        width--;
                    }
                }
            } else {
                modifier = *fmt;
            }
            fmt++;
        }
        switch (*fmt++) {
        case 'o':
            number = UNSIGNED_ARG();
            digits = buf + PRINT_BUFSIZE - 1;
            *digits = 0;
            if (!number)
                *--digits = '0';
            while (number) {
                *--digits = '0' + (number & 7);
                number >>= 3;
            }
            PRINT_DIGITS();
            break;
        case 'x':
            number = UNSIGNED_ARG();
            digits = buf + PRINT_BUFSIZE - 1;
            *digits = 0;
            if (!number)
                *--digits = '0';
            while (number) {
                int nibble = number & 15;
                *--digits = nibble < 10 ? nibble + '0' : nibble + 'a' - 10;
                number >>= 4;
            }
            PRINT_DIGITS();
            break;
        case 'd':
            signedNumber = SIGNED_ARG();
            digits = buf + PRINT_BUFSIZE - 1;
            *digits = 0;
            if (!signedNumber)
                *--digits = '0';
            else if (signedNumber < 0) {
                signedNumber = -signedNumber;
                _putchar('-');
            }
            while (signedNumber) {
                *--digits = signedNumber % 10 + '0';
                signedNumber /= 10;
            }
            PRINT_DIGITS();
            break;
        case 'u':
            number = UNSIGNED_ARG();
            digits = buf + PRINT_BUFSIZE - 1;
            *digits = 0;
            if (!number)
                *--digits = '0';
            while (number) {
                *--digits = number % 10 + '0';
                number /= 10;
            }
            PRINT_DIGITS();
            break;
        case 'e':
        case 'f':
            real = GET_ARG(float);
            if (real == 0)
                _putchar('0');
            else
                printfloat(real);
            break;
        case 's':
            str = GET_ARG(char *);
            if (!*str) {
                _putchar('(');
                _putchar('n');
                _putchar('u');
                _putchar('l');
                _putchar('l');
                _putchar(')');
            } else {
                while (*str)
                    _putchar(*str++);
            }
            break;
        case 'c':
            signedNumber = GET_ARG(char);
            _putchar(signedNumber);
            break;
        }
    }
}
