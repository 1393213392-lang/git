#include <reg51.h>

sbit SCK_PIN = P1^0;
sbit SDA_PIN = P1^1;
sbit DC_PIN  = P1^2;
sbit RST_PIN = P1^3;
sbit CS_PIN  = P1^4;

sbit BTN_U = P3^2;
sbit BTN_D = P3^3;
sbit BTN_L = P3^4;
sbit BTN_R = P3^5;

sbit DIG_T = P3^6;      /* 十位公共端（经 PNP 驱动） */
sbit DIG_U = P3^7;      /* 个位公共端（经 PNP 驱动） */

#define XOFF 0
#define YOFF 0

#define BLACK  0x0000
#define WHITE  0xFFFF
#define GREEN  0x07E0
#define HEAD   0x87E0
#define APPLE  0xF800

#define COLS   8
#define ROWS   9
#define CELL   16
#define MAXLEN 72

unsigned char idata body[MAXLEN];
unsigned char h, t, len;
unsigned char dir;
unsigned char foodx, foody;
unsigned char dead, lock;
unsigned char acnt;
unsigned char disp_t, disp_u;
unsigned char dsel;

void delay_ms(unsigned int ms)
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 120; j++);
}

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

void lcd_init(void)
{
    unsigned char i;
    code unsigned char gp[16] = {0x02,0x1C,0x07,0x12,0x37,0x32,0x29,0x2D,
                                 0x29,0x25,0x2B,0x39,0x00,0x01,0x03,0x10};
    code unsigned char gn[16] = {0x03,0x1D,0x07,0x06,0x2E,0x2C,0x29,0x2D,
                                 0x2E,0x2E,0x37,0x3F,0x00,0x00,0x02,0x10};
    CS_PIN = 0;
    RST_PIN = 1; delay_ms(5);
    RST_PIN = 0; delay_ms(20);
    RST_PIN = 1; delay_ms(120);
    write_cmd(0x01); delay_ms(150);
    write_cmd(0x11); delay_ms(120);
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
    write_cmd(0x20);
    write_cmd(0x36); write_dat(0xC8);
    write_cmd(0x3A); write_dat(0x05);
    write_cmd(0xE0);
    for (i = 0; i < 16; i++) write_dat(gp[i]);
    write_cmd(0xE1);
    for (i = 0; i < 16; i++) write_dat(gn[i]);
    write_cmd(0x13); delay_ms(10);
    write_cmd(0x29); delay_ms(100);
}

/* ---------- 3x5 字模（只用到 S N A K E / O V E R / T） ---------- */
code unsigned char lets[9]     = {'A','E','K','N','O','R','S','T','V'};
code unsigned char font9[9][5] = {
    {2,5,7,5,5},   /* A */
    {7,4,6,4,7},   /* E */
    {5,6,4,6,5},   /* K */
    {5,7,5,5,5},   /* N */
    {2,5,5,5,2},   /* O */
    {6,5,6,5,5},   /* R */
    {3,4,2,1,6},   /* S */
    {7,2,2,2,2},   /* T */
    {5,5,5,5,2}    /* V */
};

void draw_ch(unsigned char x, unsigned char y, unsigned char c,
             unsigned char s, unsigned int col)
{
    unsigned char j, b, d;
    for (d = 0; d < 9; d++) if (lets[d] == c) break;
    if (d == 9) return;
    for (j = 0; j < 5; j++) {
        b = font9[d][j];
        if (b & 4) fill_rect(x,       y + j * s, s, s, col);
        if (b & 2) fill_rect(x + s,   y + j * s, s, s, col);
        if (b & 1) fill_rect(x + 2*s, y + j * s, s, s, col);
    }
}

/* 居中绘制字符串 */
void draw_ctr(char code *p, unsigned char y, unsigned char s, unsigned int col)
{
    unsigned char x = 0;
    char code *q = p;
    while (*q) { x += 4 * s; q++; }
    x = (unsigned char)(64 - x / 2);
    while (*p) {
        draw_ch(x, y, (unsigned char)(*p), s, col);
        x += 4 * s;
        p++;
    }
}

/* ---------- 两位共阳数码管动态扫描 ---------- */
code unsigned char seg7[10] = {0xC0,0xF9,0xA4,0xB0,0x99,
                               0x92,0x82,0xF8,0x80,0x90};

void t0_isr(void) interrupt 1
{
    TH0 = 0xF8; TL0 = 0xCD;          /* 约 2ms */
    DIG_T = 1; DIG_U = 1;            /* 先关两位 */
    if (dsel) { P2 = seg7[disp_u]; DIG_U = 0; }
    else      { P2 = seg7[disp_t]; DIG_T = 0; }
    dsel = !dsel;
}

/* ---------- 图形块 ---------- */
void draw_block(unsigned char id, unsigned int color)
{
    unsigned char x = (id & 7) * CELL;
    unsigned char y = (id >> 3) * CELL;
    fill_rect(x + 1, y + 1, CELL - 2, CELL - 2, color);
    fill_rect(x + 1, y + 1, 2, 2, BLACK);
    fill_rect(x + CELL - 3, y + 1, 2, 2, BLACK);
    fill_rect(x + 1, y + CELL - 3, 2, 2, BLACK);
    fill_rect(x + CELL - 3, y + CELL - 3, 2, 2, BLACK);
}

void draw_head(unsigned char id, unsigned char d)
{
    unsigned char x = (id & 7) * CELL;
    unsigned char y = (id >> 3) * CELL;
    fill_rect(x, y, CELL, CELL, HEAD);
    if (d == 0) { fill_rect(x + 3, y + 3, 3, 3, BLACK); fill_rect(x + 10, y + 3, 3, 3, BLACK); }
    else if (d == 2) { fill_rect(x + 3, y + 10, 3, 3, BLACK); fill_rect(x + 10, y + 10, 3, 3, BLACK); }
    else if (d == 1) { fill_rect(x + 10, y + 3, 3, 3, BLACK); fill_rect(x + 10, y + 10, 3, 3, BLACK); }
    else { fill_rect(x + 3, y + 3, 3, 3, BLACK); fill_rect(x + 3, y + 10, 3, 3, BLACK); }
}

void draw_apple(unsigned char id)
{
    unsigned char x = (id & 7) * CELL;
    unsigned char y = (id >> 3) * CELL;
    fill_rect(x + 3, y + 4, 10, 10, APPLE);
    fill_rect(x + 7, y + 2, 2, 3, BLACK);
}

/* ---------- 游戏逻辑 ---------- */
unsigned char rnd(void)
{
    static unsigned char s = 0x5A;
    s ^= (unsigned char)(s << 1);
    s ^= (unsigned char)(s >> 3);
    s ^= (unsigned char)(s << 4);
    if (s == 0) s = 0x5A;
    return s;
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
        id = rnd() % (COLS * ROWS);
        guard++;
    } while (on_snake(id) && guard < 200);
    foodx = id & 7;
    foody = id >> 3;
    draw_apple(id);
}

void init_game(void)
{
    h = 2; t = 0; len = 3;
    body[0] = (4 << 3) | 3;
    body[1] = (4 << 3) | 4;
    body[2] = (4 << 3) | 5;
    dir = 1; lock = 0; dead = 0;
    acnt = 0; disp_t = 0; disp_u = 0;
    fill_rect(0, 0, 128, 160, BLACK);
    draw_block(body[0], GREEN);
    draw_block(body[1], GREEN);
    draw_head(body[2], dir);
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
    unsigned char hx, hy, nid, eat, i, k, tid, oldid, x, y;
    oldid = body[h];
    hx = oldid & 7;
    hy = oldid >> 3;
    switch (dir) {
        case 0: if (hy == 0)        { dead = 1; return; } hy--; break;
        case 1: if (hx == COLS - 1) { dead = 1; return; } hx++; break;
        case 2: if (hy == ROWS - 1) { dead = 1; return; } hy++; break;
        case 3: if (hx == 0)        { dead = 1; return; } hx--; break;
    }
    nid = (hy << 3) | hx;
    eat = (nid == ((foody << 3) | foodx)) ? 1 : 0;
    k = t;
    for (i = 0; i < len; i++) {
        if (!(i == 0 && !eat) && body[k] == nid) { dead = 1; return; }
        k++; if (k >= MAXLEN) k = 0;
    }
    h++; if (h >= MAXLEN) h = 0;
    body[h] = nid;
    draw_block(oldid, GREEN);
    draw_head(nid, dir);
    if (eat) {
        if (len < MAXLEN) len++;
        if (acnt < 99) acnt++;
        disp_t = acnt / 10;
        disp_u = acnt % 10;
        place_food();
    } else {
        tid = body[t];
        x = (tid & 7) * CELL;
        y = (tid >> 3) * CELL;
        fill_rect(x, y, CELL, CELL, BLACK);
        t++; if (t >= MAXLEN) t = 0;
    }
}

/* ---------- 开始 / 结束画面 ---------- */
void show_start(void)
{
    fill_rect(0, 0, 128, 160, BLACK);
    draw_ctr("SNAKE", 30, 3, GREEN);
    draw_ctr("START", 118, 2, WHITE);
}

void show_over(void)
{
    fill_rect(0, 0, 128, 160, BLACK);
    draw_ctr("OVER", 55, 4, APPLE);
    draw_ctr("START", 126, 2, WHITE);
}

void wait_key(void)
{
    while (!BTN_U || !BTN_D || !BTN_L || !BTN_R);
    while (BTN_U && BTN_D && BTN_L && BTN_R);
}

void main(void)
{
    unsigned char i;

    P2 = 0xFF;
    DIG_T = 1; DIG_U = 1;
    lcd_init();

    TMOD = 0x01;
    TH0 = 0xF8; TL0 = 0xCD;
    ET0 = 1; EA = 1; TR0 = 1;

    show_start();
    wait_key();

    while (1) {
        init_game();
        while (!dead) {
            for (i = 0; i < 25; i++) {
                read_buttons();
                delay_ms(10);
            }
            lock = 0;
            game_step();
        }
        show_over();
        wait_key();
    }
}
