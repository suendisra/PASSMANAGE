/**
  @file     passgen.h
  @brief    Header file for PASSGEN application
*/
#ifndef _PASSGEN_H_
#define _PASSGEN_H_

#include <net-sql.h>

#include <gph-font.h>
#include <gph-grid.h>
#include <gph-pool.h>

#include <util-file.h>
#include <util-math.h>
#include <util-mem.h>
#include <util-std.h>
#include <util-str.h>

#include <win-prompt.h>

#include "resource.h"

#define APP_COPYRIGHT   L"2026"
#define APP_FILE        L"pg.dat"
#define APP_LOG         L"pg-log.txt"
#define APP_PAD         10
#define APP_TITLE       L"PASSMANAGE"
#define APP_VERSION     L"1.6.1"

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

WNDW    wnd;
LOGGER  logger;

/**
  @fn           void Command(const HWND hwnd, const WPARAM wp, const LPARAM lp)
  @brief        handle user commands to the dialog window
  @return       TRUE if command was handled, FALSE otherwise
*/
BOOL Command(const HWND hwnd, const WPARAM wp, const LPARAM lp);

/**
  @fn           void CopyPassword(const POINT click);
  @brief        copy selected password to clipboard
*/
void CopyPassword(const POINT click);

/**
  @fn           void DrawPasswords(void)
  @brief        draw the list of passwords that have been generated
*/
void DrawPasswords(const HWND hwnd);

/**
  @fn           void GenPasswords(const BOOL grabconfig)
  @brief        generate the passwords, pulling in dialog settings if specified
  @param[in]    grabconfig if true, grabs current configuration in dialog
*/
void GenPasswords(const BOOL grabconfig);

/**
  @fn           void ResetDialog(void)
  @brief        Force dialog configuration to return to default
*/
void ResetDialog(const HWND hwnd);

/**
  @fn           BOOL Settings(const BOOL load)
  @brief        load in previously saved settings or save settings out to file
  @param[in]    load if true, attempts to load settings file; false writes to it
  @return       true if successful, false otherwise
*/
BOOL Settings(const BOOL load);

/**
  @fn           BOOL Standup(void)
  @brief        start up application
  @return       true if successful, false otherwise
*/
BOOL Standup(void);

/**
  @fn           void Shutdown(void)
  @brief        stop and tear down application
*/
void Shutdown(void);

#endif
