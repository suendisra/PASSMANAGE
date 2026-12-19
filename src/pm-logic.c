/**
  @file     passmanage-logic.c
  @brief    Source file for PASSGEN application
*/
#include "pm.h"
#include "pm-int.h"
#include <net-sql.h>
#include <win-prompt.h>

#define SQL_CATALOG             L"PASSMAN"
#define SQL_PROMPT_CONFIG       L"Please enter the SQL server instance name and associated username/password:"

static SQL      sql = NULL;

// STATIC PROTOTYPES
static void ConfigDB(const HWND hwnd);

/* attempt to establish connection to database */
static void ConfigDB(const HWND hwnd)
{
    if(PromptSQL(hwnd, SQL_PROMPT_CONFIG, app.sql.inst, sizeof(app.sql.inst), NULL, 0, NULL, 0, app.sql.usr, sizeof(app.sql.usr), app.sql.pwd, sizeof(app.sql.pwd)) == RESULT_SUCCESS)
    {
        // build and configure the sql connection
        if(Sql(hwnd, app.sql.inst, &sql))
        {
            SqlSource(sql, SQL_CATALOG, L"");
            SqlConfig(sql, app.sql.usr, app.sql.pwd);
            if(SqlConnect(sql, TRUE))
            {
                // enable dialog controls, grab user profile names
            }
        }
    }
}

/* helper function to initialize win32 graphics */
BOOL SetupTabs(QUAD *dims)
{
    BOOL    success = FALSE;

    LTRACE(logger, IDS_TRACE_ENTER, L"SetupGDI()");

    // adjust dialog client dimensions for password list
    if((dims != NULL) && Dims(wnd.handl, IDC_PASS_GEN_LIST, dims, NULL))
    {
        // stand up the graphics
        Quad(0, 0, dims->cx, dims->cy, dims);

        // create the tab dialogs
        success = Tab(wnd.handl, IDC_TAB, IDD_GENERATE, L"Generate", &tabs[TAB_GENERATE]);
        success &= Tab(wnd.handl, IDC_TAB, IDD_MODERATE, L"Moderate", &tabs[TAB_MODERATE]);
        success &= Tab(wnd.handl, IDC_TAB, IDD_ABOUT, L"About", &tabs[TAB_ABOUT]);

        // set up the tabs
        success &= SetupGenerate(*dims);
        success &= SetupModerate(*dims);
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"SetupGDI()");
    return(success);
}
