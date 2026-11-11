#include <afx.h>
#include <windows.h>
#include "BMPLIFE.H"
#include "RUNTIME.H"

// Restore the selected object before releasing a fully created DIB/DC pair.
GameBitmapSurface::~GameBitmapSurface()
{
    if (this->dc && this->previous) {
        SelectObject(this->dc, this->previous);
        DeleteObject(this->bitmap);
        DeleteDC(this->dc);
        this->previous = NULL;
        this->bitmap = NULL;
        this->dc = NULL;
    } else if (this->dc && this->bitmap && !this->previous) {
        DeleteObject(this->bitmap);
        DeleteDC(this->dc);
        this->dc = NULL;
        this->bitmap = NULL;
    } else if (this->bitmap && !this->dc) {
        DeleteObject(this->bitmap);
        this->bitmap = NULL;
    }

    if (this->palette)
        DeleteObject(this->palette);
}
