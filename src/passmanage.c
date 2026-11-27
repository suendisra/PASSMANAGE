/**
  @file     passmanage.c
  @brief    Source file for STUDY application
*/
#include "passmanage.h"

// static prototypes
static BOOL Logging(const BOOL load);

/* wWinMain */
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previnst, LPWSTR cmd, int show)
{
    if(Logging(TRUE))
    {
        LTRACE(logger, IDS_TRACE_ENTER, L"wWinMain()");

        // instantiate win struct for windows config
        WinInit(instance, previnst, cmd, show);

        // load in any previously save settings
        Settings(TRUE);

        // create and run the main dialog
        if(Dialog(IDD_PASSMANAGE, NULL, &wnd))
        {
            LINFO(logger, IDS_DIALOG_CREATED, APP_TITLE);

            WindowConfig(Standup, NULL, Shutdown, &wnd);
            WindowFunc(WM_PAINT, (void*)DrawPasswords, &wnd);
            WindowFunc(WM_COMMAND, (void*)Command, &wnd);
            WindowIcon(IDI_PASSMANAGE, &wnd);
            LINFO(logger, IDS_DIALOG_CONFIGURED, APP_TITLE);

            Loop(wnd);
        }

        LTRACE(logger, IDS_TRACE_EXIT, L"wWinMain()");
        Logging(FALSE);
    }

    return(0);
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
