/**
  @file     passmanage-logic.c
  @brief    Source file for PASSGEN application
*/
#include "passmanage.h"

#define CLIPBOARD_ERROR         L"Unable to copy the selected item to the clipboard at the moment."
#define CLIPBOARD_SUCCESS       L"The selected item has been copied to the clipboard."

#define LIST_BACK_COLOR         GCOAL
#define LIST_FONT_NAME          L"Consolas"
#define LIST_FONT_SIZE          24
#define LIST_VIEW_SHRINK        0.95

#define PASS_COLS               1
#define PASS_COUNT              16
#define PASS_DEFAULT_BANK       L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!\"#$%&()*+`-./:;<=>?@[\\]^-'{|}~"
#define PASS_DEFAULT_LENGTH     20
#define PASS_SPIN_MIN           13
#define PASS_SPIN_MAX           50

#define SQL_CATALOG             L"PASSMAN"
#define SQL_PROMPT_CONFIG       L"Please enter the SQL server instance name and associated username/password:"

static SQL      sql = NULL;
static GPH      gph = {0};
static GRID     grid = {0};
static MOUSE    mouse = {0};
static CLRPOOL  pool = NULL;
static INDEX    font = -1;
static wchar_t  list[PASS_COUNT][STR_NORM] = {0};

// STATIC PROTOTYPES
static void ConfigDB(const HWND hwnd);
static void Defaults(void);
static BOOL DrawPassword(const QUAD cell, const INDEX index, void *userdata);
static void SetupDialog(void);
static BOOL SetupGDI(void);

/* handle user commands to the dialog window */
BOOL Command(const HWND hwnd, const WPARAM wp, const LPARAM lp)
{
    BOOL    checked = FALSE;
    BOOL    handled = TRUE;

    LTRACE(logger, IDS_TRACE_ENTER, L"Command()");

    if(lp == 0){}
    switch(LOWORD(wp))
    {
        case IDC_CHAR_LOCK:
            checked = !ButtonChecked(hwnd, IDC_CHAR_LOCK);
            LINFO(logger, IDS_CHAR_LOCK, (checked ? L"Locking" : L"Unlocking"));
            Enable(hwnd, IDC_CHAR_SET, checked);
            break;

        case IDC_CHAR_RESET:
            LINFO(logger, IDS_RESET_DIALOG);
            ResetDialog(hwnd);
            break;

        case IDC_GENERATE:
            LINFO(logger, IDS_PASSWORD_REGEN);
            GenPasswords(TRUE);
            DrawPasswords(hwnd);
            break;

        case IDC_PASS_GEN_LIST:
            switch(HIWORD(wp))
            {
                case STN_CLICKED:
                    // take mouse click and put it into perspective of the picture control
                    MouseScan(&mouse, NULL);
                    ScreenToClient(GetDlgItem(hwnd, IDC_PASS_GEN_LIST), &mouse.click);
                    LINFO(logger, IDS_MOUSE_CLICK, mouse.click.x, mouse.click.y);

                    // pass along re-calculated click to function to copy over to clipboard
                    CopyPassword(mouse.click);
                    break;
            }
            break;

        case IDC_CONFIG:
            ConfigDB(hwnd);
            break;

        default:
            handled = FALSE;
            break;
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"Command()");
    return(handled);
}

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

/* copy selected password to clipboard */
void CopyPassword(const POINT click)
{
    INDEX   idx = -1;
    wchar_t temp[STR_NORM] = {0};
    BOOL    success = FALSE;

    LTRACE(logger, IDS_TRACE_ENTER, L"CopyPassword()");

    idx = GridClick(grid, click, NULL, NULL, NULL);
    if(Clamped(idx, -1, PASS_COUNT))
    {
        // successfully identified the password to copy over
        StrCopy(temp, sizeof(temp), list[idx], 0);
        StrReplace(temp, sizeof(temp), L"&&", L"&", FALSE);
        success = StrClipboard(wnd.handl, L"%s", temp);

        LINFO(logger, IDS_COPY_PASSWORD_TO_CLIPBOARD, (success ? L"successfully" : L"unsuccessfully"));
        if(success)
        {
            Message(MSG_OK, wnd.handl, L"%s", CLIPBOARD_SUCCESS);
        }else{
            Message(MSG_ERR, wnd.handl, L"%s", CLIPBOARD_ERROR);
        }
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"CopyPassword()");
}

/* set in the defaults for the app */
static void Defaults(void)
{
    LTRACE(logger, IDS_TRACE_ENTER, L"Defaults()");

    MemClear(&app, sizeof(app));
    StrCopy(app.bank, sizeof(app.bank), PASS_DEFAULT_BANK, 0);
    app.len = PASS_DEFAULT_LENGTH;
    app.locked = TRUE;

    LTRACE(logger, IDS_TRACE_EXIT, L"Defaults()");
}

/* helper function to draw each password in the list */
static BOOL DrawPassword(const QUAD cell, const INDEX index, void *userdata)
{
    const long      count = PoolCount(pool);
    const COLORREF  clr = PoolColor((index % count), pool);

    LTRACE(logger, IDS_TRACE_ENTER, L"DrawPassword()");

    if(userdata == NULL)
    {
        GphFontColor(gph, clr, GTRANS);
        GphText(gph, &cell, ALIGN_LEFT, L"%s", list[index]);
        LINFO(logger, IDS_PASSWORD_TEXT_DRAWN, index, list[index]);
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"DrawPassword()");
    return(TRUE);
}

/* draw the grid list of passwords */
void DrawPasswords(const HWND hwnd)
{
    const HWND  plist = GetDlgItem(hwnd, IDC_PASS_GEN_LIST);

    LTRACE(logger, IDS_TRACE_ENTER, L"DrawPasswords()");

    if(GphPaint(gph, plist))
    {
        LINFO(logger, IDS_DRAWING_STARTING);

        GphClear(gph, NULL, LIST_BACK_COLOR);
        GridFunc(grid, NULL, DrawPassword);
        GphBlit(gph);
        GphPaint(gph, plist);

        LINFO(logger, IDS_DRAWING_COMPLETE);
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"DrawPasswords()");
}

/* create randomized passwords */
void GenPasswords(const BOOL grabconfig)
{
    long    n = 0;
    wchar_t af[STR_TINY] = {0};

    LTRACE(logger, IDS_TRACE_ENTER, L"GenPasswords()");

    if(grabconfig)
    {
        // reach back to dialog to update app config settings
        TextGet(wnd.handl, IDC_CHAR_SET, app.bank, sizeof(app.bank));
        TextGet(wnd.handl, IDC_PASS_LEN, af, sizeof(af));
        app.len = ToLong(af);
        app.locked = ButtonChecked(wnd.handl, IDC_CHAR_LOCK);
    }

    // generate all the passwords
    LINFO(logger, IDS_GENERATING_PASSWORDS, PASS_COUNT);
    for(n = 0; (n < PASS_COUNT); ++n)
    {
        StrPassword(app.bank, sizeof(app.bank), &list[n][0], sizeof(list[n]));
        list[n][app.len] = CHARNULL;
        StrReplace(list[n], sizeof(list[n]), L"&", L"&&", FALSE);
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"GenPasswords()");
}

/* revert dialog settings to default, regenerate passwords */
void ResetDialog(const HWND hwnd)
{
    LTRACE(logger, IDS_TRACE_ENTER, L"ResetDialog()");

    // set in defaults, place in dialog
    Defaults();
    SetupDialog();

    // now regenerate and draw the passwords
    GenPasswords(FALSE);
    DrawPasswords(hwnd);

    LTRACE(logger, IDS_TRACE_EXIT, L"ResetDialog()");
}

/* load in previously saved settings or save settings out to file */
BOOL Settings(const BOOL load)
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

    if(load && !success)
    {
        // load in some defaults
        Defaults();
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"Settings()");
    return(success);
}

/* configure dialog field controls */
static void SetupDialog(void)
{
    long        length = max(app.len, PASS_SPIN_MIN);

    LTRACE(logger, IDS_TRACE_ENTER, L"SetupDialog()");

    // stretch out the bitmap display area
    SendDlgItemMessage(wnd.handl, IDC_PASS_GEN_LIST, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)GphBmp(gph));
    LINFO(logger, IDS_PASS_LIST_IMAGE_SET);

    // apply spin control range of 1 - 50
    UpDownRange(wnd.handl, IDC_PASS_SPIN, PASS_SPIN_MIN, PASS_SPIN_MAX);
    TextSet(wnd.handl, IDC_PASS_LEN, L"%ld", length);
    LINFO(logger, IDS_PASS_LIST_LENGTH, length);

    // drop in the character bank
    TextSet(wnd.handl, IDC_CHAR_SET, L"%s", app.bank);

    // apply locking mechanism, if necessary
    ButtonCheck(wnd.handl, IDC_CHAR_LOCK, app.locked);
    Enable(wnd.handl, IDC_CHAR_SET, !app.locked);

    LTRACE(logger, IDS_TRACE_EXIT, L"SetupDialog()");
}

/* helper function to initialize win32 graphics */
static BOOL SetupGDI(void)
{
    QUAD    dims = {0};
    long    c = 0;

    BOOL    success = FALSE;

    LTRACE(logger, IDS_TRACE_ENTER, L"SetupGDI()");

    // adjust dialog client dimensions for password list
    if(Dims(wnd.handl, IDC_PASS_GEN_LIST, &dims, NULL))
    {
        // stand up the graphics
        Quad(0, 0, dims.cx, dims.cy, &dims);
        if(Gph(GetDlgItem(wnd.handl, IDC_PASS_GEN_LIST), dims, &gph))
        {
            LINFO(logger, IDS_GRAPHICS_OBJECT_CREATED, dims.cx, dims.cy);

            // put the list into a grid
            if(Grid(gph, &dims, &grid))
            {
                GridConfig(&grid, HEADER_NONE, PASS_COUNT, PASS_COLS);
                LINFO(logger, IDS_GRID_CREATED_AND_SET, PASS_COUNT, PASS_COLS);

                // create the font needed for the password list and set it tot he GPH object
                font = FontGDI(LIST_FONT_NAME, LIST_FONT_SIZE, TRUE, FALSE, FALSE);
                if((font >= 0) && GphFontSet(gph, font))
                {
                    LINFO(logger, IDS_FONT_CREATED_AND_SET, font);

                    // build the color pool for the passwords
                    Pool(&pool);
                    PoolClear(pool);
                    PoolAdd(GSEAGREEN, c++, pool);
                    PoolAdd(GORANGE, c++, pool);
                    PoolAdd(GLAVENDER, c++, pool);
                    PoolAdd(GKHAKI, c++, pool);
                    LINFO(logger, IDS_POOL_GENERATED);
                    success = TRUE;
                }
            }
        }
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"SetupGDI()");
    return(success);
}

/* start up application */
BOOL Standup(void)
{
    BOOL    success = FALSE;

    LTRACE(logger, IDS_TRACE_ENTER, L"Standup()");

    // set dialog caption and center on screen
    TextSet(wnd.handl, 0, L"%s %s", APP_TITLE, APP_VERSION);
    Center(wnd.handl, 0, NULL);

    LINFO(logger, IDS_ICON_SET);

    // stand up GDI graphics
    if(SetupGDI())
    {
        // configure the fields in the dialog
        SetupDialog();

        // all is well, move on
        GenPasswords(FALSE);
        DrawPasswords(wnd.handl);
        success = TRUE;
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"Standup()");
    return(success);
}

/* stop and tear down application */
void Shutdown(void)
{
    LTRACE(logger, IDS_TRACE_ENTER, L"Shutdown()");

    Settings(FALSE);
    PoolKill(&pool);
    FontKillGDI(font);
    GridKill(&grid);
    GphKill(&gph);
    WindowKill(&wnd);

    LTRACE(logger, IDS_TRACE_EXIT, L"Shutdown()");
}
