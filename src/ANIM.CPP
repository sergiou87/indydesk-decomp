class ActorAnimation;

#include <afxcoll.h>
#include "GAME.H"
#include "TILE.H"

enum { AnimationTileCount = ANIMATION_TILE_COUNT, AnimationDirectionCount = ANIMATION_DIRECTION_COUNT };

ActorAnimation::ActorAnimation()
{
}

ActorAnimation::~ActorAnimation()
{
}


void ActorAnimation::initialize(int dataVal, int behavior)
{
    for (int frameIndex = 0; frameIndex < AnimationTileCount; ++frameIndex)
        slots[frameIndex] = -1;
    rawWord = dataVal;
    aiStyle = behavior;
    nEffect = -1;
    nHealth = 1;
    damage = 1;
}

// Record: two ignored header blocks, two words, then 24 signed tile IDs.
void ActorAnimation::read(CFile* file)
{
    int dataVal;
    int behavior;
    char header8[8];
    char header16[16];
    int frameIds[AnimationTileCount];

    file->Read(header8, sizeof(header8));
    file->Read(header16, sizeof(header16));
    file->Read(&dataVal, sizeof(dataVal));
    file->Read(&behavior, sizeof(behavior));
    initialize(dataVal, behavior);
    file->Read(frameIds, sizeof(frameIds));

    for (int frameIndex = 0; frameIndex < AnimationTileCount; frameIndex++)
        slots[frameIndex] = frameIds[frameIndex];
}

Tile* ActorAnimation::selectBaseFrame(int dy, int dx,
    CObArray* resources)
{
    return selectDirectionFrame(dy, dx, resources, 0);
}

// Select from three eight-slot banks; a negative slot falls back to slot 1.
Tile* ActorAnimation::selectDirectionFrame(int dy, int dx,
    CObArray* resources, int mode)
{
    int bankOffset;
    int frameIndex;

    // Unsupported modes and displacements leave the original locals unassigned.
    if (mode % 2) {
        if (mode == 1)
            bankOffset = AnimationDirectionCount;
        else if (mode == 3)
            bankOffset = 2 * AnimationDirectionCount;
    } else {
        bankOffset = 0;
    }

    if (dy == 1) {
        frameIndex = dx + bankOffset + 6;
    } else if (dy == -1) {
        frameIndex = dx + bankOffset + 3;
    } else if (dy == 0) {
        if (dx == -1)
            frameIndex = bankOffset;
        else if (dx == 0 || dx == 1)
            frameIndex = bankOffset + 1;
    }

    if (slots[frameIndex] < 0) {
        currentTileId = slots[1];
        return (Tile *)resources->GetAt(slots[1]);
    } else {
        currentTileId = slots[frameIndex];
        return (Tile *)resources->GetAt(slots[frameIndex]);
    }
}


// Frame zero ignores mode; later frames use banks 1 and 2.
// Unlike selectDirectionFrame, this leaves currentTileId alone.
Tile* ActorAnimation::selectFrame(int mode, int dy, int dx,
    int frame, CObArray* resources)
{
    if (dy == -1) {
        if (frame == 0) {
            if (slots[3] < 0)
                return NULL;
            return (Tile *)resources->GetAt(slots[3]);
        } else if (frame == 1) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 3] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 3]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 3] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 3]);
            }
        } else if (frame == 2) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 5] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 5]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 5] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 5]);
            }
        }
    } else if (dy == 1) {
        if (frame == 0) {
            if (slots[6] < 0)
                return NULL;
            return (Tile *)resources->GetAt(slots[6]);
        } else if (frame == 1) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 6] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 6]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 6] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 6]);
            }
        } else if (frame == 2) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 7] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 7]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 7] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 7]);
            }
        }
    } else if (dx == -1) {
        if (frame == 0) {
            if (slots[0] < 0)
                return NULL;
            return (Tile *)resources->GetAt(slots[0]);
        } else if (frame == 1) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount]);
            }
        } else if (frame == 2) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 2] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 2]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 2] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 2]);
            }
        }
    } else if (dx == 1) {
        if (frame == 0) {
            if (slots[1] < 0)
                return NULL;
            return (Tile *)resources->GetAt(slots[1]);
        } else if (frame == 1) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 1] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 1]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 1] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 1]);
            }
        } else if (frame == 2) {
            if (mode == 1) {
                if (slots[AnimationDirectionCount + 4] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[AnimationDirectionCount + 4]);
            } else if (mode == 2) {
                if (slots[2 * AnimationDirectionCount + 4] < 0)
                    return NULL;
                return (Tile *)resources->GetAt(slots[2 * AnimationDirectionCount + 4]);
            }
        }
    }
    return NULL;
}
