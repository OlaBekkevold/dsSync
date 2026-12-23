#include "connection.h"
#include "saveMenu.h"
#include "utils.h"
#include "config.h"
#include <nds.h>
#include <stdio.h>
#include <dswifi9.h>
#include <sys/socket.h>
#include <fat.h>
#include <dirent.h>


typedef struct
{
    char *buf;
    int pos;
    int cap;
} BufferSink;

int appendToBuffer(const char *data, int len, void *userData);
int getSaves();
int getLocalSaves();


int main(void)
{
    videoSetModeSub(MODE_0_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    dmaFillWords(0, BG_GFX_SUB, 128 * 1024);

    consoleDemoInit();
    Keyboard *kbd = keyboardDemoInit();
    kbd->OnKeyPressed = on_key_press;
    keyboardHide();

    if (isDSiMode())
    {
        iprintf("DSiMode enabled\n");
    } else
    {
        iprintf("DSiMode disabled\n");
    }

    iprintf("dsSync started\n");

    if (!fatInitDefault())
    {
        iprintf("Fat initialisation failed\n");
        return -1;
    }

    iprintf("Initializing Wifi...\n");
    if (!Wifi_InitDefault(WFC_CONNECT))
    {
        iprintf("Wifi connection failed\n");
        return -1;
    }
    iprintf("Wifi connection established\n");

    Config cfg = {0};
    if (config_load(&cfg) != 0)
    {
        while (config_prompt(&cfg) != 0)
        {
            iprintf("Try again\n");
        }
        if (config_save(&cfg) != 0) iprintf("Could not save config\n");
    }

    conn_set(cfg.host, cfg.port);

    getSaves();

    drawMenu();

    while (pmMainLoop())
    {
        int result = updateMenu();
        swiWaitForVBlank();
        int keys = keysDown();
        if (keys & KEY_SELECT)
        {
            conn_close();
            if (config_prompt(&cfg) == 0)
            {
                config_save(&cfg);
                conn_set(cfg.host, cfg.port);
            }
            getSaves();
            drawMenu();
        }
        if (keys & KEY_START) break;
    }
    conn_close();
    return 0;
}


int getLocalSaves()
{
    struct dirent *pent;
    DIR* pdir = opendir("/roms/nds");

    if (!pdir)
    {
        iprintf("Error opening directory\n");
        closedir(pdir);
        return -1;
    }


    DynArray arrStruct = initDynArray(5);
    if (arrStruct.arr == NULL)
    {
        iprintf("Realloc failed\n");
        return -1;
    }

    while ((pent = readdir(pdir)) != NULL)
    {
        appendDynArray(&arrStruct, pent->d_name);
    }
    populateSaves((const char * const *)arrStruct.arr, arrStruct.size);

    freeDynArray(&arrStruct);
    closedir(pdir);
    return 0;
}


int appendToBuffer(const char *data, int len, void *userData)
{
    BufferSink *sink = (BufferSink *)userData;
    if (sink->pos + len < sink->cap)
    {
        memcpy(sink->buf + sink->pos, data, len);
        sink->pos += len;
        sink->buf[sink->pos] = 0;
    } else
    {
        iprintf("Buffer overflow\n");
        return -1;
    }

    return 0;
}

int getSaves()
{
    if (conn_ensure_ready() == -1) return -1;

    char request[256];

    int n = sniprintf(request, sizeof(request),
                    "GET /saves HTTP/1.1\r\n"
                    "Host: %s:%u\r\n"
                    "User-Agent: DsSync\r\n\r\n",
                    g_conn.host, g_conn.port);
    if (n < 0 || n >= (int)sizeof(request))
    {
        iprintf("Request too long\n");
        return -1;
    }

    if (conn_send(request, (size_t)n) == -1) return -1;

    static char listBuf[2096];
    BufferSink sink = {listBuf, 0, sizeof(listBuf)};
    ResponseInfo info;
    // Make sure listBuf does not contain old data
    listBuf[0] = '\0';
    if (conn_recv(&info, appendToBuffer, &sink) == -1)
    {
        iprintf("Error receiving response from server\n");
        return -1;
    }


    DynArray arrStruct = initDynArray(5);
    if (arrStruct.arr == NULL)
    {
        iprintf("Realloc failed\n");
        return -1;
    }

    char *token = strtok(listBuf, "\r\n");
    while (token != NULL)
    {
        appendDynArray(&arrStruct, token);

        token = strtok(nullptr, "\r\n");
    }

    populateSaves((const char * const *)arrStruct.arr, arrStruct.size);

    freeDynArray(&arrStruct);
    return 0;
}