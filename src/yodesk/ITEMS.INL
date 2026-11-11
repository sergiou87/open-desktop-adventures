#define MAP_NEIGHBOR_UP      0x01
#define MAP_NEIGHBOR_DOWN    0x02
#define MAP_NEIGHBOR_RIGHT   0x04
#define MAP_NEIGHBOR_LEFT    0x08

// Origin: fn_00424f90, fn_00425010, fn_00425030, fn_00425080, fn_00425100, fn_00425120, fn_004251b0, fn_00425220, fn_00425240, fn_004252b0, fn_00425300, fn_00425340, fn_00425580, fn_00425630, fn_00425870, fn_004258f0, fn_00425910, fn_00425930, fn_00425970, fn_00425d50, fn_00426130, fn_00426510, fn_00426520, fn_00426870, fn_00426bc0, fn_00426f10, fn_00426f20, fn_00426ff0, fn_00427100, fn_00427170, fn_00427260, fn_00427300, fn_004273c0, fn_00427470, fn_004274a0, fn_004277a0, fn_00427a40, fn_00427a70, fn_00427aa0, fn_00427ae0, fn_00427c80
// ---- 0x424f90 ITEMS.CPP

MapCell::MapCell()
{
    visited = objectiveComplete = rewardComplete = 0;
    zoneId = questStep = requiredTileId = rewardTileId = interactionTileId = -1;
    type = 0;
}
// ---- 0x425030 ITEMS.CPP

MapCell::~MapCell()
{
}
// ---- 0x425080 ITEMS.CPP

InventoryEntry::InventoryEntry()
{
    tile = NULL;
}
// ---- 0x425120 ITEMS.CPP

InventoryEntry::InventoryEntry(Tile *pTile, const char *pszName)
{
    tile = pTile;
    name = pszName;
}
// ---- 0x4251b0 ITEMS.CPP

InventoryEntry::~InventoryEntry()
{
}
// Unreferenced default constructor, like its MapCell/InventoryEntry siblings.
// /OPT:REF discards it, but compiling it first emits ??_GItemPlacement (0x425220)
// ahead of the (id, depth) constructor, matching the original order.
ItemPlacement::ItemPlacement()
{
}
// ---- 0x425240 ITEMS.CPP

ItemPlacement::ItemPlacement(short itemId, short ringDepthLimit)
{
    tileId = itemId;
    maxRingDepth = ringDepthLimit;
}
// ---- 0x4252b0 ITEMS.CPP

ItemPlacement::~ItemPlacement()
{
}
// ---- 0x425300 ITEMS.CPP

void CDeskcppDoc::calculateScore()
{
    score = 0;
    score = elapsedTimeScore();
    score += visitedCellScore();
    score += difficultyScore();
    score += completedCellScore();
}
// ---- 0x425340 ITEMS.CPP

int CDeskcppDoc::completedCellScore()
{
    float completed = 0.0f;
    int points = 0;
    for (int row = 0; row < WORLD_GRID_SIZE; ++row)
    {
        for (int column = 0; column < WORLD_GRID_SIZE; ++column)
        {
            if (worldCells[row][column].zoneId > 0 &&
                worldCells[row][column].rewardComplete == 1 &&
                worldCells[row][column].objectiveComplete == 1)
                completed += 1.0f;
        }
    }
    double percent = completed / scale * 100.0f;
    if (percent >= 90.1 && percent <= 100.0)
        points = 300;
    else if (percent >= 80.1 && percent <= 90.0)
        points = 270;
    else if (percent >= 70.1 && percent <= 80.0)
        points = 240;
    else if (percent >= 60.1 && percent <= 70.0)
        points = 210;
    else if (percent >= 50.1 && percent <= 60.0)
        points = 180;
    else if (percent >= 40.1 && percent <= 50.0)
        points = 150;
    else if (percent >= 30.1 && percent <= 40.0)
        points = 120;
    else if (percent >= 20.1 && percent <= 30.0)
        points = 90;
    else if (percent >= 10.1 && percent <= 20.0)
        points = 60;
    else if (percent >= 0.0 && percent <= 10.0)
        points = 30;
    return points;
}
// ---- 0x425580 ITEMS.CPP

int CDeskcppDoc::difficultyScore()
{
    int difficulty = scoreDifficulty;
    int points = 0;
    if (difficulty >= 91 && difficulty <= 100)
        points = 400;
    else if (difficulty >= 81 && difficulty <= 90)
        points = 360;
    else if (difficulty >= 71 && difficulty <= 80)
        points = 320;
    else if (difficulty >= 61 && difficulty <= 70)
        points = 280;
    else if (difficulty >= 51 && difficulty <= 60)
        points = 240;
    else if (difficulty >= 41 && difficulty <= 50)
        points = 200;
    else if (difficulty >= 31 && difficulty <= 40)
        points = 160;
    else if (difficulty >= 21 && difficulty <= 30)
        points = 120;
    else if (difficulty >= 11 && difficulty <= 20)
        points = 80;
    else if (difficulty >= 0 && difficulty <= 10)
        points = 40;
    return points;
}
// ---- 0x425630 ITEMS.CPP

int CDeskcppDoc::visitedCellScore()
{
    float total = 0.0f;
    int points = 0;
    float visited = 0.0f;
    for (int row = 0; row < WORLD_GRID_SIZE; ++row)
    {
        for (int column = 0; column < WORLD_GRID_SIZE; ++column)
        {
            if (worldCells[row][column].zoneId > 0)
            {
                total += 1.0f;
                if (worldCells[row][column].visited == 1)
                    visited += 1.0f;
            }
        }
    }
    double percent = visited / total * 100.0f;
    if (percent >= 90.1 && percent <= 100.0)
        points = 100;
    else if (percent >= 80.1 && percent <= 90.0)
        points = 90;
    else if (percent >= 70.1 && percent <= 80.0)
        points = 80;
    else if (percent >= 60.1 && percent <= 70.0)
        points = 70;
    else if (percent >= 50.1 && percent <= 60.0)
        points = 60;
    else if (percent >= 40.1 && percent <= 50.0)
        points = 50;
    else if (percent >= 30.1 && percent <= 40.0)
        points = 40;
    else if (percent >= 20.1 && percent <= 30.0)
        points = 30;
    else if (percent >= 10.1 && percent <= 20.0)
        points = 20;
    else if (percent >= 0.0 && percent <= 10.0)
        points = 10;
    return points;
}
// ---- 0x425870 ITEMS.CPP

int CDeskcppDoc::elapsedTimeScore()
{
    LONG elapsedSeconds;
    if (pausedSec) {
        time_t now = time(NULL);
        elapsedSeconds = (LONG)difftime(startSec, now);
        elapsedSeconds += pausedSec;
    } else {
        time_t now = time(NULL);
        elapsedSeconds = (LONG)difftime(startSec, now);
    }
    int delta = elapsedSeconds / 60 - 5 * scale;
    if (delta <= 0)
        return 200;
    delta *= 20;
    if (delta >= 200)
        return 0;
    return 200 - delta;
}
// ---- 0x4258f0 ITEMS.CPP

int CDeskcppDoc::findVictoryZoneIndex()
{
    if ((reinterpret_cast<Zone *>(zones[ZONE_ID_VICTORY]))->type == ZONE_TYPE_VICTORY)
        return ZONE_ID_VICTORY;
    return -1;
}
// ---- 0x425910 ITEMS.CPP

Zone *CDeskcppDoc::findDefeatZone()
{
    Zone *zone = reinterpret_cast<Zone *>(zones[ZONE_ID_DEFEAT]);
    if (zone->type == ZONE_TYPE_DEFEAT)
        return zone;
    return NULL;
}
// ---- 0x425930 ITEMS.CPP

short CDeskcppDoc::mapZoneAt(int column, int row)
{
    if (column < 0 || row < 0 || column > WORLD_GRID_LAST || row > WORLD_GRID_LAST)
        return -1;
    return worldCells[row][column].zoneId;
}
// ---- 0x425970 ITEMS.CPP

void CDeskcppDoc::readGoalHistory()
{
#if !_SPANISH
    int entryIndex;
    int entryCount;
#endif
    CWinApp *app = AfxGetApp();
    CString keyPrefix("Nevada");
    CString key;
    char keyNumber[30];
    int recordIndex = 0;
    int finished = 0;
    do {
        sprintf(keyNumber, "%d", recordIndex);
        recordIndex++;
        key = keyPrefix;
        key += keyNumber;
        CString recordText = app->GetProfileString("GameData", key, "0");
        if (recordText[0] == '0')
            finished++;
        else {
            CString field = recordText.Left(recordText.Find(","));
            CString remainingText;
            LONG savedSeed = (LONG)atol(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int idOffset = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
#if _SPANISH
            int entryCount = atoi(field);
#else
            entryCount = atoi(field);
#endif
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
#if _SPANISH
            for (int entryIndex = 0; entryIndex < entryCount; entryIndex++) {
#else
            for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
#endif
                if (recordText.Find(",") > 0)
                    field = recordText.Left(recordText.Find(","));
                else
                    field = recordText;
                int storedId = atoi(field) - idOffset;
                if (storedId >= 0)
                    goalLog.Add(storedId);
                if (entryIndex < entryCount - 1) {
                    remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
                    recordText = remainingText;
                }
            }
        }
    } while (!finished);
    if (goalLog.GetSize() > 3)
        goalLog.RemoveAt(0);
}
enum { RecentWorldHistory = 3 };
// ---- 0x425d50 ITEMS.CPP

#include "RESOURCE.H"

void CDeskcppDoc::readAlaskaGoalHistory()
{
    CWinApp *app = AfxGetApp();
    CString keyPrefix("Alaska");
    CString key;
    char keyNumber[30];
    int recordIndex = 0;
    int finished = 0;
    do {
        sprintf(keyNumber, "%d", recordIndex);
        recordIndex++;
        key = keyPrefix;
        key += keyNumber;
        CString recordText = app->GetProfileString("GameData", key, "0");
        if (recordText[0] == '0')
            finished++;
        else {
            CString field = recordText.Left(recordText.Find(","));
            CString remainingText;
            LONG savedSeed;
            int entryCount;
            int idOffset;
            savedSeed = atol(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            idOffset = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            entryCount = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            for (int entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                if (recordText.Find(",") > 0)
                    field = recordText.Left(recordText.Find(","));
                else
                    field = recordText;
                int storedId = atoi(field) - idOffset;
                if (storedId >= 0)
                    words298.Add(storedId);
                if (entryIndex < entryCount - 1) {
                    remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
                    recordText = remainingText;
                }
            }
        }
    } while (!finished);
    if (words298.GetSize() > RecentWorldHistory)
        words298.RemoveAt(0);
}
// ---- 0x426130 ITEMS.CPP

void CDeskcppDoc::prepareWorldOregon()
{
    CWinApp *app = AfxGetApp();
    CString keyPrefix("Oregon");
    CString key;
    char keyNumber[30];
    int recordIndex = 0;
    int finished = 0;
    do {
        sprintf(keyNumber, "%d", recordIndex);
        recordIndex++;
        key = keyPrefix;
        key += keyNumber;
        CString recordText = app->GetProfileString("GameData", key, "0");
        if (recordText[0] == '0')
            finished++;
        else {
            CString field = recordText.Left(recordText.Find(","));
            CString remainingText;
            LONG savedSeed = (LONG)atol(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int idOffset = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int entryCount = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            for (int entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                if (recordText.Find(",") > 0)
                    field = recordText.Left(recordText.Find(","));
                else
                    field = recordText;
                int storedId = atoi(field) - idOffset;
                if (storedId >= 0)
                    words2AC.Add(storedId);
                if (entryIndex < entryCount - 1) {
                    remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
                    recordText = remainingText;
                }
            }
        }
    } while (!finished);
    if (words2AC.GetSize() > RecentWorldHistory)
        words2AC.RemoveAt(0);
}
// ---- 0x426510 WORLDGEN.CPP

void CDeskcppDoc::prepareWorldRecords()
{
}
// ---- 0x426520 WORLDGEN.CPP

void CDeskcppDoc::writeGoalHistory()
{
    CWinApp *app = AfxGetApp();
#if !_SPANISH
    // English source-form hypothesis: C-style counter declarations.
    int entryIndex;
    int idOffset;
    int entryCount;
    int fullGroups;
    int remainingCount;
    int groupIndex;
#endif
    CString recordText;
    CString keyPrefix("Nevada");
    char fieldText[30];
#if _SPANISH
    int entryIndex;
    int idOffset = rand() % 255 + 1;
    int entryCount = DOC_THIS->goalLog.GetSize();
#else
    idOffset = rand() % 255 + 1;
    entryCount = DOC_THIS->goalLog.GetSize();
#endif
    if (entryCount > 3) {
        DOC_THIS->goalLog.RemoveAt(0);
        entryCount = DOC_THIS->goalLog.GetSize();
    }
    if (entryCount >= 0) {
#if _SPANISH
        int fullGroups = entryCount / 10;
        int remainingCount = entryCount % 10;
        int groupIndex;
#else
        fullGroups = entryCount / 10;
        remainingCount = entryCount % 10;
#endif
        for (groupIndex = 0; groupIndex < fullGroups; groupIndex++) {
            sprintf(fieldText, "%ld,", (long)DOC_THIS->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            strcpy(fieldText, "10,");
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < 10; entryIndex++) {
                if (entryIndex < 9)
                    sprintf(fieldText, "%d,", DOC_THIS->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", DOC_THIS->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            app->WriteProfileString("GameData", key, recordText);
        }
        if (remainingCount > 0) {
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            sprintf(fieldText, "%ld,", (long)DOC_THIS->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            sprintf(fieldText, "%d,", remainingCount);
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < remainingCount; entryIndex++) {
                if (entryIndex < remainingCount - 1)
                    sprintf(fieldText, "%d,", DOC_THIS->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", DOC_THIS->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            app->WriteProfileString("GameData", key, recordText);
        }
    }
}
// ---- 0x426870 WORLDGEN.CPP

void CDeskcppDoc::writeWorldAHistory()
{
    CWinApp *app = AfxGetApp();
    CString recordText;
    CString keyPrefix("Alaska");
    char fieldText[30];
    int entryIndex;
    int idOffset = rand() % 255 + 1;
    int entryCount = DOC_THIS->words298.GetSize();
    if (entryCount > 3) {
        DOC_THIS->words298.RemoveAt(0);
        entryCount = DOC_THIS->words298.GetSize();
    }
    if (entryCount >= 0) {
#if !_SPANISH
        int groupIndex;
#endif
        int fullGroups = entryCount / 10;
        int remainingCount = entryCount % 10;
#if _SPANISH
        int groupIndex;
#endif
        for (groupIndex = 0; groupIndex < fullGroups; groupIndex++) {
            sprintf(fieldText, "%ld,", (long)DOC_THIS->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            strcpy(fieldText, "10,");
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < 10; entryIndex++) {
                if (entryIndex < 9)
                    sprintf(fieldText, "%d,", DOC_THIS->words298[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", DOC_THIS->words298[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            app->WriteProfileString("GameData", key, recordText);
        }
        if (remainingCount > 0) {
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            sprintf(fieldText, "%ld,", (long)DOC_THIS->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            sprintf(fieldText, "%d,", remainingCount);
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < remainingCount; entryIndex++) {
                if (entryIndex < remainingCount - 1)
                    sprintf(fieldText, "%d,", DOC_THIS->words298[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", DOC_THIS->words298[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            app->WriteProfileString("GameData", key, recordText);
        }
    }
}
// ---- 0x426bc0 WORLDGEN.CPP

void CDeskcppDoc::writeWorldOregonHistory()
{
    CWinApp *app = AfxGetApp();
    int entryIndex;
#if _SPANISH
    int idOffset;
#endif
    int entryCount;
    int fullGroups;
    int remainingCount;
#if !_SPANISH
    // English source-form hypothesis: ID offset follows loop counts.
    int idOffset;
#endif
    int groupIndex;
    CString recordText;
    CString keyPrefix("Oregon");
    char fieldText[30];
    idOffset = rand() % 255 + 1;
    entryCount = DOC_THIS->words2AC.GetSize();
    if (entryCount > 3) {
        DOC_THIS->words2AC.RemoveAt(0);
        entryCount = DOC_THIS->words2AC.GetSize();
    }
    if (entryCount >= 0) {
        fullGroups = entryCount / 10;
        remainingCount = entryCount % 10;
        for (groupIndex = 0; groupIndex < fullGroups; groupIndex++) {
            sprintf(fieldText, "%ld,", (long)DOC_THIS->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            strcpy(fieldText, "10,");
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < 10; entryIndex++) {
                if (entryIndex < 9)
                    sprintf(fieldText, "%d,", DOC_THIS->words2AC[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", DOC_THIS->words2AC[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            app->WriteProfileString("GameData", key, recordText);
        }
        if (remainingCount > 0) {
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            sprintf(fieldText, "%ld,", (long)DOC_THIS->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            sprintf(fieldText, "%d,", remainingCount);
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < remainingCount; entryIndex++) {
                if (entryIndex < remainingCount - 1)
                    sprintf(fieldText, "%d,", DOC_THIS->words2AC[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", DOC_THIS->words2AC[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            app->WriteProfileString("GameData", key, recordText);
        }
    }
}
// ---- 0x426f10 WORLDGEN.CPP

void CDeskcppDoc::finishWorldRecords()
{
}
// ---- 0x426f20 ITEMS.CPP

void CDeskcppDoc::filterExcludedZones()
{
    int entryIndex = 0;
    int entryCount = awardIds.GetSize();
    CWordArray keptIds;
    for (; entryIndex < entryCount; entryIndex++) {
        if ((reinterpret_cast<Zone *>(zones[awardIds[entryIndex]]))->type != 1)
            keptIds.Add(awardIds[entryIndex]);
    }
    awardIds.RemoveAll();
    entryCount = keptIds.GetSize();
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++)
        awardIds.Add(keptIds[entryIndex]);
}
// ---- 0x426ff0 ITEMS.CPP

// Original primary is 229 bytes; its switch support extends the span to 260.
// Retain the complete native code/tables; extent and placement debt remain.
void CDeskcppDoc::refreshObjectTiles(short zoneIndex)
{
    Zone *zone;
    int objectCount;
    int objectIndex;
    ZoneHotspot *object;
    if (zoneIndex < 0)
        return;

    zone = reinterpret_cast<Zone *>(zones[zoneIndex]);
    if (zone == NULL)
        return;

    objectCount = zone->objects.GetSize();
    for (objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        object = (ZoneHotspot *)zone->objects[objectIndex];
        switch (object->type) {
        case ZOBJ_QUEST_ITEM:
        case ZOBJ_QUEST_NPC:
        case ZOBJ_QUEST_WEAPON:
        case ZOBJ_MAP_ITEM:
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
            if (object->enabled == 1 && object->param >= 0) {
                int tile = zone->cell(object->x, object->y, 1);
                if (tile < 0)
                    zone->setCell(object->x, object->y, 1, object->param);
            }
            break;

        case ZOBJ_BONUS_ITEM:
            if (object->enabled == 1) {
                object->param = TILE_ID_ADEGAN_CRYSTAL;
                int tile = zone->cell(object->x, object->y, 1);
                if (tile < 0)
                    zone->setCell(object->x, object->y, 1, TILE_ID_ADEGAN_CRYSTAL);
            }
            break;
        }
    }
}
// ---- 0x427100 ITEMS.CPP

int CDeskcppDoc::findZoneCell(short zoneIndex, int *column,
    int *row)
{
    int mapRow, mapColumn;

    if (zoneIndex < 0 || zoneIndex >= zones.GetSize())
        return 0;

    for (mapRow = 0; mapRow < WORLD_GRID_SIZE; ++mapRow) {
        for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; ++mapColumn) {
            if (worldCells[mapRow][mapColumn].zoneId == zoneIndex) {
                *column = mapColumn;
                *row = mapRow;
                return 1;
            }
        }
    }
    return 0;
}
// ---- 0x427170 ITEMS.CPP

// Neighbor flags describe assigned map cells, not collision-free movement.
unsigned char CDeskcppDoc::neighborMask()
{
    if (!activeZone)
        return 0;
    if (activeZone->type == ZONE_TYPE_ROOM ||
        activeZone->type == ZONE_TYPE_LOADING ||
        activeZone->type == ZONE_TYPE_VICTORY ||
        activeZone->type == ZONE_TYPE_DEFEAT)
        return 0;
    if (mapColumn < 0 || mapRow < 0)
        return 0;

    unsigned char mask = 0;
    if (mapColumn > 0 &&
        worldCells[mapRow][mapColumn - 1].zoneId >= 0)
        mask |= MAP_NEIGHBOR_LEFT;
    if (mapColumn < WORLD_GRID_LAST &&
        worldCells[mapRow][mapColumn + 1].zoneId >= 0)
        mask |= MAP_NEIGHBOR_RIGHT;
    if (mapRow > 0 &&
        worldCells[mapRow - 1][mapColumn].zoneId >= 0)
        mask |= MAP_NEIGHBOR_UP;
    if (mapRow < WORLD_GRID_LAST &&
        worldCells[mapRow + 1][mapColumn].zoneId >= 0)
        mask |= MAP_NEIGHBOR_DOWN;
    return mask;
}
// ---- 0x427260 ITEMS.CPP

void CDeskcppDoc::writeLinkedZones(CFile *file, short zoneIndex,
    int includeTiles)
{
    Zone *zone = reinterpret_cast<Zone *>(zones[zoneIndex]);

    file->Write(&zoneIndex, sizeof(zoneIndex));
    int tilesFlag = includeTiles;
    file->Write(&tilesFlag, sizeof(tilesFlag));
    zone->writeZone(file, tilesFlag);

    int objectCount = zone->objects.GetSize();
    for (int objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        ZoneHotspot *object =
            (ZoneHotspot *)zone->objects[objectIndex];
        if (object->type == ZOBJ_DOOR_IN) {
            short linkedIndex = object->param;
            if (linkedIndex >= 0)
                writeLinkedZones(file, linkedIndex, tilesFlag);
        }
    }
}
// ---- 0x427300 ITEMS.CPP

void CDeskcppDoc::readLinkedZones(CFile *file, short zoneIndex,
    int includeTiles)
{
#if _SPANISH
    Zone *zone = reinterpret_cast<Zone *>(zones[zoneIndex]);
    zone->readZone(file, includeTiles);
    int objectCount = zone->objects.GetSize();
#else
    // Source-form hypothesis: C-style declarations, stream-buffer slots fixed.
    // Same seven meaningful locals; no new storage or reconstruction credit.
    int objectCount;
    int objectIndex;
#endif
    int loadedIncludeTiles;
#if _SPANISH
    for (int objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        ZoneHotspot *object =
#else
    ZoneHotspot *object;
    short expectedIndex;
    Zone *zone;
    short loadedIndex;

    zone = reinterpret_cast<Zone *>(zones[zoneIndex]);
    zone->readZone(file, includeTiles);
    objectCount = zone->objects.GetSize();
    for (objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        object =
#endif
            (ZoneHotspot *)zone->objects[objectIndex];
        if (object->type == ZOBJ_DOOR_IN) {
#if _SPANISH
            short expectedIndex = object->param;
#else
            expectedIndex = object->param;
#endif
            if (expectedIndex >= 0) {
#if _SPANISH
                short loadedIndex;
#endif
                file->Read(&loadedIndex, sizeof(loadedIndex));
                file->Read(&loadedIncludeTiles, sizeof(loadedIncludeTiles));
                if (loadedIndex != expectedIndex)
                    return;
                readLinkedZones(file, expectedIndex, loadedIncludeTiles);
            }
        }
    }
}
// ---- 0x4273c0 ITEMS.CPP

void CDeskcppDoc::OnUpdateFileSave(CCmdUI *pCmdUI)
{
    switch (mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        pCmdUI->Enable(FALSE);
        break;
    default:
        if (result == 0)
            pCmdUI->Enable(TRUE);
        else
            pCmdUI->Enable(FALSE);
        break;
    }
}
// Independently observed message callbacks absent from the pinned inventory.
// Their code and compiler tables earn no implemented-body or matching credit.
void CDeskcppDoc::OnUpdateAppExit(CCmdUI *pCmdUI)
{
    if (mode != GAME_MODE_SCRIPT && mode != GAME_MODE_ZONE_TRANSITION && mode != GAME_MODE_DIALOG)
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}

// ---- 0x427470 ITEMS.CPP

void CDeskcppDoc::OnUpdateWindowHideme(CCmdUI *pCmdUI)
{
    if (mode != GAME_MODE_SCRIPT && mode != GAME_MODE_ZONE_TRANSITION)
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}
// ---- 0x4274a0 ITEMS.CPP

void CDeskcppDoc::OnUpdateNewWorld(CCmdUI *pCmdUI)
{
    switch (mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        if (transition == SCREEN_KIND_OVERVIEW || transition == 1)
            pCmdUI->Enable(FALSE);
        else
            pCmdUI->Enable(TRUE);
        break;
    default:
        pCmdUI->Enable(TRUE);
        break;
    }
}
// Independently observed message callbacks absent from the pinned inventory.
// Their code and compiler tables earn no implemented-body or matching credit.
void CDeskcppDoc::OnUpdateLoadGame(CCmdUI *pCmdUI)
{
    switch (mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        if (transition == SCREEN_KIND_OVERVIEW || transition == 1)
            pCmdUI->Enable(FALSE);
        else
            pCmdUI->Enable(TRUE);
        break;
    default:
        pCmdUI->Enable(TRUE);
        break;
    }
}

void CDeskcppDoc::OnUpdateReplayWorld(CCmdUI *pCmdUI)
{
    switch (mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        if (transition == SCREEN_KIND_OVERVIEW || transition == 1)
            pCmdUI->Enable(FALSE);
        else
            pCmdUI->Enable(TRUE);
        break;
    default:
        pCmdUI->Enable(TRUE);
        break;
    }
}

void CDeskcppDoc::OnReplayWorld()
{
    int savedMode = mode;
    int reply;

    mode = GAME_MODE_SUSPENDED;
    if (result == 0)
        reply = AfxMessageBox(IDS_MSG_CONFIRM_REPLAY_WORLD, MB_YESNO, 0);
    else
        reply = IDYES;

    if (reply == IDYES) {
        if (recordIndex > 0) {
            questPick = recordIndex;
        } else {
            switch (worldType) {
            case WORLD_TYPE_DESERT:
                {
                    readGoalHistory();
                    int historyCount = goalLog.GetSize();
                    if (historyCount > 0)
                        questPick = goalLog[historyCount - 1];
                    else {
                        AfxMessageBox(IDS_MSG_NO_STORY_TO_REPLAY);
                        return;
                    }
                }
                break;
            case WORLD_TYPE_SNOW:
                {
                    readAlaskaGoalHistory();
                    int historyCount = words298.GetSize();
                    if (historyCount > 0)
                        questPick = words298[historyCount - 1];
                    else {
                        AfxMessageBox(IDS_MSG_NO_STORY_TO_REPLAY);
                        return;
                    }
                }
                break;
            case WORLD_TYPE_FOREST:
                {
                    prepareWorldOregon();
                    int historyCount = words2AC.GetSize();
                    if (historyCount > 0)
                        questPick = words2AC[historyCount - 1];
                    else {
                        AfxMessageBox(IDS_MSG_NO_STORY_TO_REPLAY);
                        return;
                    }
                }
                break;
            }
        }
        excludedZones.RemoveAll();
        awardIds.RemoveAll();
        busy = 1;
        keepTerrain = 1;
        activeZone = NULL;
        int resetResult = resetWorld(randomPackedValue(), 0);
        keepTerrain = 0;
        if (!resetResult) {
            mode = GAME_MODE_FATAL_ERROR;
            return;
        }
        busy = 0;
    } else {
        questPick = -1;
        mode = savedMode;
    }
}
// ---- 0x4277a0 ITEMS.CPP

int CDeskcppDoc::resetWorld(ULONG seed, int loadingGame)
{
    int transitionStep, index, row, inventoryCount;

    hideHero = 1;
    status = band = 1;
    legacyWeaponCharge2 = legacyWeaponCharge1 = blasterRifleCharge =
        blasterCharge = forceCharge = 0;
    weapon = NULL;
    endState = result = 0;
    mode = GAME_MODE_SCREEN;
    transition = 1;

    POSITION viewPosition = GetFirstViewPosition();
    CDeskcppView *view = (CDeskcppView *)GetNextView(viewPosition);
    if (view != NULL) {
        for (transitionStep = 0; transitionStep < 5; ++transitionStep) {
            view->runSequence(ZONE_ID_CITY_SOUTHWEST, (short)transitionStep);
            clock_t frameEnd = clock() + 100;
            while (clock() < frameEnd)
                ;
        }
        mode = GAME_MODE_SUSPENDED;
        view->nStep = 0;
        view->flushSound();
        view->playSound(MUSIC_ID_FLOURISH);
    }
    selectInitialZone();
    actorX = actorY = 0;
    updateViewport();
    actorGuard = 1;
    mode = GAME_MODE_SCREEN;
    transition = 1;
    // The original assumes an attached view beyond the animation branch.
    view->present(NULL);
    if (!loadingGame)
        view->nZone = ZONE_ID_CITY_SOUTHWEST;

    inventoryCount = inventory.GetSize();
    for (index = 0; index < inventoryCount; ++index)
        delete inventory[index];
    inventory.RemoveAll();
    UpdateAllViews(NULL);

    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (index = 0; index < WORLD_GRID_SIZE; ++index) {
            worldZones[row][index] = NULL;
            worldCells[row][index].zoneId = -1;
            worldCells[row][index].questStep = -1;
            worldCells[row][index].alternateQuestStep = -1;
            worldCells[row][index].type = -1;
            worldCells[row][index].requiredTileId = -1;
            worldCells[row][index].alternateRequiredTileId = -1;
            worldCells[row][index].rewardTileId = -1;
            worldCells[row][index].alternateRewardTileId = -1;
            worldCells[row][index].interactionTileId = -1;
            worldCells[row][index].visited = 0;
            worldCells[row][index].objectiveComplete = 0;
            worldCells[row][index].rewardComplete = 0;
            worldCells[row][index].field20 = 0;
            worldCells[row][index].field2C = 0;
            worldCells[row][index].questSource = -1;
            backupCells[row][index].zoneId = -1;
            backupCells[row][index].questStep = -1;
            backupCells[row][index].alternateQuestStep = -1;
            backupCells[row][index].type = -1;
            backupCells[row][index].requiredTileId = -1;
            backupCells[row][index].alternateRequiredTileId = -1;
            backupCells[row][index].rewardTileId = -1;
            backupCells[row][index].alternateRewardTileId = -1;
            backupCells[row][index].interactionTileId = -1;
            backupCells[row][index].visited = 0;
            backupCells[row][index].objectiveComplete = 0;
            backupCells[row][index].rewardComplete = 0;
            backupCells[row][index].field20 = 0;
            backupCells[row][index].field2C = 0;
            backupCells[row][index].questSource = -1;
        }
    }
    if (!loadZoneData())
        return 0;
    resetTmp = 0;
    if (!loadingGame) {
        int generated = 0;
        do {
            if (DOC_THIS->generateWorld((LONG)seed))
                ++generated;
            else
                seed = randomPackedValue();
        } while (!generated);
        snapshotWorld();
        initializeWorld();
    }
    view->m_bBusy = 0;
    if (!loadingGame)
        mode = GAME_MODE_WORLD_START;
    ignoreCollisions = 0;
    revealMap = 0;
    return 1;
}

// ---- 0x427a40 ITEMS.CPP

Tile *CDeskcppDoc::resourceAt(int index)
{
    if (index >= 0 && index < resources.GetSize())
        return (Tile *)resources[index];
    return NULL;
}
// ---- 0x427a70 ITEMS.CPP

Zone *CDeskcppDoc::zoneAtIndex(short index)
{
    if (index >= 0 && index < zones.GetSize())
        return reinterpret_cast<Zone *>(zones[index]);
    return NULL;
}
// ---- 0x427aa0 ITEMS.CPP

// Return the first tile-table index with this pointer, or -1 if absent.
int CDeskcppDoc::findTile(Tile *tile)
{
    int resourceIndex = -1;
    int count = resources.GetSize();

    for (int index = 0; index < count; ++index) {
        if (tile == resources[index]) {
            resourceIndex = index;
            break;
        }
    }
    return resourceIndex;
}
// ---- 0x427ae0 DOCRENDER.CPP

void CDeskcppDoc::redrawZone()
{
    if (!activeZone)
    {
        bitmap->clear();
        return;
    }

    // The original renderer uses width for rows and height for columns.
    for (short row = 0; row < activeZone->width; ++row)
    {
        short destY = row * TILE_PIXEL_SIZE;
        for (short column = 0; column < activeZone->height; ++column)
        {
            short destX = column * TILE_PIXEL_SIZE;
            int tileId;
            Tile *tile;

            tileId = activeZone->cell(column, row, 0);
            if (tileId >= 0)
            {
                tile = (Tile *)resources[tileId];
                bitmap->copyPixels(tile->pixels,
                    TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY);
            }

            tileId = activeZone->cell(column, row, 1);
            if (tileId >= 0)
            {
                tile = (Tile *)resources[tileId];
                if (tile->flags & TILE_FLAG_TRANSPARENT)
                    bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY, 0);
                else
                    bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY);
            }

            tileId = activeZone->cell(column, row, 2);
            if (tileId >= 0)
            {
                tile = (Tile *)resources[tileId];
                if (tile->flags & TILE_FLAG_TRANSPARENT)
                    bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY, 0);
                else
                    bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY);
            }
        }
    }
}
// ---- 0x427c80 GRIDALGO.CPP

// Layout debt: original primary 1330 bytes; keep whole native output and tables.

int CDeskcppDoc::adjustGrid(short *grid, short *placementIds)
{
    // The rightward run scan uses its own position local.
#if _SPANISH
    int rightEnd;
    int row;
    int placementAttempts;
    int baseCount;
    int found;
    int column;
    int lastRow;
    int rowBase;
#endif
    int upClear;
#if !_SPANISH
    int placementAttempts;
    int rowBase;
    int found;
    int row;
#endif
    int placementCount;
#if _SPANISH
    int swappedPlacementId;
    int leftClear;
    int downClear;
    int rightClear;
    int stopPlacement;
    int lastColumn;
    int scanFinished;
    int scanPosition;
    int singleCount;
#endif
    int lastPlacementId;
#if _SPANISH
    int placementQuota;
#else
    int scanFinished;
    int leftClear;
    int swappedPlacementId;
    int rightClear;
    int downClear;
    int baseCount;
#endif
    int directionalCount;
#if !_SPANISH
    int placementQuota;
    int column;
    int singleCount;
    int lastColumn;
    int stopPlacement;
    int rightEnd;
    int lastRow;
    int scanPosition;
#endif

    singleCount = 0;
    directionalCount = 0;
    baseCount = 0;

    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            switch (grid[row * WORLD_GRID_SIZE + column]) {
            case WORLD_GRID_NORMAL:
            case WORLD_GRID_GATEWAY_PATH:
            case WORLD_GRID_BLOCKADE_PATH:
                ++baseCount;
                break;
            case WORLD_GRID_GATEWAY_START:
                ++singleCount;
                break;
            case WORLD_GRID_BLOCKADE_WEST:
            case WORLD_GRID_BLOCKADE_EAST:
            case WORLD_GRID_BLOCKADE_NORTH:
            case WORLD_GRID_BLOCKADE_SOUTH:
                ++directionalCount;
                break;
            }
        }
    }

    placementQuota = rand() % (baseCount / 5 + 1) - directionalCount
        + baseCount / 4 - singleCount + 1;
    placementQuota -= 3;
    if (placementQuota < 4)
        placementQuota = 4;

    placementCount = 0;
    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            switch (grid[row * WORLD_GRID_SIZE + column]) {
            case WORLD_GRID_BLOCKADE_WEST:
                if (grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (column > 1 && grid[row * WORLD_GRID_SIZE + column - 2] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column - 2] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - 2] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - 1] = placementCount++;
                }
                break;
            case WORLD_GRID_BLOCKADE_EAST:
                if (grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (column < 8 && grid[row * WORLD_GRID_SIZE + column + 2] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column + 2] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + 2] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + 1] = placementCount++;
                }
                break;
            case WORLD_GRID_BLOCKADE_NORTH:
                if (grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (row > 1 && grid[row * WORLD_GRID_SIZE + column - 20] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column - 20] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - 20] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = placementCount++;
                }
                break;
            case WORLD_GRID_BLOCKADE_SOUTH:
                if (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (row < 8 && grid[row * WORLD_GRID_SIZE + column + 20] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column + 20] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + 20] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = placementCount++;
                }
                break;
            }
        }
    }

    // Source-form hypothesis (round ag-3): rowBase is recomputed for each
    // row while the switch repeats the row * 10 + column index used by the
    // other loops (a duplicated expression). VC4.2 folds both into the one
    // strength-reduced register; the original's lea operand orders follow
    // that temp, not a rowBase induction variable.
    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        rowBase = row * WORLD_GRID_SIZE;
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            switch (grid[row * WORLD_GRID_SIZE + column]) {
            case WORLD_GRID_GATEWAY_END:
                switch (DOC_THIS->adjacentTile(column, row, grid)) {
                case WORLD_GRID_DIR_WEST:
                    scanPosition = column - 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition < 0) {
                            scanPosition = 0;
                            ++scanFinished;
                        } else if (grid[scanPosition + rowBase] != WORLD_GRID_GATEWAY_PATH) {
                            ++scanPosition;
                            ++scanFinished;
                        } else {
                            --scanPosition;
                        }
                    } while (!scanFinished);
                    grid[scanPosition + rowBase] = WORLD_GRID_QUEST_SITE;
                    placementIds[scanPosition + rowBase] = placementCount++;
                    break;
                case WORLD_GRID_DIR_NORTH:
                    scanPosition = row - 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition < 0) {
                            scanPosition = 0;
                            ++scanFinished;
                        } else if (grid[scanPosition * WORLD_GRID_SIZE + column] != WORLD_GRID_GATEWAY_PATH) {
                            ++scanPosition;
                            ++scanFinished;
                        } else {
                            --scanPosition;
                        }
                    } while (!scanFinished);
                    grid[scanPosition * WORLD_GRID_SIZE + column] = WORLD_GRID_QUEST_SITE;
                    placementIds[scanPosition * WORLD_GRID_SIZE + column] = placementCount++;
                    break;
                case WORLD_GRID_DIR_EAST:
                    rightEnd = column + 1;
                    scanFinished = 0;
                    do {
                        if (rightEnd > WORLD_GRID_LAST) {
                            rightEnd = WORLD_GRID_LAST;
                            ++scanFinished;
                        } else if (grid[rowBase + rightEnd] != WORLD_GRID_GATEWAY_PATH) {
                            --rightEnd;
                            ++scanFinished;
                        } else {
                            ++rightEnd;
                        }
                    } while (!scanFinished);
                    grid[rowBase + rightEnd] = WORLD_GRID_QUEST_SITE;
                    placementIds[rowBase + rightEnd] = placementCount++;
                    break;
                case WORLD_GRID_DIR_SOUTH:
                    scanPosition = row + 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition > WORLD_GRID_LAST) {
                            scanPosition = WORLD_GRID_LAST;
                            ++scanFinished;
                        } else if (grid[scanPosition * WORLD_GRID_SIZE + column] != WORLD_GRID_GATEWAY_PATH) {
                            --scanPosition;
                            ++scanFinished;
                        } else {
                            ++scanPosition;
                        }
                    } while (!scanFinished);
                    grid[scanPosition * WORLD_GRID_SIZE + column] = WORLD_GRID_QUEST_SITE;
                    placementIds[scanPosition * WORLD_GRID_SIZE + column] = placementCount++;
                    break;
                }
                break;
            }
        }
    }

    stopPlacement = 0;
    placementAttempts = 0;
    do {
        if (placementCount >= placementQuota)
            ++stopPlacement;
        if (placementAttempts > 200)
            ++stopPlacement;

        if (placementAttempts < 50) {
            column = rand() % WORLD_GRID_SIZE;
            if (column > 0 && column < WORLD_GRID_LAST) {
                row = (rand() % 2) ? 0 : WORLD_GRID_LAST;
                goto tryPlacement;
            }
        } else {
            column = rand() % WORLD_GRID_SIZE;
        }
        row = rand() % WORLD_GRID_SIZE;

    tryPlacement:
        if (placementCount >= placementQuota)
            break;
        // Ring rejection deliberately bypasses the attempt-counter increment.
        if (DOC_THIS->cell(column, row) < 3 && placementAttempts < 150)
            continue;

        switch (grid[row * WORLD_GRID_SIZE + column]) {
        case WORLD_GRID_NORMAL:
        case WORLD_GRID_BLOCKADE_PATH:
            leftClear = 0;
            rightClear = 0;
            upClear = 0;
            downClear = 0;
            if (column == 0 || grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_QUEST_SITE)
                leftClear = 1;
            if (column == WORLD_GRID_LAST || grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_QUEST_SITE)
                rightClear = 1;
            if (row == 0 || grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_QUEST_SITE)
                upClear = 1;
            if (row == WORLD_GRID_LAST || grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_QUEST_SITE)
                downClear = 1;
            if (leftClear && rightClear && upClear && downClear) {
                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_QUEST_SITE;
                placementIds[row * WORLD_GRID_SIZE + column] = placementCount;
                ++placementCount;
            }
            break;
        }
        if (placementCount >= placementQuota)
            break;
        ++placementAttempts;
    } while (!stopPlacement);

    lastPlacementId = placementCount - 1;
    found = 0;
    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            if (placementIds[row * WORLD_GRID_SIZE + column] == lastPlacementId &&
                DOC_THIS->cell(column, row) < 3) {
                lastColumn = column;
                lastRow = row;
                found = 1;
                break;
            }
        }
        if (found)
            break;
    }

    if (found) {
        for (row = 0; row < WORLD_GRID_SIZE; ++row) {
            for (column = 0; column < WORLD_GRID_SIZE; ++column) {
                if (placementIds[row * WORLD_GRID_SIZE + column] >= 0 &&
                    DOC_THIS->cell(column, row) >= 3 &&
                    placementIds[row * WORLD_GRID_SIZE + column] != lastPlacementId) {
                    swappedPlacementId = placementIds[row * WORLD_GRID_SIZE + column];
                    placementIds[row * WORLD_GRID_SIZE + column] = lastPlacementId;
                    placementIds[lastRow * WORLD_GRID_SIZE + lastColumn] = swappedPlacementId;
                    found = 0;
                    break;
                }
            }
            if (!found)
                break;
        }
    }
    return placementCount;
}
