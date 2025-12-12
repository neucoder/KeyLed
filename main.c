#include "stc8g.h"
#include <intrins.h>

#define FOSC 11059200UL
#define BAUD (65536 - FOSC / 4 / 115200)
char code *STCISPCMD = "@STCISP#";
char index;

#define CMD_ISP 1
#define CMD_LED_ON 2
#define CMD_LED_OFF 3

static const char code CMD_ISP_SEQ[] = "@STCISP#";
static const char code CMD_ON_SEQ[] = "ON";
static const char code CMD_OFF_SEQ[] = "OFF";

sbit KEY = P3 ^ 2;
sbit LED = P3 ^ 3;

unsigned char CheckCommand(char dat)
{
    static char buffer[10];
    static unsigned char index = 0;
    unsigned char i;
    unsigned char cmd_found = 0;

    buffer[index] = dat;

    if (index >= 7)
    {
        for (i = 0; i < 8; i++)
        {
            if (buffer[(index - 7 + i) % 10] != CMD_ISP_SEQ[i])
                break;
        }
        if (i == 8)
        {
            cmd_found = CMD_ISP;
        }
    }

    if (index >= 1)
    {
        if (buffer[(index - 1) % 10] == 'N' &&
            buffer[(index - 2) % 10] == 'O')
        {
            cmd_found = CMD_LED_ON;
        }
    }

    if (index >= 2)
    {
        if (buffer[(index - 2) % 10] == 'O' &&
            buffer[(index - 1) % 10] == 'F' &&
            buffer[index % 10] == 'F')
        {
            cmd_found = CMD_LED_OFF;
        }
    }

    index++;
    if (index >= 10)
        index = 0;

    if (cmd_found)
    {

        for (i = 0; i < 10; i++)
            buffer[i] = 0;
        index = 0;
    }

    return cmd_found;
}

void ExecuteCommand(unsigned char cmd_id)
{
    switch (cmd_id)
    {
    case CMD_ISP:
        IAP_CONTR = 0x60;
        break;

    case CMD_LED_ON:
        LED = 1;

        SBUF = 'O';
        while (!TI)
            ;
        TI = 0;
        SBUF = 'K';
        while (!TI)
            ;
        TI = 0;
        break;

    case CMD_LED_OFF:
        LED = 0; // ??LED
        SBUF = 'O';
        while (!TI)
            ;
        TI = 0;
        SBUF = 'K';
        while (!TI)
            ;
        TI = 0;
        break;

    default:
        SBUF = 'E';
        while (!TI)
            ;
        TI = 0;
        SBUF = 'R';
        while (!TI)
            ;
        TI = 0;
        SBUF = 'R';
        while (!TI)
            ;
        TI = 0;
        TI = 0;
        RI = 0;
        break;
    }
}

unsigned char cmd;
void uart_isr() interrupt 4
{
    if (RI)
    {
        RI = 0;

        cmd = CheckCommand(SBUF);
        if (cmd != 0)
        {
            ExecuteCommand(cmd);
        }
    }

    if (TI)
    {
        TI = 0;
    }
}

void delay_ms(unsigned int ms)
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 1000; j++)
            ;
}

void setPWM(unsigned char dh, bit cc)
{
    if (cc)
    {
        CCAPM1 = 0x42;
        PCA_PWM1 = 0x40;
        CCAP1L = 0x20;
        CCAP1H = dh;
        CR = 1;
    }
    else
    {
        CCAPM1 = 0x00;
        PCA_PWM1 = 0x00;
        CCAP1L = 0x00;
        CCAP1H = 0;
        CR = 0;
    }
}
unsigned char pwmMod = 0;
void main()
{

    P3M0 = 0x00;
    P3M1 = 0x00;
    KEY = 1;
    LED = 0;

    CCON = 0x00;
    CMOD = 0x08;
    CL = 0x00;
    CH = 0x00;

    SCON = 0x50;
    AUXR = 0x40;
    TMOD = 0x00;
    TH1 = BAUD >> 8;
    TL1 = BAUD;
    TR1 = 1;
    EA = 1;
    ES = 1;
    index = 0;

    while (1)
    {

        if (KEY == 0)
        {

            unsigned char mod = pwmMod % 4;
            switch (mod)
            {
            case 0:
                setPWM(0x10, 1);
                break;
            case 1:
                setPWM(0x40, 1);
                break;
            case 2:
                setPWM(0x60, 1);
                break;
            case 3:
                setPWM(0x40, 0);
                break;

            default:
                setPWM(0x77, 0);
                break;
            }
            pwmMod++;

            while (KEY == 0)
                ;
            delay_ms(10);
        }
    }
}