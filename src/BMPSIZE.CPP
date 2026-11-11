#include "RUNTIME.H"

// Low-word DIB dimensions; a missing bitmap leaves both outputs untouched.
void GameBitmapSurface::extent(int *pWidth, int *pHeight)
{
    if (this->bitmap) {
        *pWidth = (int)this->info.biWidth;
        *pHeight = -(int)this->info.biHeight;
    }
}
