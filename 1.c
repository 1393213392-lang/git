#include <reg51.h>

void delay_ms(unsigned int ms)
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 120; j++);
}

void main(void)
{
    while (1) {
        P1 = ~0x01;      // 0000 0001 ? ????? (P1.0=0)
        delay_ms(300);

        P1 = ~0x02;      // 0000 0010 ? ????? (P1.1=0)
        delay_ms(300);

        P1 = ~0x04;      // 0000 0100 ? ????? (P1.2=0)
        delay_ms(300);
    }
}