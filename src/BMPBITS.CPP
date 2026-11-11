#include "RUNTIME.H"

// Refresh the cache; huge addressing is needed for surfaces larger than 64K.
unsigned char __huge *GameBitmapSurface::dibPixels()
{
    pixels = (unsigned char __huge *)WinGGetDIBPointer(bitmap, NULL);
    return pixels;
}
