#include "stc8g.h"
#include <intrins.h>
#include <string.h>

#define FOSC 11059200UL
#define BAUD (65536 - FOSC / 4 / 115200)
#define RX_BUFFER_SIZE 32

char code *STCISPCMD = "@STCISP#";
char index;

#define CMD_NONE 0
#define CMD_ISP 1
#define CMD_LED_ON 2
#define CMD_LED_OFF 3
#define CMD_STATUS 4
#define CMD_PWM_SET 5
#define CMD_HELP 6
#define PWM1 7
#define PWM2 8
#define PWM3 9
#define PWM_OFF 10

void setPWM(unsigned char dh, bit cc);


sbit KEY = P3 ^ 2;
sbit LED = P3 ^ 3;

char rx_buffer[RX_BUFFER_SIZE];
unsigned char rx_index = 0;
bit rx_complete = 0;

void SendString(char *str)
{
    unsigned char i = 0;
    while (str[i] != '\0')
    {
        SBUF = str[i];
        while (!TI)
            ;
        TI = 0;
        i++;
    }
}

void SendChar(char c)
{
    SBUF = c;
    while (!TI)
        ;
    TI = 0;
}

unsigned char CompareString(char *str1, char *str2)
{
    unsigned char i = 0;
    while (str1[i] != '\0' && str2[i] != '\0')
    {
        if (str1[i] != str2[i])
            return 0;
        i++;
    }
    return (str1[i] == '\0' && str2[i] == '\0');
}

unsigned char CheckCommand(char *buffer)
{
    if (CompareString(buffer, "@STCISP#"))
        return CMD_ISP;
    else if (CompareString(buffer, "ON"))
        return CMD_LED_ON;
    else if (CompareString(buffer, "OFF"))
        return CMD_LED_OFF;
    else if (CompareString(buffer, "STATUS"))
        return CMD_STATUS;
    else if (CompareString(buffer, "PWM"))
        return CMD_PWM_SET;
    else if (CompareString(buffer, "HELP"))
        return CMD_HELP;
    else if (CompareString(buffer, "PWM1"))
        return PWM1;
    else if (CompareString(buffer, "PWM2"))
        return PWM2;
    else if (CompareString(buffer, "PWM3"))
        return PWM3;
    else if (CompareString(buffer, "PWM_OFF"))
        return PWM_OFF;
    else
        return CMD_NONE;
}

void ExecuteCommand(unsigned char cmd_id)
{
    switch (cmd_id)
    {
    case CMD_ISP:
        SendString("Entering ISP mode...\r\n");
        IAP_CONTR = 0x60;
        break;

    case CMD_LED_ON:
        LED = 1;
        SendString("LED ON\r\n");
        break;

    case CMD_LED_OFF:
        LED = 0;
        SendString("LED OFF\r\n");
        break;

    case CMD_STATUS:
        SendString("System Status:\r\n");
        SendString("LED: ");
        if (LED)
            SendString("ON\r\n");
        else
            SendString("OFF\r\n");
        SendString("KEY: ");
        if (KEY)
            SendString("Released\r\n");
        else
            SendString("Pressed\r\n");
        break;

    case CMD_PWM_SET:
        SendString("PWM mode toggled\r\n");
        break;

    case PWM1:
        setPWM(0x10, 1);
        SendString("PWM1\r\n");
        
        break;

    case PWM2:
        setPWM(0x40, 1);
        SendString("PWM2\r\n");
       
        break;
        
    case PWM3:
        setPWM(0x60, 1);
        SendString("PWM3\r\n");
        
        break;
    
    case PWM_OFF:
        SendString("PWM OFF\r\n");
        setPWM(0x00, 0);
        break;
    case CMD_HELP:
        SendString("Available commands:\r\n");
        SendString("ON - Turn LED on\r\n");
        SendString("OFF - Turn LED off\r\n");
        SendString("STATUS - Show system status\r\n");
        SendString("PWM - Toggle PWM mode\r\n");
        SendString("HELP - Show this help\r\n");
        break;

    default:
        SendString("Unknown command. Type HELP for available commands.\r\n");
        break;
    }
}

unsigned char cmd;
void uart_isr() interrupt 4
{
    unsigned char i;
		char received = SBUF;
    if (RI)
    {
        RI = 0;
        

        if (received == '\n' || received == '\r')
        {
            if (rx_index > 0)
            {
                rx_buffer[rx_index] = '\0';
                rx_complete = 1;
            }
        }
        else if (rx_index < RX_BUFFER_SIZE - 1)
        {
            rx_buffer[rx_index++] = received;
        }
        else
        {
            rx_index = 0;
            for (i = 0; i < RX_BUFFER_SIZE; i++)
                rx_buffer[i] = 0;
            SendString("Buffer overflow!\r\n");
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
        if (rx_complete)
        {
            unsigned char i;
            cmd = CheckCommand(rx_buffer);
            ExecuteCommand(cmd);

            rx_index = 0;
            rx_complete = 0;
            for (i = 0; i < RX_BUFFER_SIZE; i++)
                rx_buffer[i] = 0;
        }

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
                setPWM(0x77, 0);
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