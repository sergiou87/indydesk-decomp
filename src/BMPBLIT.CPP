#include "RUNTIME.H"

// The complete bitmap view supplies the source HDC, not the destination CDC.
BOOL GameBitmapSurface::blitTo(CDC *pDestDC, int destX, int destY,
    int width, int height, int sourceX, int sourceY)
{
    if (this->dc == 0)
        return FALSE;

    HDC hDestDC = pDestDC->m_hDC;
    return WinGBitBlt(hDestDC, destX, destY, width, height,
        this->dc, sourceX, sourceY);
}
