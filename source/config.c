#include "config.h"
#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int config_load(Config *cfg)
{
    FILE *fp = fopen(CONFIG_PATH, "r");
    if (!fp) return -1;

    char line[128];
    int found = 0;

    while (fgets(line, sizeof(line), fp))
    {
        unsigned int port;
        if (sscanf(line, "host=%63s", cfg->host) == 1)
        {
            found |= 1;
        } else if (sscanf(line, "port=%u", &port) == 1 && port > 0 && port <= 65535)
        {
            cfg->port = (unsigned short)port;
            found |= 2;
        }
    }
    fclose(fp);
    return found == 3 ? 0 : -1;
}

int config_save(const Config *cfg)
{
    FILE *fp = fopen(CONFIG_PATH, "w");
    if (!fp) return -1;
    fprintf(fp, "host=%s\nport=%u\n", cfg->host, cfg->port);
    return fclose(fp) == 0 ? 0 : -1;
}

static void strip_newline(char *s)
{
    s[strcspn(s, "\r\n")] = '\0';
}

int config_prompt(Config *cfg)
{
    char input[HOST_MAX + 8];

    iprintf("Server (host or host:port):\n");
    keyboardShow();
    char *ok = fgets(input, sizeof(input), stdin);
    if (!ok) return -1;

    strip_newline(input);

    unsigned long port = 3050;
    char *colon = strchr(input, ':');
    if (colon)
    {
        *colon = '\0';
        char *end;
        port = strtoul(colon + 1, &end, 10);
        if (end == colon + 1 || *end != '\0' || port == 0 || port > 65535)
        {
            iprintf("Invalid port\n");
            return -1;
        }
    }
    if (input[0] == '\0') {
        iprintf("Host can't be empty\n");
        return -1;
    }

    snprintf(cfg->host, sizeof(cfg->host), "%s", input);
    cfg->port = (unsigned short)port;
    return 0;

}
