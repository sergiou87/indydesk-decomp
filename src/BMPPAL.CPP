#include "RUNTIME.H"

BOOL GameBitmapSurface::initializePalette()
{
    palette = WinGCreateHalftonePalette();
    if (palette) {
        GetPaletteEntries(palette, 0, sizeof colors / sizeof colors[0],
            (PALETTEENTRY *)colors);
        // PALETTEENTRY is RGB, RGBQUAD is BGR; the original swaps only 26.
        for (int colorIndex = 0; colorIndex < 26; colorIndex++) {
            BYTE red = colors[colorIndex].rgbBlue;
            colors[colorIndex].rgbBlue = colors[colorIndex].rgbRed;
            colors[colorIndex].rgbRed = red;
        }
        return TRUE;
    }
    return FALSE;
}
