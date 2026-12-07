#include <reg51.h>

/* ---------- SPI ?? ---------- */
sbit SCK_PIN = P1^0;
sbit SDA_PIN = P1^1;
sbit DC_PIN  = P1^2;
sbit RST_PIN = P1^3;
sbit CS_PIN  = P1^4;

/* ---------- ?? ---------- */
sbit BTN_U = P3^2;
sbit BTN_D = P3^3;
sbit BTN_L = P3^4;
sbit BTN_R = P3^5;

/* ????:???????,?? 2/1 ?? */
#define XOFF 0
#define YOFF 0

#define BLACK  0x0000
#define GREEN  0x07E0
#define RED    0xF800

#define COLS   8
#define ROWS   10
#define CELL   16
#define MAXLEN 80

unsigned char idata body[MAXLEN];   /* ??????(?128B RAM) */
unsigned char h, t, len;
unsigned char dir;                  /* 0? 1? 2? 3? */
unsigned char foodx, foody;
unsigned char dead, lock;

/* ---------- ?? ---------- */
void delay_ms(unsigned int ms)
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 120; j++);
}

/* ---------- ?? SPI ---------- */
void spi_write(unsigned char d)
{
    unsigned char i;
    for (i = 0; i < 8; i++) {
        if (d & 0x80) SDA_PIN = 1; else SDA_PIN = 0;
        SCK_PIN = 0;
        SCK_PIN = 1;
        d <<= 1;
    }
}
void write_cmd(unsigned char c) { DC_PIN = 0; spi_write(c); }
void write_dat(unsigned char d) { DC_PIN = 1; spi_write(d); }
void write_dat16(unsigned int v) { write_dat(v >> 8); write_dat(v & 0xFF); }

void set_window(unsigned char x0, unsigned char y0,
                unsigned char x1, unsigned char y1)
{
    write_cmd(0x2A);
    write_dat16(x0 + XOFF); write_dat16(x1 + XOFF);
    write_cmd(0x2B);
    write_dat16(y0 + YOFF); write_dat16(y1 + YOFF);
    write_cmd(0x2C);
}

void fill_rect(unsigned char x, unsigned char y,
               unsigned char w, unsigned char h, unsigned int color)
{
    unsigned int n;
    unsigned char hi = color >> 8, lo = color & 0xFF;
    if (w == 0 || h == 0) return;
    set_window(x, y, x + w - 1, y + h - 1);
    n = (unsigned int)w * h;
    DC_PIN = 1;
    while (n--) { spi_write(hi); spi_write(lo); }
}

/* ---------- ST7735 ??? ---------- */
void lcd_init(void)
{
    unsigned char i;
    /* ?? gamma ? */
    unsigned char gp[16] = {0x02,0x1C,0x07,0x12,0x37,0x32,0x29,0x2D,
                            0x29,0x25,0x2B,0x39,0x00,0x01,0x03,0x10};
    unsigned char gn[16] = {0x03,0x1D,0x07,0x06,0x2E,0x2C,0x29,0x2D,
                            0x2E,0x2E,0x37,0x3F,0x00,0x00,0x02,0x10};

    CS_PIN = 0;
    RST_PIN = 1; delay_ms(5);
    RST_PIN = 0; delay_ms(20);
    RST_PIN = 1; delay_ms(120);

    write_cmd(0x01); delay_ms(150);          /* SWRESET */
    write_cmd(0x11); delay_ms(120);          /* SLPOUT */

    write_cmd(0xB1); write_dat(0x01); write_dat(0x2C); write_dat(0x2D);
    write_cmd(0xB2); write_dat(0x01); write_dat(0x2C); write_dat(0x2D);
    write_cmd(0xB3); write_dat(0x01); write_dat(0x2C); write_dat(0x2D);
                     write_dat(0x01); write_dat(0x2C); write_dat(0x2D);
    write_cmd(0xB4); write_dat(0x07);

    write_cmd(0xC0); write_dat(0xA2); write_dat(0x02); write_dat(0x84);
    write_cmd(0xC1); write_dat(0xC5);
    write_cmd(0xC2); write_dat(0x0A); write_dat(0x00);
    write_cmd(0xC3); write_dat(0x8A); write_dat(0x2A);
    write_cmd(0xC4); write_dat(0x8A); write_dat(0xEE);
    write_cmd(0xC5); write_dat(0x0E);

    write_cmd(0x20);                          /* INVOFF */
    write_cmd(0x36); write_dat(0xC8);         /* MADCTL ?? */
    write_cmd(0x3A); write_dat(0x05);         /* 16bit/pixel */

    write_cmd(0xE0);
    for (i = 0; i < 16; i++) write_dat(gp[i]);
    write_cmd(0xE1);
    for (i = 0; i < 16; i++) write_dat(gn[i]);

    write_cmd(0x13); delay_ms(10);            /* NORON */
    write_cmd(0x29); delay_ms(100);           /* DISPON */
}

/* ---------- ???? ---------- */
unsigned char rnd(void)
{
    static unsigned char s = 0x5A;
    s ^= (unsigned char)(s << 1);
    s ^= (unsigned char)(s >> 3);
    s ^= (unsigned char)(s << 4);
    if (s == 0) s = 0x5A;
    return s;
}

void draw_cell(unsigned char id, unsigned int color)
{
    unsigned char x = (id & 7) * CELL;
    unsigned char y = (id >> 3) * CELL;
    fill_rect(x, y, CELL, CELL, color);
}

unsigned char on_snake(unsigned char id)
{
    unsigned char i, k;
    k = t;
    for (i = 0; i < len; i++) {
        if (body[k] == id) return 1;
        k++; if (k >= MAXLEN) k = 0;
    }
    return 0;
}

void place_food(void)
{
    unsigned char id, guard = 0;
    do {
        id = rnd() % 80;
        guard++;
    } while (on_snake(id) && guard < 200);
    foodx = id & 7;
    foody = id >> 3;
    draw_cell(id, RED);
}

void init_game(void)
{
    h = 2; t = 0; len = 3;
    body[0] = (4 << 3) | 3;     /* (x=3,y=4) */
    body[1] = (4 << 3) | 4;
    body[2] = (4 << 3) | 5;     /* ?? (5,4) */
    dir = 1;                    /* ?? */
    lock = 0; dead = 0;

    fill_rect(0, 0, 128, 160, BLACK);
    draw_cell(body[0], GREEN);
    draw_cell(body[1], GREEN);
    draw_cell(body[2], GREEN);
    place_food();
}

void read_buttons(void)
{
    if (lock) return;
    if (!BTN_U && dir != 2) { dir = 0; lock = 1; }
    else if (!BTN_D && dir != 0) { dir = 2; lock = 1; }
    else if (!BTN_L && dir != 1) { dir = 3; lock = 1; }
    else if (!BTN_R && dir != 3) { dir = 1; lock = 1; }
}

void game_step(void)
{
    unsigned char hx, hy, nid, eat, i, k, tid;

    hx = body[h] & 7;
    hy = body[h] >> 3;

    switch (dir) {
        case 0: if (hy == 0)        { dead = 1; return; } hy--; break;
        case 1: if (hx == COLS - 1) { dead = 1; return; } hx++; break;
        case 2: if (hy == ROWS - 1) { dead = 1; return; } hy++; break;
        case 3: if (hx == 0)        { dead = 1; return; } hx--; break;
    }
    nid = (hy << 3) | hx;
    eat = (nid == ((foody << 3) | foodx)) ? 1 : 0;

    /* ??:??????????,???? */
    k = t;
    for (i = 0; i < len; i++) {
        if (!(i == 0 && !eat) && body[k] == nid) { dead = 1; return; }
        k++; if (k >= MAXLEN) k = 0;
    }

    h++; if (h >= MAXLEN) h = 0;
    body[h] = nid;
    draw_cell(nid, GREEN);

    if (eat) {
        if (len < MAXLEN) len++;
        place_food();
    } else {
        tid = body[t];
        draw_cell(tid, BLACK);
        t++; if (t >= MAXLEN) t = 0;
    }
}

/* ---------- ??? ---------- */
void main(void)
{
    unsigned char i;

    lcd_init();
    init_game();

    while (1) {
        if (!dead) {
            for (i = 0; i < 25; i++) {   /* ? 250ms/?,???? */
                read_buttons();
                delay_ms(10);
            }
            lock = 0;
            game_step();
        } else {
            for (i = 0; i < 3; i++) {    /* ??? 3 ? */
                fill_rect(0, 0, 128, 160, RED);
                delay_ms(300);
                fill_rect(0, 0, 128, 160, BLACK);
                delay_ms(300);
            }
            while (BTN_U == 0 || BTN_D == 0 || BTN_L == 0 || BTN_R == 0);
            init_game();
        }
    }
}