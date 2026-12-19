/**
@file     tab-about.c
@brief    Source file for PASSMAN application "About" tab
*/
#include "pm.h"
#include <util-mem.h>

#define ABOUT_FAIL_ALLOCATE_MEM     L"Application was unable to allocate enough memory to present this help information"
#define ABOUT_FAIL_LOAD_RESOURCE    L"Application was unable to load the help file resource to present"

/* opens resource about text file and places contexts in the text box */
void ConfigAbout(const TAB tab)
{
    HWND    handl = NULL;
    long    sz = 0;
    long    tsz = 0;
    wchar_t *temp = NULL;

    sz = ResourceSize(RSC_TYPE_TXT, IDR_ABOUT_TXT);
    tsz = ((sz + 1) * sizeof(wchar_t));
    if(Mem(tsz, &temp))
    {
        handl = TabHandle(tab);
        if(Resource(RSC_TYPE_TXT, IDR_ABOUT_TXT, temp, tsz))
        {
            TextSet(handl, IDC_ABOUT, L"%s", temp);
        }else{
            TextSet(handl, IDC_ABOUT, L"%s", ABOUT_FAIL_LOAD_RESOURCE);
        }

        Mem(0, &temp);
    }else{
        TextSet(handl, IDC_ABOUT, L"%s", ABOUT_FAIL_ALLOCATE_MEM);
    }
}
