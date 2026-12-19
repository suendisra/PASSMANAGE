/**
  @file     tab-generate.c
  @brief    Source file for PASSMAN application "Generate" tab
*/
#include "pm.h"
#include <util-std.h>
#include <gph-font.h>

#define CLIPBOARD_ERROR         L"Unable to copy the selected item to the clipboard at the moment."
#define CLIPBOARD_SUCCESS       L"The selected item has been copied to the clipboard."

#define LIST_BACK_COLOR         GCOAL
#define LIST_VIEW_SHRINK        0.95

#define PASS_DEFAULT_BANK       L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!\"#$%&()*+`-./:;<=>?@[\\]^-'{|}~"
#define PASS_DEFAULT_LENGTH     20

#define PASS_SPIN_MIN           13
#define PASS_SPIN_MAX           50

static wchar_t  list[PASS_COUNT][STR_NORM] = {0};

/**
  @fn           void CopyPassword(const POINT click);
  @brief        copy selected password to clipboard
*/
void CopyPassword(const POINT click);

static BOOL DrawPassword(const QUAD cell, const INDEX index, void *userdata);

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

static BOOL Command(const HWND hwnd, const WPARAM wp, const LPARAM lp);

/* handle user commands to the dialog window */
static BOOL Command(const HWND hwnd, const WPARAM wp, const LPARAM lp)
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

        default:
            handled = FALSE;
            break;
    }

    LTRACE(logger, IDS_TRACE_EXIT, L"Command()");
    return(handled);
}

/* opens resource about text file and places contexts in the text box */
void ConfigGenerate(const TAB tab)
{
    HWND    handl = TabHandle(tab);
    long    length = max(app.len, PASS_SPIN_MIN);

    LTRACE(logger, IDS_TRACE_ENTER, L"SetupDialog()");

    // stretch out the bitmap display area
    SendDlgItemMessage(handl, IDC_PASS_GEN_LIST, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)GphBmp(gph));
    LINFO(logger, IDS_PASS_LIST_IMAGE_SET);

    // apply spin control range of 1 - 50
    UpDownRange(handl, IDC_PASS_SPIN, PASS_SPIN_MIN, PASS_SPIN_MAX);
    TextSet(handl, IDC_PASS_LEN, L"%ld", length);
    LINFO(logger, IDS_PASS_LIST_LENGTH, length);

    // drop in the character bank
    TextSet(handl, IDC_CHAR_SET, L"%s", app.bank);

    // apply locking mechanism, if necessary
    ButtonCheck(handl, IDC_CHAR_LOCK, app.locked);
    Enable(handl, IDC_CHAR_SET, !app.locked);

    LTRACE(logger, IDS_TRACE_EXIT, L"SetupDialog()");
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

void DefaultsGenerate(void)
{
    StrCopy(app.bank, sizeof(app.bank), PASS_DEFAULT_BANK, 0);
    app.len = PASS_DEFAULT_LENGTH;
    app.locked = TRUE;
}

void DestroyGenerate(void)
{
    PoolKill(&pool);
    FontKillGDI(font);
    GridKill(&grid);
    GphKill(&gph);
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
    const HWND  hwnd = TabHandle(tabs[TAB_GENERATE]);
    long        n = 0;
    wchar_t     af[STR_TINY] = {0};

    LTRACE(logger, IDS_TRACE_ENTER, L"GenPasswords()");

    if(grabconfig)
    {
        // reach back to dialog to update app config settings
        TextGet(hwnd, IDC_CHAR_SET, app.bank, sizeof(app.bank));
        TextGet(hwnd, IDC_PASS_LEN, af, sizeof(af));
        app.len = ToLong(af);
        app.locked = ButtonChecked(hwnd, IDC_CHAR_LOCK);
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
    DefaultsGenerate();

    // now regenerate and draw the passwords
    GenPasswords(FALSE);
    DrawPasswords(hwnd);

    LTRACE(logger, IDS_TRACE_EXIT, L"ResetDialog()");
}

BOOL SetupGenerate(const QUAD dims)
{
    QUAD    client = {0};
    HWND    hwnd = TabHandle(tabs[TAB_GENERATE]);
    long    c = 0;
    BOOL    success = FALSE;

    Dims(hwnd, IDC_PASS_GEN_LIST, NULL, &client);
    if(Gph(GetDlgItem(hwnd, IDC_PASS_GEN_LIST), client, &gph))
    {
        LINFO(logger, IDS_GRAPHICS_OBJECT_CREATED, client.cx, client.cy);

        // put the list into a grid
        if(Grid(gph, &client, &grid))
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

                // set up the dialog procedure to handle commands
                success = TabProc(Command, tabs[TAB_GENERATE]);
            }
        }
    }

    return(success);
}
