#include "RUNTIME.H"

UINT GameBitmapSurface::setColors(UINT firstColor, UINT colorCount,
    const RGBQUAD *paletteColors)
{
    if (dc == NULL)
        return 0;

    return WinGSetDIBColorTable(dc, firstColor, colorCount, paletteColors);
}
