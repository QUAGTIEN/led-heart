/* Chuong trinh thu board Heartbeat Clock (PIC16F887). KHONG dung I2C.
 * - LED tim: sang 0.5 s, tat 0.5 s. Giu MODE -> nhay nhanh.
 * - 7 doan: luc LED sang hien 8.8.8.8. ; luc LED tat hien "CxdY"
 *   x = muc SCL (RC3), Y = muc SDA (RC4). Binh thuong la C1d1.
 * Cau hinh chip giong het main code.c. */
#include <xc.h>
#include <stdint.h>
#pragma config FOSC = INTRC_NOCLKOUT, WDTE = OFF, PWRTE = ON, MCLRE = ON
#pragma config CP = OFF, CPD = OFF, BOREN = ON, IESO = OFF, FCMEN = OFF, LVP = OFF
#pragma config BOR4V = BOR40V, WRT = OFF
#define _XTAL_FREQ 8000000UL

uint8_t buf[4];
uint8_t on = 1;
uint8_t toggles = 0;

static void leds(uint8_t v)
{
    uint8_t i;
    PORTCbits.RC0 = v;
    for (i = 0; i < 16; i++) { PORTCbits.RC1 = 1; PORTCbits.RC1 = 0; }
    PORTCbits.RC2 = 1;
    PORTCbits.RC2 = 0;
}

void main(void)
{
    uint8_t d, sel, frames = 0;
    OSCCON = 0x71;
    ANSEL = 0; ANSELH = 0;
    PORTA = 0; TRISA = 0xF0;
    PORTD = 0; TRISD = 0;
    TRISB = 0xFF;
    PORTC = 0; TRISC = 0xF8;
    leds(1);
    for (;;) {
        if (on) {
            buf[0] = buf[1] = buf[2] = buf[3] = 0xFF;
        } else {
            buf[0] = 0x39; buf[1] = PORTCbits.RC3 ? 0x06 : 0x3F;
            buf[2] = 0x5E; buf[3] = PORTCbits.RC4 ? 0x06 : 0x3F;
        }
        sel = 1;
        for (d = 0; d < 4; d++) {          /* 4 x 2 ms = 8 ms / vong */
            PORTA = 0;
            PORTD = buf[d];
            PORTA = sel;
            sel <<= 1;
            __delay_ms(2);
        }
        if (++frames >= (PORTBbits.RB0 ? 62 : 12)) {
            frames = 0;
            on ^= 1;
            toggles++;
            leds(on);
        }
    }
}
