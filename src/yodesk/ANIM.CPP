// Origin: fn_00428980, fn_004289f0, fn_00428a10, fn_00428a60, fn_00428ab0, fn_00428b40, fn_00428b60, fn_00428c20
#include "ANIM.H"
#if !_SPANISH
#include "TILE.H"
#endif

ActorAnimation::ActorAnimation()
{
    runtimeWord = 0;
    recordData = 0;
}

ActorAnimation::~ActorAnimation()
{
}

void ActorAnimation::initialize(short dataVal, short behavior, short extraWord,
    DWORD extraData)
{
    for (int frameIndex = 0; frameIndex < AnimationTileCount; ++frameIndex)
        slots[frameIndex] = -1;
    rawWord = dataVal;
    aiStyle = behavior;
    nEffect = -1;
    nHealth = 1;
    damage = 1;
    recordWord = extraWord;
    recordData = extraData;
}

void ActorAnimation::read(CFile* file)
{
    short dataVal;
    short behavior;
    short extraWord;
    DWORD extraData;
    char header8[8];
    char header16[16];
    short frameIds[AnimationTileCount];

    file->Read(header8, sizeof(header8));
    file->Read(header16, sizeof(header16));
    file->Read(&dataVal, sizeof(dataVal));
    file->Read(&behavior, sizeof(behavior));
    file->Read(&extraWord, sizeof(extraWord));
    file->Read(&extraData, sizeof(extraData));
    initialize(dataVal, behavior, extraWord, extraData);
    file->Read(frameIds, sizeof(frameIds));

    for (int frameIndex = 0; frameIndex < AnimationTileCount; frameIndex++)
        slots[frameIndex] = frameIds[frameIndex];
}

Tile* ActorAnimation::selectBaseFrame(int dy, int dx, CObArray* resources)
{
    return selectDirectionFrame(dy, dx, resources, 0);
}

#if _SPANISH
extern int symbolPhaseStart066, symbolPhaseStart067, symbolPhaseStart068, symbolPhaseStart069,
    symbolPhaseStart070, symbolPhaseStart071, symbolPhaseStart072, symbolPhaseStart073,
    symbolPhaseStart074, symbolPhaseStart075, symbolPhaseStart076;

#endif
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
        frameIndex = bankOffset + dx + 6;
    } else if (dy == -1) {
        frameIndex = bankOffset + dx + 3;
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

// Frame zero ignores mode; unlike selectDirectionFrame, no frame updates currentTileId.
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
