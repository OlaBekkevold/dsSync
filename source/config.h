#ifndef HTTPGET_CONFIG_H
#define HTTPGET_CONFIG_H

#define CONFIG_PATH "/dssync.ini"
#define HOST_MAX 64

typedef struct
{
    char host[HOST_MAX];
    unsigned int port;
} Config;

int config_load(Config *cfg);
int config_save(const Config *cfg);
int config_prompt(Config *cfg);

#endif
