#include "RUNTIME.H"
#include <string.h>

#pragma intrinsic(memset)

// Row-sized fills avoid overflowing Win16's 16-bit size_t on large surfaces.
void GameBitmapSurface::clear()
{
    int width, height;
    this->extent(&width, &height);

    unsigned char __huge *pixelBase = this->pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (long)width * row, 0, (UINT)width);
}

void GameBitmapSurface::clear(unsigned char color)
{
    int width, height;
    this->extent(&width, &height);

    unsigned char __huge *pixelBase = this->pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (long)width * row, color, (UINT)width);
}
