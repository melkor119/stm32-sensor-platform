#include "shell.h"

#include "../drivers/uart2.h"
#include "../drivers/uart_rx.h"
#include "../drivers/pwm.h"
#include "../drivers/lis3dsh.h"
#include "../drivers/systick.h" 
#include "mode.h"


typedef struct
{
    const char *name;
    const char *help;
    void (*fn)(int argc, char **argv);
} command_t;

static bool parse_brightness(const char *s, uint8_t *out)
{
    if (strcmp(s, "on") == 0)
    {
        *out = 100;
        return true;
    }
    else if (strcmp(s, "off") == 0)
    {
        *out = 0;
        return true;
    }

    char *end;
    long val = strtol(s, &end, 10);
    if (end == s || *end != '\0')
        return false;
    if (val < 0 || val > 100)
        return false;
    *out = (uint8_t)val;
    return true;
}

static void cmd_help(int argc, char **argv);
static void cmd_led(int argc, char **argv);
static void cmd_accel(int argc, char **argv);
static void cmd_stream(int argc, char **argv);
static void cmd_mode(int argc, char **argv);
static void cmd_info(int argc, char **argv);

static const command_t commands[] = {
    {"help", "list commands", cmd_help},
    {"led", "led <0-3> <0-100|on|off>", cmd_led},
    {"accel", "read X/Y/Z once (mg)", cmd_accel},
    {"stream", "stream on|off (20 Hz samples)", cmd_stream},
    {"mode", "mode compass|level|manual", cmd_mode},
    {"info", "clock, UID, uptime, dropped bytes", cmd_info}
};

static char line[64];
static uint8_t idx;
static bool overflow;

static void shell_execute(char *c)
{
    char *argv[8]; // max 8 words
    int argc = 0;
    for (char *tok = strtok(c, " "); tok && argc < 8; tok = strtok(NULL, " "))
        argv[argc++] = tok;
    if (argc == 0)
        return;
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    {
        if (strcmp(argv[0], commands[i].name) == 0)
        {
            commands[i].fn(argc, argv);
            return;
        }
    }
    printf("unknown command '%s', try 'help'\n", argv[0]);
}

void shell_feed(char c)
{
    switch (c)
    {
    case '\r':
    case '\n':
        uart2_puts("\r\n");
        if (overflow)
            uart2_puts("line too long, ignored\r\n");
        else if (idx > 0)
        {
            line[idx] = '\0';
            shell_execute(line);
        }
        idx = 0;
        overflow = false;
        uart2_puts("> ");
        break;

    case 0x08:
    case 0x7F:
        if (idx > 0 && !overflow)
        {
            idx--;
            uart2_write("\b \b", 3);
        }
        break;
    default:
        if (c < 0x20 || c >= 0x7F) // ignore
            break;
        if (idx < sizeof(line) - 1)
        {
            line[idx++] = c;
            uart2_putc(c);
        }
        else
            overflow = true; // ignore until enter (line[63] waits for null)
        break;
    }
}

static void cmd_help(int argc, char **argv)
{
    (void)argv; // avoid compiler warnings
    if (argc != 1)
    {
        printf("usage: help\n");
        return;
    }
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    {
        printf("%s\t%s\n", commands[i].name, commands[i].help);
    }
}

static void cmd_led(int argc, char **argv)
{
    if (argc != 3)
    {
        printf("usage: led <0-3> <0-100|on|off>\n");
        return;
    }

    if (argv[1][0] < '0' || argv[1][0] > '3' || argv[1][1] != '\0')
    {
        printf("led must be between 0-3\n");
        return;
    }

    int led = argv[1][0] - '0';

    uint8_t percent;
    if (!parse_brightness(argv[2], &percent))
    {
        printf("percent number must be between 0-100 and positive\n");
        return;
    }

    led_set(led, percent);
}

static void cmd_accel(int argc, char **argv)
{
    (void)argv; // avoid compiler warnings
    if (argc != 1)
    {
        printf("usage: accel\n");
        return;
    }

    accel_mg mg;
    accel_read(&mg);

    printf("X: %ld  Y: %ld  Z: %ld (mg)\n", mg.x, mg.y, mg.z);
}

static void cmd_mode(int argc, char **argv)
{
    if (argc != 2)
    {
        printf("usage: mode <compass|level|manual>\n");
        return;
    }

    const char *s = argv[1];
    if (strcmp(s, "manual") == 0)
    {
        g_mode = MODE_MANUAL;
        printf("mode set: %s\n", s);
        for (uint8_t i = 0; i < 4; i++)
            led_set(i, 0);
    }
    else if (strcmp(s, "compass") == 0)
    {
        g_mode = MODE_COMPASS;
        printf("mode set: %s\n", s);
    }
    else if (strcmp(s, "level") == 0)
    {
        g_mode = MODE_LEVEL;
        printf("mode set: %s\n", s);
    }
    else
    {
        printf("unknown mode '%s', use <compass|level|manual>\n", s);
    }
}

static void cmd_stream(int argc, char **argv)
{
    if (argc != 2)
    {
        printf("usage: stream on|off\n");
        return;
    }

    if (strcmp(argv[1], "on") == 0)
        g_stream = true;
    else if (strcmp(argv[1], "off") == 0)
        g_stream = false;
    else
        printf("usage: stream on|off\n");
}

static void cmd_info(int argc, char **argv)
{
    (void)argv; // avoid compiler warnings
    if (argc != 1)
    {
        printf("usage: info\n");
        return;
    }

    const uint32_t *uid = (const uint32_t *)0x1FFF7A10; // fixed memory addresses for factory prints
    uint16_t flash_kb = *(const uint16_t *)0x1FFF7A22;
    uint32_t s = millis() / 1000; // convert ms into s
    printf("SYSCLK 168 MHz, UID %08lX-%08lX-%08lX, flash %u KB\n",
           uid[2], uid[1], uid[0], flash_kb);
    printf("uptime %02lu:%02lu:%02lu, rx dropped %lu\n", 
        s/3600, (s/60) % 60, s % 60, rx_dropped);
}