/**
  @file     passmanage.c
  @brief    Source file for STUDY application
*/
#include <net-std.h>

#include "pm.h"
#include "pm-int.h"

#include <util-file.h>
#include <util-mem.h>
#include <util-std.h>

// static prototypes
static void Defaults(void);
static BOOL Logging(const BOOL load);
static BOOL Settings(const BOOL load);
static BOOL Standup(void);
static void Shutdown(void);

/* wWinMain */
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previnst, LPWSTR cmd, int show)
{
    if(Logging(TRUE))
    {
        LTRACE(logger, IDS_TRACE_ENTER, L"wWinMain()");

        // instantiate win struct for windows config
        WinInit(instance, previnst, cmd, show);

        // load in any previously save settings
        if(!Settings(TRUE))
        {
            Defaults();
        }

        // create and run the main dialog
        if(Dialog(IDD_PASSMAN, NULL, &wnd))
        {
            LINFO(logger, IDS_DIALOG_CREATED, APP_TITLE);

            WindowConfig(Standup, NULL, Shutdown, &wnd);
            WindowFunc(TCN_SELCHANGE, (void*)TabChanged, &wnd);
            WindowIcon(IDI_PASSMAN, &wnd);
            LINFO(logger, IDS_DIALOG_CONFIGURED, APP_TITLE);

            Loop(wnd);
        }

        LTRACE(logger, IDS_TRACE_EXIT, L"wWinMain()");
        Logging(FALSE);
    }

    return(0);
}

/* set in the defaults for the app */
static void Defaults(void)
{
    LTRACE(logger, IDS_TRACE_ENTER, L"Defaults()");

    MemClear(&app, sizeof(app));
    DefaultsGenerate();
    DefaultsModerate();

    LTRACE(logger, IDS_TRACE_EXIT, L"Defaults()");
}

/* start up or shut down logging capabilites */
static BOOL Logging(const BOOL load)
{
    wchar_t path[STR_PATH] = {0};
    BOOL    success = FALSE;

    if(load)
    {
        // identify the path to log all application textual logs
        if(FolderApp(path, sizeof(path), L"%s", APP_LOG))
        {
            // create the logging object
            if(Log(path, &logger))
            {
                // pass the logging object to all DLLs which need it
                UtilLogger(logger);
                GphLogger(logger);
                NetLogger(logger);
                WinLogger(logger);
                success = TRUE;
            }
        }
    }else{
        // stop the logging process and perform cleanup
        success = LogKill(&logger);
    }

    return(success);
}

/* load in previously saved settings or save settings out to file */
static BOOL Settings(const BOOL load)
{
    const enum FILEMODE mode = (load ? FILE_READ : FILE_WRITE);

    CFILE               cf = NULL;
    wchar_t             path[STR_PATH] = {0};

    BOOL                success = FALSE;

    LTRACE(logger, IDS_TRACE_ENTER, L"Settings()");

    // get system path for save data
    if(FolderApp(path, sizeof(path), L"%s", APP_FILE))
    {
        // open save data
        if(FileOpen(mode, path, &cf))
        {
            // iterate through each file_save or file_load call for demos
            LINFO(logger, IDS_FILE_OPENED, (load ? L"reading" : L"writing"));
            if(load)
            {
                success = (FileRead(cf, &app, sizeof(app)) == sizeof(app));
                // TODO - decrypt (have user password data at rest)
            }else{
                // TODO - encrypt (have user password data at rest)
                success = (FileWrite(cf, &app, sizeof(app)) == sizeof(app));
            }

            LINFO(logger, IDS_FILE_FUNCTION, (success ? L"successfully" : L"UNSUCCESSFULLY"), (load ? L"read from" : L"writen to"), APP_FILE);
            FileClose(&cf);
        }
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"Settings()");
    return(success);
}

/* start up application */
static BOOL Standup(void)
{
    QUAD    dims = {0};
    BOOL    success = FALSE;

    LTRACE(logger, IDS_TRACE_ENTER, L"Standup()");

    // set dialog caption and center on screen
    TextSet(wnd.handl, 0, L"%s %s", APP_TITLE, APP_VERSION);
    Center(wnd.handl, 0, NULL);

    LINFO(logger, IDS_ICON_SET);

    // stand up GDI graphics
    if(SetupTabs(&dims))
    {
        if(SetupGenerate(dims) && SetupModerate(dims))
        {
            // configure the fields in the dialog
            ConfigAbout(tabs[TAB_ABOUT]);
            ConfigGenerate(tabs[TAB_GENERATE]);
            ConfigModerate(tabs[TAB_MODERATE]);
            success = TRUE;
        }
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"Standup()");
    return(success);
}

/* stop and tear down application */
static void Shutdown(void)
{
    LTRACE(logger, IDS_TRACE_ENTER, L"Shutdown()");

    Settings(FALSE);
    DestroyGenerate();
    WindowKill(&wnd);

    LTRACE(logger, IDS_TRACE_EXIT, L"Shutdown()");
}
