/**
  @file     passgen.h
  @brief    Header file for PASSGEN application
*/
#ifndef _PASSGEN_H_
#define _PASSGEN_H_

#include <gph-grid.h>
#include <util-str.h>
#include <win-tab.h>

#include "resource.h"

#define APP_COPYRIGHT   L"2026"
#define APP_FILE        L"pg.dat"
#define APP_LOG         L"pg.log"
#define APP_PAD         10
#define APP_TITLE       L"PASSMAN"
#define APP_VERSION     L"1.6.1"

#define LIST_FONT_NAME  L"Consolas"
#define LIST_FONT_SIZE  24

#define PASS_COLS       1
#define PASS_COUNT      16

// bring in appropriate version of library
#ifndef _DEBUG
#pragma comment(lib, "GPH.lib")
#pragma comment(lib, "NET.lib")
#pragma comment(lib, "UTIL.lib")
#pragma comment(lib, "WIN.lib")
#else
#pragma comment(lib, "GPHD.lib")
#pragma comment(lib, "NETD.lib")
#pragma comment(lib, "UTILD.lib")
#pragma comment(lib, "WIND.lib")
#endif

enum TABTYPE
{
    TAB_INVAL = -1,
    TAB_GENERATE,
    TAB_MODERATE,
    TAB_ABOUT,
    TAB_LAST
};

struct
{
    wchar_t bank[STR_XLARGE];
    ULONG   len;
    BOOL    locked;

    struct
    {
        wchar_t inst[STR_MEDIUM];
        wchar_t usr[STR_MEDIUM];
        wchar_t pwd[STR_MEDIUM];
    }sql;
}app;

WNDW        wnd;
TAB         tabs[TAB_LAST];
LOGGER      logger;
GPH         gph;
GRID        grid;
CLRPOOL     pool;
INDEX       font;
MOUSE       mouse;

void ConfigAbout(const TAB tab);
void ConfigGenerate(const TAB tab);
void ConfigModerate(const TAB tab);

BOOL SetupTabs(QUAD *dims);

#endif
