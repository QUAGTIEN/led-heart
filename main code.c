
#include <xc.h>
#include <stdint.h>

#pragma config FOSC  = INTRC_NOCLKOUT
#pragma config WDTE  = OFF
#pragma config PWRTE = ON
#pragma config MCLRE = ON
#pragma config CP    = OFF
#pragma config CPD   = OFF
#pragma config BOREN = ON
#pragma config IESO  = OFF
#pragma config FCMEN = OFF
#pragma config LVP   = OFF
#pragma config BOR4V = BOR40V
#pragma config WRT   = OFF

#define _XTAL_FREQ 8000000UL

/* ---------------- Chan ---------------- */
#define SR_DATA   PORTCbits.RC0
#define SR_CLK    PORTCbits.RC1
#define SR_LATCH  PORTCbits.RC2

#define BTN_MODE  0x01            /* RB0 */
#define BTN_SEG   0x02            /* RB1 */
#define BTN_SET   0x02            /* RB1 */
#define BTN_UP    0x04            /* RB2 */

#define LONG_10MS        100      /* giu 1 s  = nhan giu               */
#define REPEAT_START     60       /* giu 0.6 s thi UP bat dau tu tang   */
#define REPEAT_STEP      15       /* roi tang moi 150 ms                */
#define EDIT_TIMEOUT     1000     /* 10 s khong bam -> thoat che do chinh */

/* Truong dang chinh */
#define F_NONE   0
#define F_HOUR   1
#define F_MIN    2
#define F_DOW    3
#define F_DATE   4
#define F_MONTH  5
#define F_YEAR   6

/* ---------------- I2C ---------------- */
#define RTC_W     0xD0
#define RTC_R     0xD1
#define OLED_W    0x78            /* 0x3C << 1 */

#define I2C_IDLE()    while ((SSPCON2 & 0x1F) || (SSPSTAT & 0x04))
#define I2C_START()   do { I2C_IDLE(); SSPCON2bits.SEN  = 1; } while (0)
#define I2C_RESTART() do { I2C_IDLE(); SSPCON2bits.RSEN = 1; } while (0)
#define I2C_STOP()    do { I2C_IDLE(); SSPCON2bits.PEN  = 1; } while (0)

/* Gio mac dinh khi RTC chua chay (BCD) */
#define INIT_HOUR   0x12
#define INIT_MIN    0x00
#define INIT_DOW    0x01
#define INIT_DATE   0x14
#define INIT_MONTH  0x12
#define INIT_YEAR   0x26

/* ---------------- Che do LED ---------------- */
#define MODE_ALL    0
#define MODE_CHASE  1
#define MODE_BLINK  2
#define MODE_HEART  3

#define CHASE_STEP_10MS  8        /* 80 ms / buoc  */
#define BLINK_HALF_10MS  50       /* 500 ms        */
/* HEARTBEAT, chu ky 1 s: sang 0-11, tat 12-24, sang 25-36, tat 37-99 (x10 ms) */
#define HEART_PERIOD     100

/* Ten thu: 1 = MON ... 7 = SUN (0 / sai = "---") */
static const char dow_name[8][4] = {
    "---", "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
};
/* Nhan truong dang chinh (dong tren cung OLED), cung do dai */
static const char field_name[7][10] = {
    "         ", "SET:HOUR ", "SET:MIN  ", "SET:DAY  ",
    "SET:DATE ", "SET:MONTH", "SET:YEAR "
};

/* Thu tu LED quanh trai tim D1..D16 -> bit trong chuoi 16 bit 74HC595
 * (bit 0..7 = U2 Q0..Q7, bit 8..15 = U3 Q0..Q7) - khop schematic hien tai */
static const uint8_t led_bit[16] = {
    1, 7, 6, 5, 4, 3, 2, 0,
    15, 14, 13, 12, 11, 10, 9, 8
};

/* 7 doan cathode chung: bit0 = A ... bit6 = G, bit7 = DP */
static const uint8_t seg_code[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

/* ---------------- Font 5x7, ASCII 0x20..0x5A ---------------- */
static const uint8_t font5x7[59][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, /*   ! */
    {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14}, /* " # */
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, /* $ % */
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, /* & ' */
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00}, /* ( ) */
    {0x08,0x2A,0x1C,0x2A,0x08}, {0x08,0x08,0x3E,0x08,0x08}, /* * + */
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, /* , - */
    {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02}, /* . / */
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, /* 0 1 */
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, /* 2 3 */
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, /* 4 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03}, /* 6 7 */
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, /* 8 9 */
    {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00}, /* : ; */
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, /* < = */
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, /* > ? */
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E}, /* @ A */
    {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22}, /* B C */
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, /* D E */
    {0x7F,0x09,0x09,0x01,0x01}, {0x3E,0x41,0x41,0x51,0x32}, /* F G */
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, /* H I */
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, /* J K */
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x04,0x02,0x7F}, /* L M */
    {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E}, /* N O */
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, /* P Q */
    {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31}, /* R S */
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, /* T U */
    {0x1F,0x20,0x40,0x20,0x1F}, {0x7F,0x20,0x18,0x20,0x7F}, /* V W */
    {0x63,0x14,0x08,0x14,0x63}, {0x03,0x04,0x78,0x04,0x03}, /* X Y */
    {0x61,0x51,0x49,0x45,0x43}                              /* Z   */
};

/* ---------------- Bien toan cuc ---------------- */
volatile uint8_t seg_buf[4];          /* ma doan 4 so (RAM, ISR doc)  */
volatile uint8_t seg_enable = 1;
volatile uint8_t tick10;              /* +1 moi 10 ms                 */

static uint8_t  led_mode  = MODE_ALL;
static uint8_t  led_timer = 0;
static uint8_t  led_pos   = 0;
static uint8_t  blink_on  = 1;
static uint16_t led_out   = 0;

static uint8_t  oled_on   = 1;
static uint8_t  rtc[7];               /* sec,min,hour,dow,date,month,year (BCD) */

static uint8_t  edit_field = F_NONE;  /* truong dang chinh                 */
static uint8_t  edit_vis   = 1;       /* 1 = hien, 0 = an (nhap nhay)      */

/* ===================================================================
 *  Ngat Timer0 0.5 ms: quet 7 doan. KHONG goi ham, KHONG doc bang ROM.
 * =================================================================== */
void __interrupt() isr(void)
{
    static uint8_t dig = 0;
    static uint8_t sel = 0x01;
    static uint8_t ms  = 0;

    if (INTCONbits.T0IF) {
        TMR0 = 6;                         /* 250 x 2 us = 0.5 ms */
        INTCONbits.T0IF = 0;

        PORTA = 0x00;                     /* tat so cu (chong bong ma) */
        if (seg_enable) {
            PORTD = seg_buf[dig];
            PORTA = sel;
        }
        dig = (dig + 1) & 0x03;           /* 0.5 ms / so -> 500 Hz / so */
        sel <<= 1;
        if (sel & 0x10) sel = 0x01;

        if (++ms >= 20) {                 /* 20 x 0.5 ms = 10 ms */
            ms = 0;
            tick10++;
        }
    }
}

/* ===================================================================
 *  I2C MSSP 100 kHz
 * =================================================================== */
/* Go ket bus: neu RTC/OLED dang giu SDA thap (vd. reset giua chung mot lan
 * doc), phat 9 xung SCL roi tao STOP. Goi TRUOC i2c_init (MSSP chua bat).
 * Mo phong cuc mo bang TRIS: chot RC3/RC4 = 0, TRIS = 0 -> keo thap,
 * TRIS = 1 -> tha noi (dien tro 4.7k keo len). */
static void i2c_bus_recover(void)
{
    uint8_t i;
    PORTC &= 0xE7;                    /* chot RC3, RC4 = 0 */
    TRISC |= 0x18;                    /* ca hai tha noi    */
    __delay_us(10);
    for (i = 0; i < 9; i++) {
        TRISCbits.TRISC3 = 0;         /* SCL thap */
        __delay_us(5);
        TRISCbits.TRISC3 = 1;         /* SCL cao  */
        __delay_us(5);
    }
    TRISCbits.TRISC3 = 0;             /* STOP: SDA thap khi SCL thap ... */
    TRISCbits.TRISC4 = 0;
    __delay_us(5);
    TRISCbits.TRISC3 = 1;             /* ... SCL len ...                  */
    __delay_us(5);
    TRISCbits.TRISC4 = 1;             /* ... roi SDA len = STOP           */
    __delay_us(5);
}

static void i2c_init(void)
{
    SSPCON  = 0x28;                   /* MSSP on, I2C master */
    SSPCON2 = 0x00;
    SSPADD  = 19;                     /* 8 MHz / (4 * 100 kHz) - 1 */
    SSPSTAT = 0x80;
}

static void i2c_write(uint8_t d)
{
    I2C_IDLE();
    SSPBUF = d;
}

static uint8_t i2c_read(uint8_t ack)
{
    uint8_t d;
    I2C_IDLE();
    SSPCON2bits.RCEN = 1;
    I2C_IDLE();
    d = SSPBUF;
    SSPCON2bits.ACKDT = ack ? 0 : 1;
    SSPCON2bits.ACKEN = 1;
    return d;
}

/* ===================================================================
 *  RTC DS1307
 * =================================================================== */
static void rtc_read(void)
{
    uint8_t i;
    I2C_START();
    i2c_write(RTC_W);
    i2c_write(0x00);
    I2C_RESTART();
    i2c_write(RTC_R);
    for (i = 0; i < 7; i++)
        rtc[i] = i2c_read(i < 6);
    I2C_STOP();
}

static void rtc_init(void)
{
    rtc_read();
    /* dang dung (DS1307 CH) / che do 12h / du lieu vo nghia -> nap gio mac dinh */
    if ((rtc[0] & 0x80) || (rtc[2] & 0x40) || (rtc[2] & 0x3F) > 0x23 ||
        (rtc[1] & 0x7F) > 0x59 || (rtc[4] & 0x3F) == 0 || (rtc[4] & 0x3F) > 0x31 ||
        (rtc[5] & 0x1F) == 0 || (rtc[5] & 0x1F) > 0x12) {
        I2C_START();
        i2c_write(RTC_W);
        i2c_write(0x00);
        i2c_write(0x00);              /* giay = 0, CH = 0 */
        i2c_write(INIT_MIN);
        i2c_write(INIT_HOUR);
        i2c_write(INIT_DOW);
        i2c_write(INIT_DATE);
        i2c_write(INIT_MONTH);
        i2c_write(INIT_YEAR);
        I2C_STOP();
        rtc_read();
    }
}

/* ===================================================================
 *  OLED SSD1306
 * =================================================================== */
static void oled_cmd(uint8_t c)
{
    I2C_START();
    i2c_write(OLED_W);
    i2c_write(0x00);                  /* control: command */
    i2c_write(c);
    I2C_STOP();
}

static void oled_setpos(uint8_t page, uint8_t col)
{
    I2C_START();
    i2c_write(OLED_W);
    i2c_write(0x00);                  /* 3 lenh trong 1 lan truyen */
    i2c_write(0xB0 | page);
    i2c_write(col & 0x0F);
    i2c_write(0x10 | (col >> 4));
    I2C_STOP();
}

#define OLED_DATA_BEGIN() do { I2C_START(); i2c_write(OLED_W); i2c_write(0x40); } while (0)

static void oled_init(void)
{
    I2C_START();
    i2c_write(OLED_W);
    i2c_write(0x00);
    i2c_write(0xAE);                  /* display off        */
    i2c_write(0xD5); i2c_write(0x80);
    i2c_write(0xA8); i2c_write(0x3F); /* 64 dong            */
    i2c_write(0xD3); i2c_write(0x00);
    i2c_write(0x40);
    i2c_write(0x8D); i2c_write(0x14); /* charge pump on     */
    i2c_write(0x20); i2c_write(0x02); /* page addressing    */
    i2c_write(0xA1);
    i2c_write(0xC8);
    i2c_write(0xDA); i2c_write(0x12);
    i2c_write(0x81); i2c_write(0xCF);
    i2c_write(0xD9); i2c_write(0xF1);
    i2c_write(0xDB); i2c_write(0x40);
    i2c_write(0xA4);
    i2c_write(0xA6);
    i2c_write(0xAF);                  /* display on         */
    I2C_STOP();
}

static void oled_clear(void)
{
    uint8_t page, col;
    for (page = 0; page < 8; page++) {
        oled_setpos(page, 0);
        OLED_DATA_BEGIN();
        for (col = 0; col < 128; col++)
            i2c_write(0x00);
        I2C_STOP();
    }
}

static uint8_t font_index(char c)
{
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 0x20 || c > 0x5A) c = '?';
    return (uint8_t)(c - 0x20);
}

/* Chu nho 5x7, 6 px / ky tu */
static void oled_print(uint8_t page, uint8_t col, const char *s)
{
    uint8_t i, f;
    oled_setpos(page, col);
    OLED_DATA_BEGIN();
    while (*s) {
        f = font_index(*s++);
        for (i = 0; i < 5; i++)
            i2c_write(font5x7[f][i]);
        i2c_write(0x00);
    }
    I2C_STOP();
}

/* Chu to 10x14, 12 px / ky tu, 2 page */
static void oled_print_big(uint8_t page, uint8_t col, const char *s)
{
    const char *p;
    uint8_t half, i, f, n, b;

    for (half = 0; half < 2; half++) {
        oled_setpos(page + half, col);
        OLED_DATA_BEGIN();
        for (p = s; *p; p++) {
            f = font_index(*p);
            for (i = 0; i < 5; i++) {
                n = font5x7[f][i];
                if (half) n >>= 4;
                b = 0;                        /* nhan doi chieu doc */
                if (n & 0x01) b |= 0x03;
                if (n & 0x02) b |= 0x0C;
                if (n & 0x04) b |= 0x30;
                if (n & 0x08) b |= 0xC0;
                i2c_write(b);                 /* nhan doi chieu ngang */
                i2c_write(b);
            }
            i2c_write(0x00);
            i2c_write(0x00);
        }
        I2C_STOP();
    }
}

/* Bo cuc OLED 128x64:
 *  page 0   : "TIME:"              + "SET:xxxx" (khi dang chinh)
 *  page 1-2 : HH:MM:SS  (chu to)
 *  page 3   : "DATE:" + thu (MON..SUN)
 *  page 4-5 : DD/MM/YYYY (chu to)
 *  page 6   : LED MODE
 *  page 7   : 7-SEG ON/OFF                                         */
static void draw_labels(void)
{
    oled_print(0, 4, "TIME:");
    oled_print(3, 4, "DATE:");
}

static void draw_edit(void)           /* truong dang chinh, page 0 ben phai */
{
    oled_print(0, 70, field_name[edit_field]);
}

/* 1 = truong f dang chinh va dang o nhip "an" */
#define HIDE(f)  (edit_field == (f) && !edit_vis)

static void draw_dow(void)            /* thu, page 3 */
{
    uint8_t d = rtc[3] & 0x07;
    if (HIDE(F_DOW)) oled_print(3, 40, "   ");
    else             oled_print(3, 40, dow_name[d]);
}

/* 2 so BCD -> 2 ky tu */
static void bcd2(char *d, uint8_t v)
{
    d[0] = (char)('0' + ((v >> 4) & 0x0F));
    d[1] = (char)('0' + (v & 0x0F));
}

static void draw_time(void)           /* HH:MM:SS chu to, page 1-2 */
{
    char s[9];
    bcd2(&s[0], rtc[2] & 0x3F);
    s[2] = ':';
    bcd2(&s[3], rtc[1] & 0x7F);
    s[5] = ':';
    bcd2(&s[6], rtc[0] & 0x7F);
    s[8] = 0;
    if (HIDE(F_HOUR)) { s[0] = ' '; s[1] = ' '; }
    if (HIDE(F_MIN))  { s[3] = ' '; s[4] = ' '; }
    oled_print_big(1, 16, s);
}

static void draw_sec(void)            /* chi ve lai 2 so giay (it I2C) */
{
    char s[3];
    bcd2(&s[0], rtc[0] & 0x7F);
    s[2] = 0;
    oled_print_big(1, 16 + 6 * 12, s);
}

static void draw_date(void)           /* DD/MM/YYYY chu to, page 4-5 */
{
    char s[11];
    bcd2(&s[0], rtc[4] & 0x3F);
    s[2] = '/';
    bcd2(&s[3], rtc[5] & 0x1F);
    s[5] = '/';
    s[6] = '2';
    s[7] = '0';
    bcd2(&s[8], rtc[6]);
    s[10] = 0;
    if (HIDE(F_DATE))  { s[0] = ' '; s[1] = ' '; }
    if (HIDE(F_MONTH)) { s[3] = ' '; s[4] = ' '; }
    if (HIDE(F_YEAR))  { s[6] = ' '; s[7] = ' '; s[8] = ' '; s[9] = ' '; }
    oled_print_big(4, 4, s);          /* 10 ky tu x 12 px = 120 px */
}

static void draw_mode(void)
{
    if (led_mode == MODE_ALL)        oled_print(6, 4, "LED MODE: ALL ON   ");
    else if (led_mode == MODE_CHASE) oled_print(6, 4, "LED MODE: CHASE    ");
    else if (led_mode == MODE_BLINK) oled_print(6, 4, "LED MODE: BLINK    ");
    else                             oled_print(6, 4, "LED MODE: HEARTBEAT");
}

static void draw_seg(void)
{
    if (seg_enable) oled_print(7, 4, "7-SEG   : ON ");
    else            oled_print(7, 4, "7-SEG   : OFF");
}

static void draw_all(void)              /* man phai duoc xoa truoc do */
{
    draw_labels();
    draw_edit();
    draw_time();
    draw_dow();
    draw_date();
    draw_mode();
    draw_seg();
}

/* Ve lai dong chua truong dang chinh (nhap nhay / sau khi doi gia tri) */
static void draw_edit_line(void)
{
    if (edit_field == F_HOUR || edit_field == F_MIN) draw_time();
    else if (edit_field == F_DOW)                    draw_dow();
    else                                             draw_date();
}

/* ===================================================================
 *  74HC595 - 16 LED tim
 * =================================================================== */
static void hc595_write(uint16_t v)
{
    uint8_t i;
    for (i = 0; i < 16; i++) {        /* bit 15 truoc -> U3 Q7 */
        SR_DATA = (v & 0x8000u) ? 1 : 0;
        SR_CLK = 1;
        SR_CLK = 0;
        v <<= 1;
    }
    SR_LATCH = 1;
    SR_LATCH = 0;
}

static uint16_t bit16(uint8_t n)      /* 1 << n, khong dung thu vien */
{
    uint16_t m = 1;
    while (n--) m <<= 1;
    return m;
}

static void led_task_10ms(void)
{
    uint16_t out;

    led_timer++;
    if (led_mode == MODE_ALL) {
        out = 0xFFFF;
    } else if (led_mode == MODE_CHASE) {          /* 3 LED chay vong */
        if (led_timer >= CHASE_STEP_10MS) {
            led_timer = 0;
            led_pos = (led_pos + 1) & 0x0F;
        }
        out  = bit16(led_bit[led_pos]);
        out |= bit16(led_bit[(led_pos + 15) & 0x0F]);
        out |= bit16(led_bit[(led_pos + 14) & 0x0F]);
    } else if (led_mode == MODE_BLINK) {          /* nhap nhay */
        if (led_timer >= BLINK_HALF_10MS) {
            led_timer = 0;
            blink_on ^= 1;
        }
        out = blink_on ? 0xFFFF : 0x0000;
    } else {                                      /* nhip tim "thinh-thich" */
        if (led_timer >= HEART_PERIOD) led_timer = 0;
        out = (led_timer < 12 || (led_timer >= 25 && led_timer < 37)) ? 0xFFFF : 0x0000;
    }

    if (out != led_out) {
        led_out = out;
        hc595_write(out);
    }
}

/* ===================================================================
 *  7 doan: cap nhat tu RTC (HH.MM, dau cham co dinh)
 * =================================================================== */
static void seg_update(void)
{
    uint8_t h = rtc[2] & 0x3F;
    uint8_t m = rtc[1] & 0x7F;
    uint8_t d0 = h >> 4, d1 = h & 0x0F, d2 = m >> 4, d3 = m & 0x0F;

    uint8_t b0 = (d0 < 10) ? seg_code[d0] : 0x40;
    uint8_t b1 = (d1 < 10) ? seg_code[d1] : 0x40;
    uint8_t b2 = (d2 < 10) ? seg_code[d2] : 0x40;
    uint8_t b3 = (d3 < 10) ? seg_code[d3] : 0x40;

    if (HIDE(F_HOUR)) { b0 = 0; b1 = 0; }         /* nhap nhay khi chinh gio  */
    if (HIDE(F_MIN))  { b2 = 0; b3 = 0; }         /* nhap nhay khi chinh phut */

    seg_buf[0] = b0;
    seg_buf[1] = b1 | 0x80;                       /* dau cham co dinh */
    seg_buf[2] = b2;
    seg_buf[3] = b3;
}

/* ===================================================================
 *  Nut nhan: chong doi 20 ms. Tra ve trang thai DA ON DINH,
 *  bit = 1 nghia la nut dang duoc nhan (nut tich cuc muc thap).
 * =================================================================== */
static uint8_t buttons_10ms(void)
{
    static uint8_t stable = 0, last = 0, cnt = 0;
    uint8_t s = (uint8_t)~PORTB & 0x07;

    if (s == last) {
        if (cnt < 2) {
            cnt++;
            if (cnt == 2) stable = s;     /* 2 lan doc giong nhau = 20 ms */
        }
    } else {
        cnt = 0;
        last = s;
    }
    return stable;
}

/* ===================================================================
 *  Chinh gio: +1 truong dang chon, ghi ngay vao RTC
 * =================================================================== */
static uint8_t bcd2bin(uint8_t v)     /* chuc*10 = chuc*8 + chuc*2 */
{
    uint8_t t = v >> 4;
    return (uint8_t)((t << 3) + (t << 1) + (v & 0x0F));
}

static uint8_t bin2bcd(uint8_t v)
{
    uint8_t t = 0;
    while (v >= 10) { v -= 10; t++; }     /* tranh goi ham chia thu vien */
    return (uint8_t)((t << 4) | v);
}

static uint8_t days_in_month(uint8_t m, uint8_t y)   /* m 1..12, y 0..99 (20yy) */
{
    if (m == 2) return (y & 0x03) ? 28 : 29;     /* 2000..2099: chia het cho 4 la nhuan */
    if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
    return 31;
}

static void edit_increment(void)
{
    uint8_t reg, v, dim;
    uint8_t date  = bcd2bin(rtc[4] & 0x3F);
    uint8_t month = bcd2bin(rtc[5] & 0x1F);
    uint8_t year  = bcd2bin(rtc[6]);

    switch (edit_field) {
    case F_HOUR:  reg = 2; v = bcd2bin(rtc[2] & 0x3F); v = (v >= 23) ? 0 : v + 1; break;
    case F_MIN:   reg = 1; v = bcd2bin(rtc[1] & 0x7F); v = (v >= 59) ? 0 : v + 1; break;
    case F_DOW:   reg = 3; v = rtc[3] & 0x07;          v = (v >= 7 || v == 0) ? 1 : v + 1; break;
    case F_DATE:  reg = 4; v = (date >= days_in_month(month, year)) ? 1 : date + 1; break;
    case F_MONTH: reg = 5; v = (month >= 12) ? 1 : month + 1; month = v; break;
    case F_YEAR:  reg = 6; v = (year >= 99) ? 0 : year + 1;   year  = v; break;
    default: return;
    }

    I2C_START();
    i2c_write(RTC_W);
    if (reg == 1) {                       /* doi phut -> giay ve 00 */
        i2c_write(0x00);
        i2c_write(0x00);                  /* giay = 0 (DS1307: CH = 0) */
    } else {
        i2c_write(reg);
    }
    i2c_write(bin2bcd(v));
    I2C_STOP();

    /* doi thang / nam ma ngay vuot qua so ngay cua thang -> keo ve ngay cuoi */
    if (reg == 5 || reg == 6) {
        dim = days_in_month(month, year);
        if (date > dim) {
            I2C_START();
            i2c_write(RTC_W);
            i2c_write(0x04);
            i2c_write(bin2bcd(dim));
            I2C_STOP();
        }
    }
}

/* ===================================================================
 *  MAIN
 * =================================================================== */
void main(void)
{
    uint8_t last_tick, rtc_div = 0;
    uint8_t keys, prev = 0, down, up;
    uint8_t hold_set = 0, hold_up = 0;
    uint8_t set_used = 0, up_used = 0;
    uint8_t changed;                  /* 1 = can doc lai RTC va ve lai ngay */
    uint16_t edit_idle = 0;
    uint8_t last_date, last_month, last_year, last_sec, last_min, last_dow;

    OSCCON = 0x71;                    /* 8 MHz noi */
    while (!OSCCONbits.HTS);

    ANSEL  = 0x00;
    ANSELH = 0x00;

    PORTA = 0x00;  TRISA = 0xF0;
    PORTD = 0x00;  TRISD = 0x00;
    TRISB = 0xFF;
    PORTC = 0x00;  TRISC = 0xF8;      /* RC0..2 out, RC3/RC4 I2C */
    TRISE = 0x0F;

    led_out = 0xFFFF;
    hc595_write(led_out);

    __delay_ms(20);
    i2c_bus_recover();
    i2c_init();
    __delay_ms(100);

    rtc_init();
    seg_update();

    oled_init();
    oled_clear();
    draw_all();
    last_sec   = rtc[0];
    last_min   = rtc[1];
    last_dow   = rtc[3];
    last_date  = rtc[4];
    last_month = rtc[5];
    last_year  = rtc[6];

    OPTION_REG = 0x81;                /* Timer0, prescaler 1:4 -> 2 us/tick */
    TMR0 = 6;
    INTCONbits.T0IF = 0;
    INTCONbits.T0IE = 1;
    INTCONbits.GIE  = 1;

    last_tick = tick10;

    for (;;) {
        if (tick10 == last_tick)
            continue;
        last_tick++;

        keys = buttons_10ms();
        down = keys & (uint8_t)~prev;         /* vua nhan */
        up   = prev & (uint8_t)~keys;         /* vua nha  */
        prev = keys;
        changed = 0;

        if (down) edit_idle = 0;

        /* ---------- MODE: doi hieu ung LED tim ---------- */
        if (down & BTN_MODE) {
            led_mode++;
            if (led_mode > MODE_HEART) led_mode = MODE_ALL;
            led_timer = 0;
            led_pos = 0;
            blink_on = 1;
            if (oled_on) draw_mode();
        }

        /* ---------- SET ---------- */
        if (down & BTN_SET) {
            hold_set = 0;
            set_used = 0;
            if (edit_field != F_NONE) {       /* dang chinh: chuyen truong ngay */
                set_used = 1;
                edit_field++;
                if (edit_field > F_YEAR) edit_field = F_NONE;
                edit_vis = 1;
                changed = 2;                  /* ve lai toan bo */
            }
        }
        if ((keys & BTN_SET) && !set_used) {
            if (++hold_set >= LONG_10MS) {    /* giu 1 s -> bat/tat 7 doan */
                set_used = 1;
                seg_enable ^= 1;
                if (oled_on) draw_seg();
            }
        }
        if ((up & BTN_SET) && !set_used && edit_field == F_NONE) {
            edit_field = F_HOUR;              /* nhan nha -> vao che do chinh */
            edit_vis = 1;
            edit_idle = 0;
            changed = 2;
        }

        /* ---------- UP/+ ---------- */
        if (down & BTN_UP) {
            hold_up = 0;
            up_used = 0;
            if (edit_field != F_NONE) {
                up_used = 1;
                edit_increment();
                edit_vis = 1;
                changed = 1;
            }
        }
        if (keys & BTN_UP) {
            if (edit_field != F_NONE && up_used) {
                if (++hold_up >= REPEAT_START) {   /* giu -> tang lien tuc */
                    hold_up = REPEAT_START - REPEAT_STEP;
                    edit_increment();
                    edit_vis = 1;
                    edit_idle = 0;
                    changed = 1;
                }
            } else if (!up_used) {
                if (++hold_up >= LONG_10MS) {      /* giu 1 s -> bat/tat OLED */
                    up_used = 1;
                    oled_on ^= 1;
                    if (oled_on) {
                        oled_cmd(0xAF);
                        draw_all();
                        last_min = rtc[1];
                    } else {
                        oled_clear();          /* xoa trang (Proteus bo qua 0xAE) */
                        oled_cmd(0xAE);
                    }
                }
            }
        }

        /* ---------- het thoi gian chinh ---------- */
        if (edit_field != F_NONE && ++edit_idle >= EDIT_TIMEOUT) {
            edit_field = F_NONE;
            edit_vis = 1;
            changed = 2;
        }

        led_task_10ms();

        /* ---------- doc RTC moi 250 ms (hoac ngay sau khi chinh) ---------- */
        if (++rtc_div >= 25 || changed) {
            if (rtc_div >= 25) {
                rtc_div = 0;
                if (edit_field != F_NONE) {    /* nhip nhap nhay 2 Hz */
                    edit_vis ^= 1;
                    if (!changed) changed = 3;
                }
            }
            rtc_read();
            seg_update();

            if (oled_on) {
                if (changed == 2) {            /* vao / doi / thoat truong */
                    draw_edit();
                    draw_time();
                    draw_dow();
                    draw_date();
                    last_min = rtc[1];
                } else if (changed) {          /* gia tri doi / nhap nhay */
                    draw_edit_line();
                }
            }

            if (rtc[0] != last_sec) {          /* moi giay */
                last_sec = rtc[0];
                if (oled_on) {
                    if (rtc[1] != last_min) {  /* doi phut -> ve ca dong */
                        last_min = rtc[1];
                        draw_time();
                    } else {
                        draw_sec();            /* chi ve giay */
                    }
                }
            }
            if (rtc[3] != last_dow) {
                last_dow = rtc[3];
                if (oled_on) draw_dow();
            }
            if (rtc[4] != last_date || rtc[5] != last_month || rtc[6] != last_year) {
                last_date  = rtc[4];
                last_month = rtc[5];
                last_year  = rtc[6];
                if (oled_on) draw_date();
            }
        }
    }
}
