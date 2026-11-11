#include "RUNTIME.H"

// Eight-bit WinG surface; the color table immediately follows its DIB header.
GameBitmapSurface::GameBitmapSurface(int width, int height)
{
    if (!WinGRecommendDIBFormat((BITMAPINFO *)&info)) {
        dc = 0;
        bitmap = 0;
        pixels = 0;
        return;
    }

    info.biHeight *= height;
    if (info.biHeight > 0)
        info.biHeight = -info.biHeight;
    info.biWidth = width;
    info.biClrUsed = sizeof colors / sizeof colors[0];
    // Original overflow: multiply as 16-bit int, then sign-extend to DWORD.
    info.biSizeImage = height * width;

    dc = WinGCreateDC();
    if (dc) {
        initializePalette();
        bitmap = WinGCreateBitmap(dc, (BITMAPINFO *)&info, 0);
        if (bitmap) {
            previous = SelectObject(dc, bitmap);
            pixels = dibPixels();
        } else {
            DeleteDC(dc);
            if (palette)
                DeleteObject(palette);
            dc = 0;
        }
    }
}
