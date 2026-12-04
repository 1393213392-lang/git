#include <reg51.h>

/* ? */
sbit N_R = P1^0;
sbit N_Y = P1^1;
sbit N_G = P1^2;
/* ? */
sbit S_R = P1^3;
sbit S_Y = P1^4;
sbit S_G = P1^5;
/* ? */
sbit E_R = P1^6;
sbit E_Y = P1^7;
sbit E_G = P2^0;
/* ? */
sbit W_R = P2^1;
sbit W_Y = P2^2;
sbit W_G = P2^3;

void delay_ms(unsigned int ms)
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 120; j++);
}

/* ????? */
void all_red(void)
{
    N_R = 0; S_R = 0; E_R = 0; W_R = 0;
    N_Y = 1; S_Y = 1; E_Y = 1; W_Y = 1;
    N_G = 1; S_G = 1; E_G = 1; W_G = 1;
}

/* ???,??? */
void ns_green(void)
{
    N_G = 0; S_G = 0; N_Y = 1; S_Y = 1; N_R = 1; S_R = 1;
    E_R = 0; W_R = 0; E_G = 1; W_G = 1; E_Y = 1; W_Y = 1;
}

/* ???,??? */
void ns_yellow(void)
{
    N_G = 1; S_G = 1; N_Y = 0; S_Y = 0; N_R = 1; S_R = 1;
    E_R = 0; W_R = 0; E_G = 1; W_G = 1; E_Y = 1; W_Y = 1;
}

/* ???,??? */
void ew_green(void)
{
    E_G = 0; W_G = 0; E_Y = 1; W_Y = 1; E_R = 1; W_R = 1;
    N_R = 0; S_R = 0; N_G = 1; S_G = 1; N_Y = 1; S_Y = 1;
}

/* ???,??? */
void ew_yellow(void)
{
    E_G = 1; W_G = 1; E_Y = 0; W_Y = 0; E_R = 1; W_R = 1;
    N_R = 0; S_R = 0; N_G = 1; S_G = 1; N_Y = 1; S_Y = 1;
}

/* ?????? 5 ?(?????) */
void blink_ns_green(void)
{
    unsigned char i;
    for (i = 0; i < 5; i++) {
        N_G = 0; S_G = 0; delay_ms(500);
        N_G = 1; S_G = 1; delay_ms(500);
    }
}

/* ?????? 5 ?(?????) */
void blink_ew_green(void)
{
    unsigned char i;
    for (i = 0; i < 5; i++) {
        E_G = 0; W_G = 0; delay_ms(500);
        E_G = 1; W_G = 1; delay_ms(500);
    }
}

void main(void)
{
    P1 = 0xFF;          /* ???? */
    P2 = 0xFF;

    all_red();          /* ??:????? */
    delay_ms(2000);

    while (1) {
        ns_green();       delay_ms(8000);   /* ??? ??? */
        blink_ns_green();                   /* ???? 5 ? */
        ns_yellow();      delay_ms(2000);   /* ??? 2s */

        ew_green();       delay_ms(8000);   /* ??? ??? */
        blink_ew_green();                   /* ???? 5 ? */
        ew_yellow();      delay_ms(2000);   /* ??? 2s */
    }
}