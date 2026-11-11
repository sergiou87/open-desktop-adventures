// Origin: fn_00421de0, fn_00421e90, fn_00421eb0, fn_00421f00, fn_00421fa0, fn_00421fc0, fn_00422030, fn_004220a0, fn_004220c0, fn_00422140, fn_00422260, fn_004222b0, fn_00422460, fn_00422480, fn_004224d0, fn_00422580, fn_004225d0, fn_00422620, fn_00422820, fn_00422860, fn_00422b20, fn_00422c30, fn_00422d20, fn_00423080, fn_004233c0, fn_00423560, fn_004235e0, fn_00423660, fn_004236a0, fn_004238d0, fn_00424240, fn_00424f90, fn_00425010, fn_00425030, fn_00425080, fn_00425100, fn_00425120, fn_004251b0, fn_00425220, fn_00425240, fn_004252b0, fn_00425300, fn_00425340, fn_00425580, fn_00425630, fn_00425870, fn_004258f0, fn_00425910, fn_00425930, fn_00425970, fn_00425d50, fn_00426130, fn_00426510, fn_00426520, fn_00426870, fn_00426bc0, fn_00426f10, fn_00426f20, fn_00426ff0, fn_00427100, fn_00427170, fn_00427260, fn_00427300, fn_004273c0, fn_00427470, fn_004274a0, fn_004277a0, fn_00427a40, fn_00427a70, fn_00427aa0, fn_00427ae0, fn_00427c80
#include <afxwin.h>
#include <afxcoll.h>
#include <afxcmn.h>
#include <afxdlgs.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "WORLD.H"
#include "DESKDOC.H"
#include "BMPDECL.H"
#include "TILE.H"
#include "ZENTITY.H"
#include "ITEMPLAC.H"
#include "WORLDGEN.H"
#include "DESKCPP.H"
#include "ZACTION.H"
#include <stdio.h>
#include "MAPCELL.H"
#include "DESKVIEW.H"
#include "WORLDDLG.H"
#include "BITMAP.H"
#include "PUZZLE.H"
#include "ANIM.H"
#include <ctype.h>
#include "ZONETYPE.H"

enum { ZoneTileLayers = ZONE_LAYER_COUNT };
enum {
    RegionInside = 0,
    RegionTop = 2,
    RegionBottom = 3,
    RegionLeft = 4,
    RegionRight = 5,
    RegionCorner = 99
};

// ---- 0x421de0 ZENTITY.CPP

ZoneEntity::ZoneEntity()
{
    id = -1;
    x = -1;
    y = -1;
    damage = 0;
    active = 1;
    aiPhase = 0;
    secondaryX = 0;
    secondaryY = 0;
    shot_dx = 0;
    shot_dy = 0;
    projectileStep = 0;
    behaviorCount = falling = 0;
    retreat = auxWord = 0;
    legacyFrame = 0;
    sequenceIndex = 0;
    moveDelay = 0;
    wanderDirection = 1;
    unusedSavedWord = 0;
    initialFramePending = 1;
}
// ---- 0x421eb0 ZENTITY.CPP

ZoneEntity::~ZoneEntity()
{
}
// ---- 0x421f00 ZENTITY.CPP

Tile::Tile()
{
    flags = 0;
    name = "";
#if _SPANISH
    recordWord = 0;
#endif
}
// ---- 0x421fc0 ZENTITY.CPP

Tile::~Tile()
{
}
// ---- 0x422030 ZENTITY.CPP

ZoneHotspot::ZoneHotspot()
{
    type = ZOBJ_QUEST_ITEM;
    x = y = 0;
    enabled = 0;
    param = -1;
}
// ---- 0x4220c0 ZENTITY.CPP

ZoneHotspot::ZoneHotspot(ULONG objectType, short objectX, short objectY)
{
    // This overload leaves enabled for its caller to set.
    type = objectType;
    x = objectX;
    y = objectY;
    param = -1;
}
// ---- 0x422140 ZENTITY.CPP

void ZoneHotspot::readTypedRecord(CFile* file)
{
    short recordExtra;
    short recordWords[3];

    file->Read(&type, sizeof(type));
    file->Read(recordWords, sizeof(recordWords));
    x = recordWords[0];
    y = recordWords[1];
    enabled = recordWords[2];

    switch (type) {
    default:
        file->Read(&recordExtra, sizeof(recordExtra));
        param = -1;
        enabled = 1;
        break;

    case ZOBJ_QUEST_ITEM:
    case ZOBJ_QUEST_NPC:
    case ZOBJ_QUEST_WEAPON:
    case ZOBJ_MAP_ITEM:
        file->Read(&recordExtra, sizeof(recordExtra));
        param = recordExtra;
        enabled = 0;
        break;

    case ZOBJ_VEHICLE_TO:
    case ZOBJ_VEHICLE_BACK:
    case ZOBJ_DOOR_IN:
    case ZOBJ_ITEM_LOCK:
    case ZOBJ_XWING_FROM_DAGOBAH:
    case ZOBJ_XWING_TO_DAGOBAH:
        file->Read(&recordExtra, sizeof(recordExtra));
        param = recordExtra;
        enabled = 1;
        break;

    case ZOBJ_ITEM:
    case ZOBJ_NPC:
    case ZOBJ_WEAPON:
        file->Read(&recordExtra, sizeof(recordExtra));
        param = recordExtra;
        enabled = 1;
        break;
    }
}
// ---- 0x422260 ZENTITY.CPP

ZoneHotspot::~ZoneHotspot()
{
}
// ---- 0x4222b0 ZENTITY.CPP

Zone::Zone(short zoneWidth, short zoneHeight)
{
    int column, row;

    width = zoneWidth;
    height = zoneHeight;
    entered = 0;
    // The constructor uses [x][y], unlike the [y][x] cell accessors.
    for (column = 0; column < width; column++)
        for (row = 0; row < height; row++) {
            tiles[column][row][0] = -1;
            tiles[column][row][1] = -1;
            tiles[column][row][2] = -1;
        }
    type = ZONE_TYPE_EMPTY;
    savedState[0] = 0;
    savedState[1] = -1;
    trailingStateA = -1;
    trailingStateB = -1;
}

// ---- 0x422480 ZENTITY.CPP

ZoneHotspot* Zone::findEnabledHotspot(int x, int y)
{
    ZoneHotspot* result = 0;
    int count = objects.GetSize();
    for (int objectIndex = 0; objectIndex < count; ++objectIndex) {
        ZoneHotspot* object = (ZoneHotspot*)objects[objectIndex];
        if (object->x == x && object->y == y && object->enabled == 1) {
            result = object;
            break;
        }
    }
    return result;
}
// ---- 0x4224d0 ZENTITY.CPP

int Zone::classify(int x, int y)
{
    int result;

    if (x >= 0 && x < width && y >= 0 && y < height)
        result = RegionInside;
    else if (type == ZONE_TYPE_ROOM)
        result = 1;
    else if (x < 0 && y >= 0 && y < height)
        result = RegionLeft;
    else if (x >= width && y >= 0 && y < height)
        result = RegionRight;
    else if (y < 0 && x >= 0 && x < width)
        result = RegionTop;
    else if (y >= height && x >= 0 && x < width)
        result = RegionBottom;
    else
        result = RegionCorner;

    return result;
}
// ---- 0x422580 ZENTITY.CPP

short Zone::cell(int x, int y, int layer)
{
    if (x < 0 || y < 0 || x >= width || y >= height ||
        layer < 0 || layer > ZoneTileLayers - 1)
        return -1;

    return tiles[y][x][layer];
}
// ---- 0x4225d0 ZENTITY.CPP

void Zone::setCell(int x, int y, int layer, short value)
{
    if (x < 0 || y < 0 || x >= width || y >= height ||
        layer < 0 || layer > ZoneTileLayers - 1)
        return;

    tiles[y][x][layer] = value;
}
// ---- 0x422620 ZENTITY.CPP

Zone::~Zone()
{
    int index, count;

    count = objects.GetSize();
    for (index = 0; index < count; index++)
        delete objects[index];
    objects.RemoveAll();

    count = actions.GetSize();
    for (index = 0; index < count; index++)
        delete actions[index];
    actions.RemoveAll();

    count = entities.GetSize();
    for (index = 0; index < count; index++)
        delete entities[index];
    entities.RemoveAll();

    reqIds.RemoveAll();
    outIds.RemoveAll();
    useIds.RemoveAll();
    auxiliaryIds.RemoveAll();
}
// ---- 0x422820 ZENTITY.CPP

void Zone::enableLoadedHotspots()
{
    int count = objects.GetSize();
    for (int objectIndex = 0; objectIndex < count; ++objectIndex) {
        ZoneHotspot* object = (ZoneHotspot*)objects[objectIndex];
        switch (object->type) {
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
        case ZOBJ_DOOR_IN:
        case ZOBJ_DOOR_OUT:
            object->enabled = 1;
            break;
        }
    }
}
// ---- 0x422860 ZENTITY.CPP

int Zone::damageEntity(int x, int y, CObArray *animations, int damage,
    CDeskcppDoc *state, CDeskcppView *view)
{
    int entityCount = entities.GetSize();
    int animationId;
    int animationCount = animations->GetSize();
    int entityIndex;
    ZoneEntity *entity;
    ActorAnimation *animation;
    int dropId;
    int count;
    int objectIndex;
    ZoneHotspot *entry;
    for (entityIndex = 0; entityIndex < entityCount; ++entityIndex)
    {
        entity = (ZoneEntity *)entities.GetAt(entityIndex);
        if (entity != NULL && entity->active != 0 &&
            entity->x == x && entity->y == y &&
            (animationId = entity->id) < animationCount && animationId >= 0)
        {
            animation = (ActorAnimation *)animations->GetAt(animationId);
            if (animation->nHealth == -1)
                return 0;
            entity->damage += damage;
            if (entity->damage >= animation->nHealth)
            {
                view->playSound(SOUND_ID_ENTITY_HIT);
                animation = (ActorAnimation *)state->animations.GetAt(entity->id);
                if (animation->nEffect >= 0)
                {
                    ActorAnimation *chainedAnimation =
                        (ActorAnimation *)state->animations.GetAt(animation->nEffect);
                    int resourceIndex = state->findTile(
                        chainedAnimation->selectFrame(0,
                            entity->shot_dx, entity->shot_dy, 0, &state->resources));
                    if (cell(entity->secondaryX, entity->secondaryY, 1) == resourceIndex)
                    {
                        setCell(entity->secondaryX, entity->secondaryY, 1, -1);
                        view->redrawCell(entity->secondaryX, entity->secondaryY);
                    }
                }
                entity->id = -1;
                if (entity->dropsEnabled != 0)
                {
                    // Zero chooses a reward hotspot; other codes encode tile ID + 1.
                    if (entity->dropItemCode == 0)
                    {
                        dropId = 0;
                        count = objects.GetSize();
                        for (objectIndex = 0; objectIndex < count; ++objectIndex)
                        {
                            entry = (ZoneHotspot *)objects.GetAt(objectIndex);
                            if (entry->type == ZOBJ_QUEST_ITEM && entry->param > 0)
                            {
                                dropId = entry->param;
                                break;
                            }
                        }
                        if (dropId > 0)
                        {
                            ZoneHotspot *object = new ZoneHotspot(ZOBJ_ITEM, x, y);
                            object->param = dropId;
                            object->enabled = 1;
                            objects.Add(object);
                            setCell(x, y, 1, dropId);
                            view->redrawCell(x, y);
                        }
                    }
                    else
                    {
                        ZoneHotspot *object = new ZoneHotspot(ZOBJ_ITEM, x, y);
                        object->param = entity->dropItemCode - 1;
                        object->enabled = 1;
                        objects.Add(object);
                        setCell(x, y, 1, entity->dropItemCode - 1);
                        view->redrawCell(x, y);
                    }
                }
                return 1;
            }
            break;
        }
    }
    return 0;
}
// ---- 0x422b20 ZENTITY.CPP

int Zone::affectEntity(int x, int y, CObArray *animations, int value,
    CDeskcppDoc *state, CDeskcppView *view)
{
    int entityCount = entities.GetSize();
    int animationCount = animations->GetSize();
    int entityIndex;
    int animationId;
    for (entityIndex = 0; entityIndex < entityCount; entityIndex++)
    {
        ZoneEntity *entity = (ZoneEntity *)entities[entityIndex];
        if (entity != NULL && entity->active != 0 &&
            entity->x == x && entity->y == y)
        {
            animationId = entity->id;
            if (animationCount > animationId && animationId >= 0)
            {
                // This delay pauses movement and prevents starting a projectile.
                entity->moveDelay = value;
                view->playSound(SOUND_ID_ENTITY_HIT);
                short chainedId =
                    ((ActorAnimation *)state->animations[entity->id])->nEffect;
                if (chainedId >= 0)
                {
                    ActorAnimation *chainedAnimation =
                        (ActorAnimation *)state->animations[chainedId];
                    int resourceIndex = state->findTile(
                        chainedAnimation->selectFrame(0,
                            entity->shot_dx, entity->shot_dy, 0, &state->resources));
                    if (cell(entity->secondaryX, entity->secondaryY, 1) == resourceIndex)
                    {
                        setCell(entity->secondaryX, entity->secondaryY, 1, -1);
                        view->redrawCell(entity->secondaryX, entity->secondaryY);
                    }
                    return 1;
                }
                return 0;
            }
        }
    }
    return 0;
}
// ---- 0x422c30 ZENTITY.CPP

#pragma intrinsic(strcmp)

void Zone::read(CFile* file)
{
    char tag[5];
    ULONG chunkSize;
    int row;

    file->Read(tag, 4);
    tag[4] = '\0';
    file->Read(&chunkSize, sizeof(chunkSize));

    if (strcmp(tag, "IZON") != 0) {
        file->Seek(-8L, CFile::current);
        return;
    }

    file->Read(&width, sizeof(width));
    file->Read(&height, sizeof(height));
    file->Read(&type, sizeof(type));
    file->Read(&trailingStateA, sizeof(trailingStateA));
    file->Read(&trailingStateB, sizeof(trailingStateB));

    for (row = 0; row < width; ++row)
        file->Read(tiles[row], height * ZoneTileLayers * sizeof(short));
}
// ---- 0x422d20 ZENTITY.CPP

void Zone::readZone(CFile* file, int includeFullState)
{
#if _SPANISH
    int count;
#endif
    int index;
#if !_SPANISH
    int count;
    // Source-form hypothesis: C-style locals, initialized at their original uses.
    // Bounded move-one refinement; the Read buffers and object pointers stay fixed.
    int added;
    int missing;
    int pairIndex;
    ZoneHotspot* object;
    ZoneEntity* entity;
    int row;
    ZoneAction *action;
#endif

    if (includeFullState) {
        file->Read(&savedState[0], sizeof(savedState[0]));
        file->Read(&savedState[1], sizeof(savedState[1]));
        file->Read(&savedState[2], sizeof(savedState[2]));
        file->Read(&savedState[3], sizeof(savedState[3]));
        file->Read(&trailingStateA, sizeof(trailingStateA));
        file->Read(&trailingStateB, sizeof(trailingStateB));

#if _SPANISH
        for (int row = 0; row < width; row++)
#else
        for (row = 0; row < width; row++)
#endif
            file->Read(tiles[row], height * ZoneTileLayers * sizeof(short));
    }

    file->Read(&entered, sizeof(entered));
    file->Read(&count, sizeof(count));
    index = objects.GetSize();
    if (index < count) {
#if _SPANISH
        int missing = count - index;
        for (int added = 0; added < missing; added++)
#else
        missing = count - index;
        for (added = 0; added < missing; added++)
#endif
            objects.Add(new ZoneHotspot);
    }
    for (index = 0; index < count; index++) {
#if _SPANISH
        ZoneHotspot* object = (ZoneHotspot*)objects[index];
#else
        object = (ZoneHotspot*)objects[index];
#endif
        file->Read(&object->enabled, sizeof(object->enabled));
        file->Read(&object->param, sizeof(object->param));
        file->Read(&object->type, sizeof(object->type));
        file->Read(&object->x, sizeof(object->x));
        file->Read(&object->y, sizeof(object->y));
    }

    if (includeFullState) {
        file->Read(&count, sizeof(count));
        for (index = 0; index < count; index++) {
#if _SPANISH
            ZoneEntity* entity = (ZoneEntity*)entities[index];
#else
            entity = (ZoneEntity*)entities[index];
#endif
            file->Read(&entity->id, sizeof(entity->id));
            file->Read(&entity->x, sizeof(entity->x));
            file->Read(&entity->y, sizeof(entity->y));
            file->Read(&entity->damage, sizeof(entity->damage));
            file->Read(&entity->active, sizeof(entity->active));
            file->Read(&entity->aiPhase, sizeof(entity->aiPhase));
            file->Read(&entity->secondaryX, sizeof(entity->secondaryX));
            file->Read(&entity->secondaryY, sizeof(entity->secondaryY));
            file->Read(&entity->behaviorCount, sizeof(entity->behaviorCount));
            file->Read(&entity->falling, sizeof(entity->falling));
            file->Read(&entity->retreat, sizeof(entity->retreat));
            file->Read(&entity->auxWord, sizeof(entity->auxWord));
            file->Read(&entity->shot_dx, sizeof(entity->shot_dx));
            file->Read(&entity->shot_dy, sizeof(entity->shot_dy));
            file->Read(&entity->projectileStep, sizeof(entity->projectileStep));
            file->Read(&entity->sequenceIndex, sizeof(entity->sequenceIndex));
            file->Read(&entity->unusedSavedWord, sizeof(entity->unusedSavedWord));
            file->Read(&entity->dropItemCode, sizeof(entity->dropItemCode));
            file->Read(&entity->legacyFrame, sizeof(entity->legacyFrame));
            file->Read(&entity->initialFramePending, sizeof(entity->initialFramePending));
            file->Read(&entity->dropsEnabled, sizeof(entity->dropsEnabled));
            file->Read(&entity->moveDelay, sizeof(entity->moveDelay));
            file->Read(&entity->wanderDirection, sizeof(entity->wanderDirection));
#if _SPANISH
            for (int pairIndex = 0; pairIndex < 4; pairIndex++) {
#else
            for (pairIndex = 0; pairIndex < 4; pairIndex++) {
#endif
                file->Read(&entity->pairs[pairIndex].first,
                    sizeof(entity->pairs[pairIndex].first));
                file->Read(&entity->pairs[pairIndex].second,
                    sizeof(entity->pairs[pairIndex].second));
            }
        }

        file->Read(&count, sizeof(count));
#if _SPANISH
        for (index = 0; index < count; index++) {
            ZoneAction *action = (ZoneAction *)actions[index];
#else
        // The earlier tile-row scan has ended; reuse its existing iterator.
        for (row = 0; row < count; row++) {
            action = (ZoneAction *)actions[row];
#endif
            file->Read(&action->state, sizeof(action->state));
        }
    }
}
// ---- 0x423080 ZENTITY.CPP

void Zone::writeZone(CFile* file, int includeFullState)
{
    int count;
    int index;
#if !_SPANISH
    // Source-form hypothesis: C-style locals, initialized at their original uses.
    ZoneHotspot* object;
    ZoneEntity* entity;
    int row;
    int pairIndex;
#endif

    if (includeFullState) {
        file->Write(&savedState[0], sizeof(savedState[0]));
        file->Write(&savedState[1], sizeof(savedState[1]));
        file->Write(&savedState[2], sizeof(savedState[2]));
        file->Write(&savedState[3], sizeof(savedState[3]));
        file->Write(&trailingStateA, sizeof(trailingStateA));
        file->Write(&trailingStateB, sizeof(trailingStateB));

#if _SPANISH
        for (int row = 0; row < width; row++)
#else
        for (row = 0; row < width; row++)
#endif
            file->Write(tiles[row], height * ZoneTileLayers * sizeof(short));
    }

    file->Write(&entered, sizeof(entered));
    count = objects.GetSize();
    file->Write(&count, sizeof(count));
    for (index = 0; index < count; index++) {
#if _SPANISH
        ZoneHotspot* object = (ZoneHotspot*)objects[index];
#else
        object = (ZoneHotspot*)objects[index];
#endif
        file->Write(&object->enabled, sizeof(object->enabled));
        file->Write(&object->param, sizeof(object->param));
        file->Write(&object->type, sizeof(object->type));
        file->Write(&object->x, sizeof(object->x));
        file->Write(&object->y, sizeof(object->y));
    }

    if (includeFullState) {
        count = entities.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; index++) {
#if _SPANISH
            ZoneEntity* entity = (ZoneEntity*)entities[index];
#else
            entity = (ZoneEntity*)entities[index];
#endif
            file->Write(&entity->id, sizeof(entity->id));
            file->Write(&entity->x, sizeof(entity->x));
            file->Write(&entity->y, sizeof(entity->y));
            file->Write(&entity->damage, sizeof(entity->damage));
            file->Write(&entity->active, sizeof(entity->active));
            file->Write(&entity->aiPhase, sizeof(entity->aiPhase));
            file->Write(&entity->secondaryX, sizeof(entity->secondaryX));
            file->Write(&entity->secondaryY, sizeof(entity->secondaryY));
            file->Write(&entity->behaviorCount, sizeof(entity->behaviorCount));
            file->Write(&entity->falling, sizeof(entity->falling));
            file->Write(&entity->retreat, sizeof(entity->retreat));
            file->Write(&entity->auxWord, sizeof(entity->auxWord));
            file->Write(&entity->shot_dx, sizeof(entity->shot_dx));
            file->Write(&entity->shot_dy, sizeof(entity->shot_dy));
            file->Write(&entity->projectileStep, sizeof(entity->projectileStep));
            file->Write(&entity->sequenceIndex, sizeof(entity->sequenceIndex));
            file->Write(&entity->unusedSavedWord, sizeof(entity->unusedSavedWord));
            file->Write(&entity->dropItemCode, sizeof(entity->dropItemCode));
            file->Write(&entity->legacyFrame, sizeof(entity->legacyFrame));
            file->Write(&entity->initialFramePending, sizeof(entity->initialFramePending));
            file->Write(&entity->dropsEnabled, sizeof(entity->dropsEnabled));
            file->Write(&entity->moveDelay, sizeof(entity->moveDelay));
            file->Write(&entity->wanderDirection, sizeof(entity->wanderDirection));
#if _SPANISH
            for (int pairIndex = 0; pairIndex < 4; pairIndex++) {
#else
            for (pairIndex = 0; pairIndex < 4; pairIndex++) {
#endif
                file->Write(&entity->pairs[pairIndex].first,
                    sizeof(entity->pairs[pairIndex].first));
                file->Write(&entity->pairs[pairIndex].second,
                    sizeof(entity->pairs[pairIndex].second));
            }
        }

        count = actions.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; index++)
            file->Write(&((ZoneAction*)actions[index])->state,
                sizeof(((ZoneAction*)actions[index])->state));
    }
}
// ---- 0x4233c0 ZENTITY.CPP

void Zone::readEntitiesAndItems(CFile* file)
{
    char tag[5];
    ULONG chunkSize;
    short count;
    int entityIndex;
    short entityCount;
    int idIndex;
    short idCount;
    ZoneEntity* entity;

    file->Read(tag, 4);
    file->Read(&chunkSize, sizeof(chunkSize));
    file->Read(&count, sizeof(count));
    file->Read(&count, sizeof(count));
    if (count > 0) {
        entityCount = count;
        for (entityIndex = 0; entityIndex < entityCount; entityIndex++) {
            entity = new ZoneEntity;
            file->Read(&entity->id, sizeof(entity->id));
            file->Read(&entity->x, sizeof(entity->x));
            file->Read(&entity->y, sizeof(entity->y));
            file->Read(&entity->dropItemCode, sizeof(entity->dropItemCode));
            file->Read(&entity->dropsEnabled, sizeof(entity->dropsEnabled));
            file->Read(entity->pairs, sizeof(entity->pairs));
            entities.Add(entity);
        }
    }

    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            short id;
            file->Read(&id, sizeof(id));
            reqIds.Add(id);
        }
    }

    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            short id;
            file->Read(&id, sizeof(id));
            outIds.Add(id);
        }
    }
}
// ---- 0x423560 ZENTITY.CPP

void Zone::readRewardItems(CFile* file)
{
    char tag[5];
    ULONG chunkSize;
    short count;
    int idIndex;
    short idCount;
    short id;

    file->Read(tag, 4);
    file->Read(&chunkSize, sizeof(chunkSize));
    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            file->Read(&id, sizeof(id));
            useIds.Add(id);
        }
    }
}
// ---- 0x4235e0 ZENTITY.CPP

void Zone::readTriggerItems(CFile* file)
{
    char tag[5];
    ULONG chunkSize;
    short count;
    int idIndex;
    short idCount;
    short id;

    file->Read(tag, 4);
    file->Read(&chunkSize, sizeof(chunkSize));
    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            file->Read(&id, sizeof(id));
            auxiliaryIds.Add(id);
        }
    }
}
// ---- 0x423660 ZENTITY.CPP

void Zone::readIgnoredGroup(CFile* file)
{
    char tag[5];
    ULONG chunkSize;
    short count;

    file->Read(tag, 4);
    file->Read(&chunkSize, sizeof(chunkSize));
    file->Read(&count, sizeof(count));
}
// ---- 0x4236a0 ZENTITY.CPP

enum {
    DetourOutside = -1,
    DetourBlocked = 0,
    DetourStraight = 1,
    DetourAdjustRight = 2,
    DetourAdjustLeft = 3,
    DetourAdjustDown = 4,
    DetourAdjustUp = 5
};

int Zone::detour(int x, int y, int dx, int dy,
    CObArray* resources, int allowOccupiedDetour)
{
    int nextX, nextY;
    int sideBias, foundDetour;
    short intendedX, intendedY;
    int candidate;

    foundDetour = 0;
    nextX = x + dx;
    nextY = y + dy;

    if (nextX >= 0 && nextY >= 0 && nextX < width && nextY < height) {
        sideBias = (GetTickCount() & 1) ? -1 : 1;
        intendedX = nextX;
        intendedY = nextY;

        if (cell(nextX, nextY, 1) >= 0) {
            if (dx == 0 && dy != 0) {
                candidate = nextX - sideBias;
                if (candidate >= 0 &&
                    (cell(candidate, nextY, 1) < 0 || allowOccupiedDetour)) {
                    nextX = candidate;
                    ++foundDetour;
                }
                if (!foundDetour) {
                    candidate = nextX + sideBias;
                    if (candidate < width &&
                        (cell(candidate, nextY, 1) < 0 || allowOccupiedDetour)) {
                        nextX = candidate;
                        ++foundDetour;
                    }
                }
            } else if (dy == 0 && dx != 0) {
                candidate = nextY - sideBias;
                if (candidate >= 0 &&
                    (cell(nextX, candidate, 1) < 0 || allowOccupiedDetour)) {
                    nextY = candidate;
                    ++foundDetour;
                }
                if (!foundDetour) {
                    candidate = nextY + sideBias;
                    if (candidate < height &&
                        (cell(nextX, candidate, 1) < 0 || allowOccupiedDetour)) {
                        nextY = candidate;
                        ++foundDetour;
                    }
                }
            } else {
                if (dx < 0)
                    candidate = nextX + 1;
                else
                    candidate = nextX - 1;
                if (cell(candidate, nextY, 1) < 0 || allowOccupiedDetour) {
                    nextX = candidate;
                    ++foundDetour;
                }
                if (!foundDetour) {
                    if (dy < 0)
                        candidate = nextY + 1;
                    else
                        candidate = nextY - 1;
                    if (cell(nextX, candidate, 1) < 0 || allowOccupiedDetour) {
                        nextY = candidate;
                        ++foundDetour;
                    }
                }
            }

            if (!foundDetour)
                return DetourBlocked;
            if (intendedY > nextY)
                return DetourAdjustUp;
            if (intendedY < nextY)
                return DetourAdjustDown;
            if (intendedX > nextX)
                return DetourAdjustLeft;
            if (intendedX < nextX)
                return DetourAdjustRight;
            return DetourBlocked;
        }
        return DetourStraight;
    }
    return DetourOutside;
}
// ---- 0x4238d0 ZENTITY.CPP

int Zone::evaluateActions(int event, int x, int y, int dx, int dy,
    int unused, CDC *dc, CDeskcppDoc *state, CDeskcppView *view)
{
#if _SPANISH
    int resultFlags = 0;
    int actionCount = actions.GetSize();
    int savedMode;
    int actionIndex;
    ZoneAction *action;
    BOOL matches;
    int conditionCount;
#endif
    int conditionIndex;
    int activeCount;
#if _SPANISH
    int entityCount;
#else
    int found;
    int objectIndex;
    ZoneAction *action;
    BOOL matches;
    int resultFlags = 0;
    ZoneHotspot *object;
#endif
    int entityIndex;
    CObject *resource;
#if _SPANISH
    int found;
#endif
    int objectCount;
#if _SPANISH
    int objectIndex;
    ZoneHotspot *object;
#else
    int actionIndex;
    int actionCount = actions.GetSize();
    int conditionCount;
    int savedMode;
    int entityCount;
#endif
    if (actionCount == 0)
        return 0;
    savedMode = state->mode;
    state->mode = GAME_MODE_SCRIPT;
    for (actionIndex = 0; actionIndex < actionCount; ++actionIndex) {
        if (state != NULL && state->endState != 0)
            break;
        action = (ZoneAction *)actions[actionIndex];
        if (action->state == 1)
            continue;
        matches = TRUE;
        conditionCount = action->conditions.GetSize();
        for (conditionIndex = 0; conditionIndex < conditionCount;
             ++conditionIndex) {
            if (!matches)
                break;
            ActionCondition *condition =
                (ActionCondition *)action->conditions[conditionIndex];
            switch (condition->opcode) {
            case ZCOND_FIRST_ENTER:
                {
                    if (event != 4 || entered != 0 || state == NULL) {
                        matches = FALSE;
                        break;
                    }
                    int column, row;
                    // Source-form hypothesis (round ea-1): the tested call
                    // result is kept in the otherwise dead `found` local.
                    found = state->findZoneCell((short)state->findZone(this),
                            &column, &row);
                    if (found &&
                        state->worldCells[state->mapRow][state->mapColumn].visited == 1)
                        matches = FALSE;
                }
                break;
            case ZCOND_ENTER:
                if (event != 4)
                    matches = FALSE;
                break;
            case ZCOND_BUMP_TILE:
                {
                    int column, row;
                    if (event != 2 || (column = dx + x) != condition->operands[0] ||
                        condition->operands[1] != (row = dy + y) ||
                        tiles[row][x + dx][1] != condition->operands[2])
                        matches = FALSE;
                }
                break;
            case ZCOND_USE_ITEM:
                {
                    if (event != 3 || condition->operands[0] != x ||
                        condition->operands[1] != y) {
                        matches = FALSE;
                        break;
                    }
                    int tileId;
                    if (condition->operands[3] == -1)
                        tileId = state->worldCells[state->mapRow][state->mapColumn].rewardTileId;
                    else
                        tileId = tiles[y][x][condition->operands[2]];
                    if (condition->operands[3] != tileId &&
                        condition->operands[3] != -1) {
                        matches = FALSE;
                        break;
                    }
                    int resourceId = condition->operands[4];
                    if (resourceId == -1)
                        resourceId = state->worldCells[state->mapRow][state->mapColumn].requiredTileId;
                    if (resourceId < 0 ||
                        state->resources[resourceId] != state->selectedResource) {
                        matches = FALSE;
                        break;
                    }
                    if (resourceId == TILE_ID_FORCE)
                        view->drawCell((short)state->actionX,
                            (short)state->actionY, -1);
                }
                break;
            case ZCOND_STAND_ON_TILE:
                if (event != 1 || condition->operands[0] != x ||
                    condition->operands[1] != y ||
                    tiles[y][x][0] != condition->operands[2])
                    matches = FALSE;
                break;
            case ZCOND_COUNTER_IS:
                if (condition->operands[0] != savedState[0])
                    matches = FALSE;
                break;
            case ZCOND_RANDOM_IS:
                if (condition->operands[0] != savedState[1])
                    matches = FALSE;
                break;
            case ZCOND_RANDOM_GREATER:
                if (condition->operands[0] >= savedState[1])
                    matches = FALSE;
                break;
            case ZCOND_RANDOM_LESS:
                if (condition->operands[0] <= savedState[1])
                    matches = FALSE;
                break;
            case ZCOND_ZONE_READY:
                if (event != 5)
                    matches = FALSE;
                break;
            case ZCOND_TILE_IS:
            case ZCOND_TILE_IS_ALT:
                if (tiles[condition->operands[2]][condition->operands[1]]
                        [condition->operands[3]] != condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_ENTITY_DEAD:
                // Original bound is >, and negative indices are unchecked.
                if (condition->operands[0] > entities.GetSize() ||
                    ((ZoneEntity *)entities[condition->operands[0]])->id != -1)
                    matches = FALSE;
                break;
            case ZCOND_ALL_ENTITIES_DEAD:
                {
                    entityCount = entities.GetSize();
                    activeCount = 0;
                    // Source-form hypotheses (rounds ea-1, ea-3): a redundant
                    // guard before the counting loop that re-queries the size.
                    if (entities.GetSize() > 0)
                        for (entityIndex = 0; entityIndex < entityCount;
                             ++entityIndex)
                            if (((ZoneEntity *)entities[entityIndex])->id >= 0)
                                ++activeCount;
                    if (activeCount != 0)
                        matches = FALSE;
                }
                break;
            case ZCOND_HAS_ITEM:
                {
                    if (state == NULL) {
                        matches = FALSE;
                        break;
                    }
                    int resourceId = condition->operands[0];
                    // Source-form hypotheses (rounds ea-1, ea-3): the operand is
                    // re-read instead of the copy, and the loop below has a
                    // redundant empty-inventory guard that re-queries the size.
                    if (condition->operands[0] == -1)
                        resourceId = state->worldCells[state->mapRow][state->mapColumn].rewardTileId;
                    if (resourceId >= 0)
                        resource = state->resources[resourceId];
                    int inventoryCount = state->inventory.GetSize();
                    found = 0;
                    if (resourceId >= 0 && state->inventory.GetSize() > 0)
                        for (int inventoryIndex = 0;
                             inventoryIndex < inventoryCount; ++inventoryIndex)
                            if (((InventoryEntry *)state->inventory[inventoryIndex])
                                    ->tile == resource)
                                found = 1;
                    if (!found)
                        matches = FALSE;
                }
                break;
            case ZCOND_REQUIRED_ITEM_IS:
                if (state == NULL)
                    matches = FALSE;
                else {
                    int cell = state->mapRow * 10 + state->mapColumn;
                    short alternateId = state->worldCells[state->mapRow][state->mapColumn].alternateRequiredTileId;
                    // The original flattened this grid; row/column indexing
                    // preserves the same cell without crossing a row's bounds.
                    short primaryId =
                        state->worldCells[state->mapRow][state->mapColumn].requiredTileId;
                    if (primaryId == condition->operands[0])
                        matches = TRUE;
                    else
                        matches = alternateId == condition->operands[0];
                }
                break;
            case ZCOND_GOAL_ITEM_IS:
                if (state == NULL || state->goalTile != condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_REWARD_COMPLETE:
                if (!state->worldCells[state->mapRow][state->mapColumn].rewardComplete)
                    matches = FALSE;
                break;
            case ZCOND_GAME_LOST:
                if (state->result != -1)
                    matches = FALSE;
                break;
            case ZCOND_GAME_WON:
                if (state->result != 1)
                    matches = FALSE;
                break;
            case ZCOND_HEALTH_LESS:
                if (401 - 100 * state->band - state->status >=
                        condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_HEALTH_GREATER:
                if (401 - 100 * state->band - state->status <=
                        condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_REWARD_ITEM_IS:
                if (state == NULL ||
                    state->worldCells[state->mapRow][state->mapColumn].rewardTileId !=
                        condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_WRONG_ITEM:
                {
                    if (event != 3 || condition->operands[0] != x ||
                        condition->operands[1] != y) {
                        matches = FALSE;
                        break;
                    }
                    int tileId = tiles[y][x][condition->operands[2]];
                    if (condition->operands[3] != tileId && tileId != -1) {
                        matches = FALSE;
                        break;
                    }
                    int resourceId = condition->operands[4];
                    if (resourceId == -1)
                        resourceId = state->worldCells[state->mapRow][state->mapColumn].requiredTileId;
                    if (resourceId < 0 ||
                        state->resources[resourceId] == state->selectedResource ||
                        view->m_state756) {
                        matches = FALSE;
                        break;
                    }
                    int selectedId = state->findTile(state->selectedResource);
                    switch (selectedId) {
                    case TILE_ID_STARTER_LIGHTSABER:
                    case TILE_ID_LIGHTSABER:
                    case TILE_ID_FORCE:
                    case TILE_ID_BLASTER:
                    case TILE_ID_BLASTER_RIFLE:
                    case TILE_ID_THERMAL_DETONATOR:
                    case TILE_ID_ORANGE_KEY_CARD:
                    case TILE_ID_LEGACY_WEAPON_CASE:
                    case TILE_ID_R2D2:
                        matches = FALSE;
                        break;
                    }
                }
                break;
            case ZCOND_ACTOR_AT:
                if (state->actorX / TILE_PIXEL_SIZE != condition->operands[0] ||
                    state->actorY / TILE_PIXEL_SIZE != condition->operands[1])
                    matches = FALSE;
                break;
            case ZCOND_COUNTER2_IS:
                if (trailingStateA != condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_COUNTER2_LESS:
                if (trailingStateA >= condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_COUNTER2_GREATER:
                if (trailingStateA <= condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_WINS_IS:
                if (state->winCount != condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_QUEST_ITEM_AT:
                {
                    objectIndex = 0;
                    objectCount = objects.GetSize();
                    // Original empty array leaves the prior TRUE unchanged.
                    // Source-form hypothesis (round ea-3): the guard
                    // re-queries the size.
                    if (objects.GetSize() > 0) {
                        for (; objectIndex < objectCount; ++objectIndex) {
                            object = (ZoneHotspot *)objects[objectIndex];
                            if (object->x == condition->operands[0] &&
                                object->y == condition->operands[1] &&
                                object->type == ZOBJ_QUEST_ITEM && object->enabled == 1) {
                                matches = TRUE;
                                break;
                            }
                            // Each miss clears the flag; the hoisted store
                            // leaves its zero register for the type compare.
                            matches = FALSE;
                        }
                    }
                }
                break;
            case ZCOND_HAS_REQUIRED_ITEM:
                {
                    if (state == NULL) {
                        matches = FALSE;
                        break;
                    }
                    // Declaration-order hypothesis (round ea-2): the primary id
                    // first, as Yodecomp's itemA/itemB (restores the case length).
                    int primaryId =
                        state->worldCells[state->mapRow][state->mapColumn].requiredTileId;
                    int alternateId =
                        state->worldCells[state->mapRow][state->mapColumn].alternateRequiredTileId;
                    CObject *primaryResource, *alternateResource;
                    if (primaryId >= 0)
                        primaryResource = state->resources[primaryId];
                    if (alternateId >= 0)
                        alternateResource = state->resources[alternateId];
                    int inventoryCount = state->inventory.GetSize();
                    int foundPrimary = 0, foundAlternate = 0;
                    // Source-form hypothesis (round ea-3): case 13's re-queried
                    // empty-inventory guard for the first scan; the second scan
                    // follows case 29 (index cleared, then the guard).
                    if (primaryId >= 0 && state->inventory.GetSize() > 0)
                        for (int inventoryIndex = 0;
                             inventoryIndex < inventoryCount; ++inventoryIndex)
                            if (((InventoryEntry *)state->inventory[inventoryIndex])
                                    ->tile == primaryResource)
                                foundPrimary = 1;
                    if (alternateId >= 0) {
                        // Original reuses and corrupts the outer action index.
                        actionIndex = 0;
                        if (state->inventory.GetSize() > 0)
                            for (; actionIndex < inventoryCount; ++actionIndex)
                                if (((InventoryEntry *)state->inventory[actionIndex])
                                        ->tile == alternateResource)
                                    foundAlternate = 1;
                    }
                    if (foundPrimary)
                        matches = TRUE;
                    else
                        matches = foundAlternate != 0;
                }
                break;
            case ZCOND_COUNTER_IS_NOT:
                if (condition->operands[0] == savedState[0])
                    matches = FALSE;
                break;
            case ZCOND_RANDOM_IS_NOT:
                if (condition->operands[0] == savedState[1])
                    matches = FALSE;
                break;
            case ZCOND_COUNTER2_IS_NOT:
                if (trailingStateA == condition->operands[0])
                    matches = FALSE;
                break;
            case ZCOND_WINS_GREATER:
                if (condition->operands[0] >= state->winCount)
                    matches = FALSE;
                break;
            default:
                break;
            }
        }
        if (matches && action->state == 0)
            resultFlags |= executeAction(actionIndex, dc, state, view);
    }
    if ((resultFlags & ACTION_RESULT_MODE_CHANGE_MASK) == 0) {
        state->mode = savedMode;
        return resultFlags;
    }
    return resultFlags;
}
// ---- 0x424240 ZENTITY.CPP

// Source-form hypothesis (round exa-lpc-1): English reads each resource
// name's initial through the LPCTSTR conversion; VC4.1's renamer then loads
// the string pointer into eax as the original does.
int Zone::executeAction(int actionIndex, CDC *dc,
    CDeskcppDoc *state, CDeskcppView *view)
{
    // VC4.2 needs this borrow among the original function-top declarations.
#if _SPANISH
    Tile *resource;
    Tile *itemResource;
    Tile *requiredItemResource;
#endif
    int resultFlags = 0;
    int tileX = state->actorX / TILE_PIXEL_SIZE;
    int tileY = state->actorY / TILE_PIXEL_SIZE;
    BOOL canUpdateViewport = TRUE;
    ZoneAction *action = (ZoneAction *)actions[actionIndex];
    int disableAction = 0;
    int commandCount = action->commands.GetSize();
    int commandIndex;
    ActionCommand *command;
    int marker;
    char initial;
    int count;
    int objectIndex;
    ZoneHotspot *object;
    int targetX;
    int targetY;
    int atTarget;
    for (commandIndex = 0; commandIndex < commandCount; ++commandIndex) {
        command = (ActionCommand *)action->commands[commandIndex];
        switch (command->opcode) {
        case ZCMD_SET_TILE:
        case ZCMD_SET_TILE_ALT:
            tiles[command->operands[1]][command->operands[0]]
                [command->operands[2]] = command->operands[3];
            resultFlags |= ACTION_RESULT_TILES;
            break;
        case ZCMD_REMOVE_TILE:
            tiles[command->operands[1]][command->operands[0]]
                [command->operands[2]] = -1;
            resultFlags |= ACTION_RESULT_TILES;
            break;
        case ZCMD_MOVE_TILE:
            {
                short tile = tiles[command->operands[1]][command->operands[0]]
                    [command->operands[2]];
                tiles[command->operands[1]][command->operands[0]]
                    [command->operands[2]] = -1;
                tiles[command->operands[4]][command->operands[3]]
                    [command->operands[2]] = tile;
                resultFlags |= ACTION_RESULT_TILES;
            }
            break;
        case ZCMD_DRAW_TILE:
            {
                Tile *tile = (Tile *)state->resources[command->operands[2]];
                if (tile != NULL) {
                    int x = command->operands[0] * TILE_PIXEL_SIZE;
                    int y = command->operands[1] * TILE_PIXEL_SIZE;
                    state->bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y, 0);
                    resultFlags |= ACTION_RESULT_TILES;
                }
            }
            break;
        case ZCMD_SPEAK_ACTOR:
        case ZCMD_SPEAK_AT:
            {
                if (state->endState != 0)
                    break;
                int anchorX, anchorY;
                if (command->opcode == ZCMD_SPEAK_ACTOR) {
                    anchorX = state->actorX + TILE_PIXEL_SIZE / 2;
                    anchorY = state->actorY + TILE_PIXEL_SIZE / 2;
                } else if (command->opcode == ZCMD_SPEAK_AT) {
                    anchorX = command->operands[0] * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2;
                    anchorY = command->operands[1] * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2;
                }
                CString speechText;
                speechText = command->text;
                marker = speechText.FindOneOf("\xA2");
                if (marker >= 0) {
                    short resourceId =
                        state->worldCells[state->mapRow][state->mapColumn].requiredTileId;
                    if (resourceId >= 0) {
#if _SPANISH
                        Tile *resource = (Tile *)state->resources[resourceId];
                        CString resourceName(resource->name);
#else
                        CString resourceName(((Tile *)state->resources[resourceId])->name);
#endif
                        CString prefix = speechText.Left(marker);
#if _SPANISH
                        initial = resourceName[0];
#else
                        initial = *(LPCTSTR)resourceName;
#endif
                        if (initial >= 'A')
                            initial = toupper(initial);
#if _SPANISH
                        // The original tests the uppercased initial against
                        // these letters and never uses the result.
                        BOOL vowel = FALSE;
#endif
                        if (initial == 'A' || initial == 'E' || initial == 'I' ||
#if _SPANISH
                            initial == 'O' || initial == 'U' || initial == 'H')
                            vowel = TRUE;
                        if (prefix[marker - 2] == 'n') {
                            if (resource->recordWord == 1) {
                                prefix.SetAt(marker - 1, 'a');
#else
                            initial == 'O' || initial == 'U') {
                            if (prefix[marker - 2] == 'A' || prefix[marker - 2] == 'a') {
                                prefix.SetAt(marker - 1, 'n');
#endif
                                prefix += " ";
                            }
#if _SPANISH
                        } else if (prefix[marker - 2] == 'l') {
                            if (resource->recordWord == 1) {
                                prefix.SetAt(marker - 3, 'l');
                                prefix.SetAt(marker - 2, 'a');
                            }
                        } else if (prefix[marker - 2] == 'e' &&
                                   prefix[marker - 3] == 't') {
                            if (resource->recordWord == 1)
                                prefix.SetAt(marker - 2, 'a');
                        } else if (prefix[marker - 2] == 'e' &&
                                   prefix[marker - 3] == 's') {
                            if (resource->recordWord == 1)
                                prefix.SetAt(marker - 2, 'a');
#endif
                        }
                        prefix += resourceName;
                        prefix += speechText.Right(speechText.GetLength() - marker - 1);
                        speechText = prefix;
                    }
                }
                marker = speechText.FindOneOf("\xA5");
                if (marker >= 0) {
                    short resourceId =
                        state->worldCells[state->mapRow][state->mapColumn].rewardTileId;
                    if (resourceId >= 0) {
#if _SPANISH
                        Tile *resource = (Tile *)state->resources[resourceId];
                        CString resourceName(resource->name);
#else
                        CString resourceName(((Tile *)state->resources[resourceId])->name);
#endif
                        CString prefix = speechText.Left(marker);
#if _SPANISH
                        initial = resourceName[0];
#else
                        initial = *(LPCTSTR)resourceName;
#endif
                        if (initial >= 'A')
                            initial = toupper(initial);
#if _SPANISH
                        // The original tests the uppercased initial against
                        // these letters and never uses the result.
                        BOOL vowel = FALSE;
#endif
                        if (initial == 'A' || initial == 'E' || initial == 'I' ||
#if _SPANISH
                            initial == 'O' || initial == 'U' || initial == 'H')
                            vowel = TRUE;
                        if (prefix[marker - 2] == 'n') {
                            if (resource->recordWord == 1) {
                                prefix.SetAt(marker - 1, 'a');
#else
                            initial == 'O' || initial == 'U') {
                            if (prefix[marker - 2] == 'A' || prefix[marker - 2] == 'a') {
                                prefix.SetAt(marker - 1, 'n');
#endif
                                prefix += " ";
                            }
#if _SPANISH
                        } else if (prefix[marker - 2] == 'l') {
                            if (resource->recordWord == 1) {
                                prefix.SetAt(marker - 3, 'l');
                                prefix.SetAt(marker - 2, 'a');
                            }
                        } else if (prefix[marker - 2] == 'e' &&
                                   prefix[marker - 3] == 't') {
                            if (resource->recordWord == 1)
                                prefix.SetAt(marker - 2, 'a');
                        } else if (prefix[marker - 2] == 'e' &&
                                   prefix[marker - 3] == 's') {
                            if (resource->recordWord == 1)
                                prefix.SetAt(marker - 2, 'a');
#endif
                        }
                        prefix += resourceName;
                        prefix += speechText.Right(speechText.GetLength() - marker - 1);
                        speechText = prefix;
                    }
                }
                view->showConversation(speechText, anchorX, anchorY, FALSE);
                resultFlags |= ACTION_RESULT_SPEECH;
            }
            break;
        case ZCMD_REDRAW_CELL:
            view->redrawCell((short)command->operands[0],
                (short)command->operands[1]);
            state->redrawActor();
            break;
        case ZCMD_REDRAW_RECT:
            view->redrawRectangle(command->operands[0], command->operands[1],
                command->operands[2], command->operands[3]);
            state->redrawActor();
            break;
        case ZCMD_PRESENT:
            view->present(dc);
            resultFlags |= ACTION_RESULT_PRESENTED;
            break;
        case ZCMD_WAIT:
            {
                clock_t now = clock();
                clock_t deadline = now + command->operands[0] * 100;
                while (deadline > now)
                    now = clock();
            }
            break;
        case ZCMD_PLAY_SOUND:
            if (view != NULL) {
                view->playSound(command->operands[0]);
                resultFlags |= ACTION_RESULT_SOUND_HANDLED;
            }
            break;
        case ZCMD_SUPPRESS_DEFAULT_SOUND:
            resultFlags |= ACTION_RESULT_SOUND_HANDLED;
            break;
        case ZCMD_RANDOMIZE:
            savedState[1] = rand() % command->operands[0] + 1;
            break;
        case ZCMD_SET_COUNTER:
            savedState[0] = command->operands[0];
            break;
        case ZCMD_ADD_COUNTER:
            savedState[0] += command->operands[0];
            break;
        case ZCMD_HIDE_ACTOR:
            state->hideHero = 1;
            view->redrawActorCell();
            view->redrawCell((short)tileX, (short)tileY);
            resultFlags |= ACTION_RESULT_ACTOR_VISIBILITY;
            break;
        case ZCMD_SHOW_ACTOR:
            state->hideHero = 0;
            view->redrawActorCell();
            view->redrawCell((short)tileX, (short)tileY);
            state->redrawActor();
            resultFlags |= ACTION_RESULT_ACTOR_VISIBILITY;
            break;
        case ZCMD_SET_ACTOR_POSITION:
            {
                view->redrawCell((short)(state->actorX / TILE_PIXEL_SIZE),
                    (short)(state->actorY / TILE_PIXEL_SIZE));
                state->actorX = command->operands[0] * TILE_PIXEL_SIZE;
                state->actorY = command->operands[1] * TILE_PIXEL_SIZE;
                tileX = command->operands[0];
                tileY = command->operands[1];
                if (!view->enter)
                    state->redrawActor();
                if (state->hideHero) {
                    count = objects.GetSize();
                    for (objectIndex = 0; objectIndex < count;
                         ++objectIndex) {
                        object = (ZoneHotspot *)objects[objectIndex];
                        if (object->x == command->operands[0] &&
                            object->y == command->operands[1]) {
                            canUpdateViewport = FALSE;
                            break;
                        }
                    }
                }
                if (canUpdateViewport)
                    state->updateViewport();
                resultFlags |= ACTION_RESULT_ACTOR_MOVED;
                if (view->enter)
                    return resultFlags;
            }
            break;
        case ZCMD_WALK_ACTOR:
            {
                targetX = command->operands[2];
                targetY = command->operands[3];
                atTarget = 0;
                int previousX, previousY;
                int walkX, walkY;
                if (command->operands[0] == -1)
                    walkX = previousX = state->actorX / TILE_PIXEL_SIZE;
                else
                    walkX = previousX = command->operands[0];
                if (command->operands[1] == -1)
                    walkY = previousY = state->actorY / TILE_PIXEL_SIZE;
                else
                    walkY = previousY = command->operands[1];
                do {
                    if (walkX == targetX && walkY == targetY)
                        ++atTarget;
                    else {
                        // Each old coordinate changes only while that axis moves.
                        if (walkY != targetY) {
                            int step = targetY - walkY;
                            if (step < 0)
                                step = -1;
                            else
                                step = 1;
                            previousY = walkY;
                            walkY += step;
                            state->actorY = walkY * TILE_PIXEL_SIZE;
                        }
                        if (walkX != targetX) {
                            int step = targetX - walkX;
                            if (step < 0)
                                step = -1;
                            else
                                step = 1;
                            previousX = walkX;
                            walkX += step;
                            state->actorX = walkX * TILE_PIXEL_SIZE;
                        }
                        view->redrawCell((short)previousX, (short)previousY);
                        state->updateViewport();
                        state->redrawActor();
                        view->present(dc);
                        clock_t now = clock();
                        clock_t deadline = now + command->operands[4] * 100;
                        while (deadline > now)
                            now = clock();
                    }
                    resultFlags |= ACTION_RESULT_ACTOR_MOVED;
                } while (!atTarget);
                view->present(dc);
            }
            break;
        case ZCMD_DISABLE_ACTION:
            disableAction = 1;
            break;
        case ZCMD_ENABLE_HOTSPOT:
            {
                objectIndex = command->operands[0];
                int objectCount = objects.GetSize();
                if (objectIndex >= 0 && objectIndex < objectCount)
                    ((ZoneHotspot *)objects[objectIndex])->enabled = 1;
            }
            resultFlags |= ACTION_RESULT_HOTSPOTS;
            break;
        case ZCMD_DISABLE_HOTSPOT:
            {
                objectIndex = command->operands[0];
                int objectCount = objects.GetSize();
                if (objectIndex >= 0 && objectIndex < objectCount) {
                    ((ZoneHotspot *)objects[objectIndex])->enabled = 0;
                    resultFlags |= ACTION_RESULT_HOTSPOTS;
                }
            }
            break;
        case ZCMD_ENABLE_ENTITY:
            {
                ZoneEntity *entity =
                    (ZoneEntity *)entities[command->operands[0]];
                if (entity != NULL) {
                    entity->active = 1;
                    resultFlags |= ACTION_RESULT_ENTITIES;
                }
            }
            break;
        case ZCMD_DISABLE_ENTITY:
            {
                ZoneEntity *entity =
                    (ZoneEntity *)entities[command->operands[0]];
                if (entity != NULL) {
                    entity->active = 0;
                    resultFlags |= ACTION_RESULT_ENTITIES;
                }
            }
            break;
        case ZCMD_ENABLE_ALL_ENTITIES:
            {
                int entityCount = entities.GetSize();
                for (int entityIndex = 0; entityIndex < entityCount;
                     ++entityIndex) {
                    ZoneEntity *entity = (ZoneEntity *)entities[entityIndex];
                    if (entity != NULL) {
                        entity->active = 1;
                        resultFlags |= ACTION_RESULT_ENTITIES;
                    }
                }
            }
            break;
        case ZCMD_DISABLE_ALL_ENTITIES:
            {
                int entityCount = entities.GetSize();
                for (int entityIndex = 0; entityIndex < entityCount;
                     ++entityIndex) {
                    ZoneEntity *entity = (ZoneEntity *)entities[entityIndex];
                    if (entity != NULL)
                        entity->active = 0;
                }
                resultFlags |= ACTION_RESULT_ENTITIES;
            }
            break;
        case ZCMD_PICKUP_ITEM:
            if (state != NULL && view != NULL) {
                view->itemX = command->operands[1];
                view->itemY = command->operands[2];
                if (command->operands[0] < 0) {
                    view->pickupTileId =
                        state->worldCells[state->mapRow][state->mapColumn].rewardTileId;
                    if (view->pickupTileId < 0)
                        break;
                } else
                    view->pickupTileId = command->operands[0];
                view->pickupHotspot = 0;
                view->nStep = 0;
                view->m_state148 = 0;
                state->mode = GAME_MODE_PICKUP;
                resultFlags |= ACTION_RESULT_PICKUP;
            }
            break;
        case ZCMD_ADD_ITEM:
            if (state != NULL && command->operands[0] >= 0) {
#if _SPANISH
                resource = (Tile *)state->resources[command->operands[0]];
#else
                Tile *resource = (Tile *)state->resources[command->operands[0]];
#endif
                if (view != NULL) {
                    view->activateTile(resource);
                    resultFlags |= ACTION_RESULT_INVENTORY;
                }
            }
            break;
        case ZCMD_REMOVE_ITEM:
            {
                if (state == NULL)
                    break;
                int resourceId = command->operands[0];
                if (resourceId >= 0) {
#if _SPANISH
                    itemResource = (Tile *)state->resources[resourceId];
#else
                    Tile *resource = (Tile *)state->resources[resourceId];
#endif
                    if (view != NULL) {
#if _SPANISH
                        view->removeInventoryItem(itemResource);
#else
                        view->removeInventoryItem(resource);
#endif
                        resultFlags |= ACTION_RESULT_INVENTORY;
                    }
                } else {
                    short cellResource =
                        state->worldCells[state->mapRow][state->mapColumn].requiredTileId;
                    if (cellResource >= 0) {
#if _SPANISH
                        requiredItemResource = (Tile *)state->resources[cellResource];
                        if (requiredItemResource != NULL) {
#else
                        Tile *resource = (Tile *)state->resources[cellResource];
                        if (resource != NULL) {
#endif
                            // Original fallback does not check view for NULL.
#if _SPANISH
                            view->removeInventoryItem(requiredItemResource);
#else
                            view->removeInventoryItem(resource);
#endif
                            resultFlags |= ACTION_RESULT_INVENTORY;
                        }
                    }
                }
            }
            break;
        case ZCMD_COMPLETE_OBJECTIVE:
            state->worldCells[state->mapRow][state->mapColumn].objectiveComplete = 1;
            state->worldCells[state->mapRow][state->mapColumn].rewardComplete = 1;
            state->worldCells[state->mapRow][state->mapColumn].field20 = 1;
            state->worldCells[state->mapRow][state->mapColumn].field2C = 1;
            break;
        case ZCMD_WIN_GAME:
            if (state != NULL) {
                state->endState = 1;
                resultFlags |= ACTION_RESULT_GAME_END;
            }
            break;
        case ZCMD_LOSE_GAME:
            if (view != NULL) {
                view->adjustStatus(-300);
                if (state != NULL) {
                    state->endState = -1;
                    resultFlags |= ACTION_RESULT_GAME_END;
                }
            }
            break;
        case ZCMD_CHANGE_ZONE:
            state->actorX = command->operands[1] * TILE_PIXEL_SIZE;
            state->actorY = command->operands[2] * TILE_PIXEL_SIZE;
            view->nZone = command->operands[0];
            view->beginZoneTransition(command->operands[3],
                command->operands[0]);
            resultFlags |= ACTION_RESULT_ZONE_CHANGE;
            break;
        case ZCMD_SET_COUNTER2:
            trailingStateA = command->operands[0];
            break;
        case ZCMD_ADD_COUNTER2:
            trailingStateA += command->operands[0];
            break;
        case ZCMD_SET_RANDOM:
            savedState[1] = command->operands[0];
            break;
        case ZCMD_ADJUST_HEALTH:
            view->adjustStatus(command->operands[0]);
            break;
        default:
            break;
        }
    }
    if (disableAction == 1)
        action->state = 1;
    return resultFlags;
}
// English retains the separate Indy-style item/world translation unit.
#if _SPANISH
#include "ITEMS.INL"
#endif
