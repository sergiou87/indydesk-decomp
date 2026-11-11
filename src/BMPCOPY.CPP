#include "RUNTIME.H"
#include <string.h>

// Clip at the right/bottom edges only; the source keeps its own row stride.
void GameBitmapSurface::copyPixels(const unsigned char *source,
    int width, int height, int sourceStride, int x, int y)
{
    unsigned char __huge *destRow;
    const unsigned char *sourceRow;
    int copyWidth;
    int copyHeight;
    int bitmapWidth;
    int bitmapHeight;

    this->extent(&bitmapWidth, &bitmapHeight);
    destRow = this->pixels + ((long)bitmapWidth * y + x);
    copyWidth = (width + x - 1 >= bitmapWidth)
        ? bitmapWidth - x : width;
    copyHeight = (height + y - 1 >= bitmapHeight)
        ? bitmapHeight - y : height;
    sourceRow = source;

    for (int row = copyHeight - 1; row >= 0; --row) {
        _fmemcpy(destRow, sourceRow, copyWidth * sizeof(*sourceRow));
        destRow += bitmapWidth;
        sourceRow += sourceStride;
    }
}

// Source rows are packed at width. Original signed key cannot match bytes >=128.
void GameBitmapSurface::copyTransparent(const unsigned char *source,
    int width, int height, int x, int y, signed char transparentKey)
{
    int bitmapWidth;
    int bitmapHeight;
    this->extent(&bitmapWidth, &bitmapHeight);

    unsigned char __huge *destRow =
        this->pixels + ((long)bitmapWidth * y + x);
    int copyWidth = (width + x - 1 >= bitmapWidth)
        ? bitmapWidth - x : width;
    int copyHeight = (height + y - 1 >= bitmapHeight)
        ? bitmapHeight - y : height;
    const unsigned char *sourceRow = source;

    for (int row = 0; row < copyHeight; ++row) {
        for (int column = 0; column < copyWidth; ++column) {
            if (sourceRow[column] != transparentKey)
                destRow[column] = sourceRow[column];
        }
        destRow += bitmapWidth;
        sourceRow += width;
    }
}
