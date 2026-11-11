#ifndef FOURTH_DLL_IMPORTS_H
#define FOURTH_DLL_IMPORTS_H

#include <mmsystem.h>

// Real supplied DLL exports; no replacement implementations are provided.
extern "C" {
HDC FAR PASCAL WinGCreateDC(void);
BOOL FAR PASCAL WinGRecommendDIBFormat(BITMAPINFO FAR *info);
HBITMAP FAR PASCAL WinGCreateBitmap(HDC dc, BITMAPINFO FAR *info,
    void FAR * FAR *bits);
void FAR * FAR PASCAL WinGGetDIBPointer(HBITMAP bitmap, BITMAPINFO FAR *info);
HPALETTE FAR PASCAL WinGCreateHalftonePalette(void);
UINT FAR PASCAL WinGSetDIBColorTable(HDC dc, UINT start, UINT count,
    const RGBQUAD FAR *colors);
BOOL FAR PASCAL WinGBitBlt(HDC dest, int destX, int destY,
    int width, int height, HDC source, int sourceX, int sourceY);

typedef LPVOID LPMIXWAVE;

HANDLE FAR PASCAL WaveMixInit(void);
UINT FAR PASCAL WaveMixActivate(HANDLE session, BOOL active);
LPMIXWAVE FAR PASCAL WaveMixOpenWave(HANDLE session, LPCSTR filename,
    HINSTANCE instance, DWORD flags);
UINT FAR PASCAL WaveMixOpenChannel(HANDLE session, int channel, DWORD flags);
UINT FAR PASCAL WaveMixCloseChannel(HANDLE session, int channel, DWORD flags);
UINT FAR PASCAL WaveMixFreeWave(HANDLE session, LPMIXWAVE wave);
UINT FAR PASCAL WaveMixCloseSession(HANDLE session);
void FAR PASCAL WaveMixPump(void);

typedef struct {
    WORD wSize;
    HANDLE hMixSession;
    int iChannel;
    LPMIXWAVE lpMixWave;
    HWND hWndNotify;
    DWORD dwFlags;
    WORD wLoops;
} MIXPLAYPARAMS;

#define WMIX_USELRUCHANNEL 0x02

UINT FAR PASCAL WaveMixPlay(MIXPLAYPARAMS FAR *params);
}

#endif
