#ifndef BMPLIFE_H
#define BMPLIFE_H

#include <afxwin.h>
#include "GAMESIZE.H"

#pragma pack(1)

// Owned eight-bit WinG surface, including its palette and huge pixel buffer.
class GameBitmapSurface {
public:
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous;
    HPALETTE palette;
    BITMAPINFOHEADER info;
    RGBQUAD colors[DIB_COLOR_COUNT];
    unsigned char __huge *pixels;

    GameBitmapSurface(int width, int height);
    ~GameBitmapSurface();
    void extent(int *width, int *height);
    BOOL initializePalette();
    unsigned char __huge *dibPixels();
    UINT setColors(UINT start, UINT count, const RGBQUAD *colors);
    void copyPixels(const unsigned char *source, int width,
        int height, int sourceStride, int x, int y);
    void copyTransparent(const unsigned char *source, int width,
        int height, int x, int y, signed char key);
    void clear();
    void clear(unsigned char color);
    BOOL blitTo(CDC *dc, int destX, int destY,
        int width, int height, int sourceX, int sourceY);
};

#pragma pack()

#endif
