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

#define BLACK  0x0000
#define WHITE  0xFFFF
#define GREEN  0x07E0
#define HEAD   0x87E0
#define APPLE  0xF800

#define COLS   8
#define ROWS   8
#define CELL   16
#define MAXLEN 64
#define NG     21

unsigned char idata body[MAXLEN];
unsigned char h, t, len;
unsigned char dir;
unsigned char foodx, foody;
unsigned char dead, lock;
unsigned char acnt, best;

code signed char DX[4] = {0,1,0,-1};
code signed char DY[4] = {-1,0,1,0};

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
    write_dat16(x0); write_dat16(x1);
    write_cmd(0x2B);
    write_dat16(y0); write_dat16(y1);
    write_cmd(0x2C);
}

void fill_rect(unsigned char x, unsigned char y,
               unsigned char w, unsigned char h, unsigned int color)
{
    unsigned int n;
    unsigned char hi = color >> 8, lo = color & 0xFF;
    set_window(x, y, x + w - 1, y + h - 1);
    n = (unsigned int)w * h;
    DC_PIN = 1;
    while (n--) { spi_write(hi); spi_write(lo); }
}

void lcd_init(void)
{
    CS_PIN = 0;
    RST_PIN = 1; delay_ms(5);
    RST_PIN = 0; delay_ms(20);
    RST_PIN = 1; delay_ms(120);
    write_cmd(0x01); delay_ms(150);
    write_cmd(0x11); delay_ms(120);
    write_cmd(0xB1); write_dat(0x01); write_dat(0x2C); write_dat(0x2D);
    write_cmd(0xB4); write_dat(0x07);
    write_cmd(0xC0); write_dat(0xA2); write_dat(0x02); write_dat(0x84);
    write_cmd(0xC1); write_dat(0xC5);
    write_cmd(0xC3); write_dat(0x8A); write_dat(0x2A);
    write_cmd(0xC4); write_dat(0x8A); write_dat(0xEE);
    write_cmd(0xC5); write_dat(0x0E);
    write_cmd(0x36); write_dat(0xC8);
    write_cmd(0x3A); write_dat(0x05);
    write_cmd(0x13); delay_ms(10);
    write_cmd(0x29); delay_ms(100);
}

/* ---------- 3x5 字模�?-9 A B C E K N O R S T V ---------- */
code unsigned char lets[NG] = "0123456789ABCEKNORSTV";
code unsigned char font[NG][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
    {2,5,7,5,5},{7,5,6,5,6},{3,4,4,4,3},{7,4,6,4,7},{5,6,4,6,5},
    {5,7,5,5,5},{2,5,5,5,2},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
    {5,5,5,5,2}
};

void draw_ch(unsigned char x, unsigned char y, unsigned char c,
             unsigned char s, unsigned int col)
{
    unsigned char j, b, d;
    for (d = 0; d < NG; d++) if (lets[d] == c) break;
    if (d == NG) return;
    for (j = 0; j < 5; j++) {
        b = font[d][j];
        if (b & 4) fill_rect(x,       y + j * s, s, s, col);
        if (b & 2) fill_rect(x + s,   y + j * s, s, s, col);
        if (b & 1) fill_rect(x + 2*s, y + j * s, s, s, col);
    }
}

void draw_str(unsigned char x, unsigned char y, char code *p,
              unsigned char s, unsigned int col)
{
    while (*p) {
        draw_ch(x, y, (unsigned char)(*p), s, col);
        x += 4 * s;
        p++;
    }
}

void draw_num(unsigned char x, unsigned char y, unsigned char v,
              unsigned char s, unsigned int col)
{
    if (v > 9) {
        draw_ch(x, y, '0' + v / 10, s, col);
        draw_ch(x + 4 * s, y, '0' + v % 10, s, col);
    } else
        draw_ch(x, y, '0' + v, s, col);
}

/* ---------- 图形�?---------- */
void draw_block(unsigned char id)
{
    unsigned char x = (id & 7) * CELL;
    unsigned char y = (id >> 3) * CELL;
    fill_rect(x + 1, y + 1, CELL - 2, CELL - 2, GREEN);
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

/* ---------- 游戏内分数栏 ---------- */
void draw_score(void)
{
    fill_rect(0, 128, 128, 32, BLACK);
    fill_rect(40, 136, 10, 10, APPLE);
    draw_num(60, 134, acnt, 3, WHITE);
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
        id = rnd() & (COLS * ROWS - 1);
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
    acnt = 0;
    fill_rect(0, 0, 128, 160, BLACK);
    draw_block(body[0]);
    draw_block(body[1]);
    draw_head(body[2], dir);
    place_food();
    draw_score();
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
    unsigned char hx, hy, nx, ny, nid, eat, i, k, tid, oldid;
    oldid = body[h];
    hx = oldid & 7;
    hy = oldid >> 3;
    nx = (unsigned char)(hx + DX[dir]);
    ny = (unsigned char)(hy + DY[dir]);
    if (nx > 7 || ny > 7) { dead = 1; return; }
    nid = (ny << 3) | nx;
    eat = (nid == ((foody << 3) | foodx));
    k = t;
    for (i = 0; i < len; i++) {
        if (!(i == 0 && !eat) && body[k] == nid) { dead = 1; return; }
        k++; if (k >= MAXLEN) k = 0;
    }
    h++; if (h >= MAXLEN) h = 0;
    body[h] = nid;
    draw_block(oldid);
    draw_head(nid, dir);
    if (eat) {
        if (len < MAXLEN) len++;
        acnt++;
        draw_score();
        place_food();
    } else {
        tid = body[t];
        fill_rect((tid & 7) * CELL, (tid >> 3) * CELL, CELL, CELL, BLACK);
        t++; if (t >= MAXLEN) t = 0;
    }
}

/* ---------- 开�?/ 结束画面 ---------- */
void show_start(void)
{
    fill_rect(0, 0, 128, 160, BLACK);
    draw_str(34, 34, "SNAKE", 3, GREEN);
    draw_str(44, 118, "START", 2, WHITE);
}

void show_over(void)
{
    fill_rect(0, 0, 128, 160, BLACK);
    draw_str(40, 16, "OVER", 3, APPLE);
    draw_str(18, 58, "SCORE", 2, WHITE);
    draw_num(78, 58, acnt, 2, GREEN);
    draw_str(18, 88, "BEST", 2, APPLE);
    draw_num(66, 88, best, 2, APPLE);
    draw_str(44, 124, "START", 2, WHITE);
}

void wait_key(void)
{
    while (!BTN_U || !BTN_D || !BTN_L || !BTN_R);
    while (BTN_U && BTN_D && BTN_L && BTN_R);
}

void main(void)
{
    unsigned char i;

    best = 0;
    lcd_init();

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
        if (acnt > best) best = acnt;
        show_over();
        wait_key();
    }
}
