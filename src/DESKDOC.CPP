#include "DESKDOC.H"
#include "RESOURCE.H"
#include "WORLDDLG.H"

#define ID_OPTIONS_SOUND  0x8000
#define ID_OPTIONS_MUSIC  0x8004
#define ID_NEW_WORLD      0x8008
#define ID_LOAD_GAME      0x800A
#define ID_REPLAY_WORLD   0x800B

#define LOGICAL_PALETTE_VERSION 0x300

// Intermediate world-map codes, before cells receive actual zone IDs.
#define SELECT_FINAL_RECORD 9999

// Default 256-color game palette.
RGBQUAD NEAR gamePalette[DIB_COLOR_COUNT] = {
    {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0xFF,0x00}, {0x00,0x00,0xD7,0x00},
    {0x00,0x00,0xB3,0x00}, {0x00,0x00,0x8B,0x00}, {0x00,0x00,0x67,0x00}, {0x00,0x00,0x43,0x00},
    {0xFB,0xFB,0xFB,0x00}, {0xE3,0xE3,0xE3,0x00}, {0xD3,0xD3,0xD3,0x00}, {0xC3,0xC3,0xC3,0x00},
    {0xB3,0xB3,0xB3,0x00}, {0xAB,0xAB,0xAB,0x00}, {0x9B,0x9B,0x9B,0x00}, {0x8B,0x8B,0x8B,0x00},
    {0x7B,0x7B,0x7B,0x00}, {0x73,0x73,0x73,0x00}, {0x63,0x63,0x63,0x00}, {0x53,0x53,0x53,0x00},
    {0x4B,0x4B,0x4B,0x00}, {0x3B,0x3B,0x3B,0x00}, {0x2B,0x2B,0x2B,0x00}, {0x23,0x23,0x23,0x00},
    {0x00,0xC7,0x43,0x00}, {0x00,0xB7,0x3F,0x00}, {0x00,0xAB,0x3F,0x00}, {0x00,0x9F,0x3B,0x00},
    {0x00,0x93,0x37,0x00}, {0x00,0x87,0x33,0x00}, {0x00,0x7B,0x33,0x00}, {0x00,0x6F,0x2F,0x00},
    {0x00,0x63,0x2B,0x00}, {0x00,0x53,0x23,0x00}, {0x00,0x47,0x1F,0x00}, {0x00,0x37,0x17,0x00},
    {0x00,0x27,0x0F,0x00}, {0x00,0x1B,0x0B,0x00}, {0x00,0x0B,0x07,0x00}, {0x00,0x00,0x00,0x00},
    {0x3B,0xFB,0x7B,0x00}, {0x6B,0x7B,0xC3,0x00}, {0x5B,0x53,0xAB,0x00}, {0x53,0x43,0x93,0x00},
    {0x53,0x2B,0x7B,0x00}, {0x4B,0x1B,0x63,0x00}, {0x3B,0x13,0x3B,0x00}, {0xAB,0xD7,0xFF,0x00},
    {0x8F,0xC3,0xF3,0x00}, {0x73,0xB3,0xE7,0x00}, {0x5B,0xA3,0xDB,0x00}, {0x43,0x97,0xCF,0x00},
    {0x2F,0x8B,0xC3,0x00}, {0x1B,0x7F,0xB7,0x00}, {0x0B,0x73,0xAF,0x00}, {0x00,0x6B,0xA3,0x00},
    {0xEB,0xFF,0xFF,0x00}, {0xD7,0xF3,0xF3,0x00}, {0xC7,0xE7,0xE7,0x00}, {0xB7,0xDB,0xDB,0x00},
    {0xA3,0xCF,0xCF,0x00}, {0x97,0xC3,0xC3,0x00}, {0x7F,0xB3,0xB3,0x00}, {0x63,0xA3,0xA3,0x00},
    {0x4F,0x93,0x93,0x00}, {0x3B,0x83,0x83,0x00}, {0x2B,0x73,0x73,0x00}, {0x1B,0x5F,0x5F,0x00},
    {0x0F,0x4F,0x4F,0x00}, {0x07,0x3F,0x3F,0x00}, {0x00,0x2F,0x2F,0x00}, {0x00,0x1F,0x1F,0x00},
    {0x5B,0xFB,0xD3,0x00}, {0x43,0xFB,0xC3,0x00}, {0x23,0xFB,0xB3,0x00}, {0x00,0xFB,0xA3,0x00},
    {0x00,0xE3,0x93,0x00}, {0x00,0xCB,0x83,0x00}, {0x00,0xB3,0x73,0x00}, {0x00,0x9B,0x63,0x00},
    {0x00,0x5B,0x8B,0x00}, {0x00,0x4F,0x77,0x00}, {0x00,0x43,0x67,0x00}, {0x00,0x37,0x57,0x00},
    {0x00,0x2F,0x47,0x00}, {0x00,0x23,0x37,0x00}, {0x00,0x17,0x27,0x00}, {0x00,0x0F,0x17,0x00},
    {0x00,0xFB,0x4F,0x00}, {0x00,0xEF,0x4B,0x00}, {0x00,0xDF,0x47,0x00}, {0x00,0xD3,0x47,0x00},
    {0x00,0x9F,0x67,0x00}, {0x00,0x7F,0x5B,0x00}, {0x00,0x63,0x43,0x00}, {0x00,0x47,0x27,0x00},
    {0x00,0x2B,0x1B,0x00}, {0x23,0x23,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x8B,0x37,0xDB,0x00}, {0x77,0x2B,0xB3,0x00},
    {0xFB,0xFB,0xDB,0x00}, {0xFB,0xFB,0xBB,0x00}, {0xFB,0xFB,0x9B,0x00}, {0xFB,0xFB,0x7B,0x00},
    {0xFB,0xFB,0x5B,0x00}, {0xFB,0xFB,0x43,0x00}, {0xFB,0xFB,0x23,0x00}, {0xFB,0xFB,0x00,0x00},
    {0xE3,0xE3,0x00,0x00}, {0xCB,0xCB,0x00,0x00}, {0xB3,0xB3,0x00,0x00}, {0x9B,0x9B,0x00,0x00},
    {0x83,0x83,0x00,0x00}, {0x73,0x73,0x00,0x00}, {0x5B,0x5B,0x00,0x00}, {0x43,0x43,0x00,0x00},
    {0xFF,0xBF,0x47,0x00}, {0xF7,0xAF,0x33,0x00}, {0xEF,0xA3,0x1F,0x00}, {0xE7,0x97,0x0F,0x00},
    {0xE3,0x8B,0x00,0x00}, {0xCB,0x7B,0x00,0x00}, {0xB3,0x6B,0x00,0x00}, {0x9B,0x5B,0x00,0x00},
    {0x7B,0x47,0x00,0x00}, {0x5F,0x37,0x00,0x00}, {0x43,0x27,0x00,0x00}, {0x27,0x17,0x00,0x00},
    {0xFB,0x63,0x5B,0x00}, {0xFB,0x43,0x43,0x00}, {0xFB,0x23,0x23,0x00}, {0xFB,0x00,0x00,0x00},
    {0xFB,0x00,0x00,0x00}, {0xDB,0x00,0x00,0x00}, {0xC3,0x00,0x00,0x00}, {0xAB,0x00,0x00,0x00},
    {0x8B,0x00,0x00,0x00}, {0x73,0x00,0x00,0x00}, {0x5B,0x00,0x00,0x00}, {0x43,0x00,0x00,0x00},
    {0xBF,0xBB,0xFB,0x00}, {0xAF,0xAB,0xF7,0x00}, {0xA3,0x9B,0xF3,0x00}, {0x97,0x8F,0xEF,0x00},
    {0x87,0x7F,0xEB,0x00}, {0x7F,0x73,0xE7,0x00}, {0x6B,0x5B,0xDF,0x00}, {0x47,0x3B,0xCB,0x00},
    {0xF7,0xB3,0x43,0x00}, {0xF7,0xBB,0x4F,0x00}, {0xF7,0xC7,0x5B,0x00}, {0xF7,0xCF,0x6B,0x00},
    {0xF7,0xD7,0x77,0x00}, {0xF7,0xDF,0x83,0x00}, {0xF7,0xE7,0x93,0x00}, {0xF7,0xCF,0x6B,0x00},
    {0x00,0x43,0xCB,0x00}, {0x00,0x33,0xBB,0x00}, {0x00,0x23,0xA3,0x00}, {0x00,0x1B,0x93,0x00},
    {0x00,0x0B,0x7B,0x00}, {0x00,0x00,0x6B,0x00}, {0x00,0x00,0x53,0x00}, {0x00,0x00,0x43,0x00},
    {0x00,0xFF,0xFF,0x00}, {0x00,0xE3,0xF7,0x00}, {0x00,0xCF,0xF3,0x00}, {0x00,0xB7,0xEF,0x00},
    {0x00,0xA3,0xEB,0x00}, {0x00,0x8B,0xE7,0x00}, {0x00,0x77,0xDF,0x00}, {0x00,0x63,0xDB,0x00},
    {0x00,0x4F,0xD7,0x00}, {0x00,0x3F,0xD3,0x00}, {0x00,0x2F,0xCF,0x00}, {0x77,0xC7,0xE3,0x00},
    {0x6B,0xB7,0xDB,0x00}, {0x63,0xA7,0xD3,0x00}, {0x5B,0x97,0xCB,0x00}, {0x53,0x8B,0xC3,0x00},
    {0xDB,0xEB,0xFB,0x00}, {0xD3,0xE3,0xFB,0x00}, {0xC3,0xDB,0xFB,0x00}, {0xBB,0xD3,0xFB,0x00},
    {0xB3,0xCB,0xFB,0x00}, {0xA3,0xC3,0xFB,0x00}, {0x9B,0xBB,0xFB,0x00}, {0x8F,0xB7,0xFB,0x00},
    {0x83,0xB3,0xFB,0x00}, {0x73,0xA3,0xFB,0x00}, {0x63,0x9B,0xFB,0x00}, {0x5B,0x93,0xF3,0x00},
    {0x5B,0x8B,0xEB,0x00}, {0x53,0x8B,0xDB,0x00}, {0x53,0x83,0xD3,0x00}, {0x4B,0x7B,0xCB,0x00},
    {0x4B,0x7B,0xBB,0x00}, {0x43,0x73,0xB3,0x00}, {0x43,0x6B,0xAB,0x00}, {0x3B,0x63,0xA3,0x00},
    {0x3B,0x63,0x9B,0x00}, {0x33,0x5B,0x93,0x00}, {0x33,0x5B,0x8B,0x00}, {0x2B,0x53,0x83,0x00},
    {0x2B,0x4B,0x73,0x00}, {0x23,0x4B,0x6B,0x00}, {0x23,0x43,0x5B,0x00}, {0x1B,0x3B,0x53,0x00},
    {0x1B,0x3B,0x4B,0x00}, {0x1B,0x33,0x43,0x00}, {0x13,0x2B,0x3B,0x00}, {0x0B,0x23,0x2B,0x00},
    {0x00,0xAB,0x6F,0x00}, {0x00,0xA3,0x6B,0x00}, {0x00,0x9F,0x67,0x00}, {0x00,0xA3,0x6B,0x00},
    {0x00,0xAB,0x6F,0x00}, {0xE7,0x93,0x07,0x00}, {0xE7,0x97,0x0F,0x00}, {0xEB,0x9F,0x17,0x00},
    {0xEF,0xA3,0x23,0x00}, {0xF3,0xAB,0x2B,0x00}, {0xF7,0xB3,0x37,0x00}, {0xEF,0xA7,0x27,0x00},
    {0xEB,0x9F,0x1B,0x00}, {0xE7,0x97,0x0F,0x00}, {0x0B,0xCB,0xFB,0x00}, {0x0B,0xA3,0xFB,0x00},
    {0x0B,0x73,0xFB,0x00}, {0x0B,0x4B,0xFB,0x00}, {0x0B,0x23,0xFB,0x00}, {0x0B,0x73,0xFB,0x00},
    {0x00,0x13,0x93,0x00}, {0x00,0x0B,0xD3,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0x00,0x00,0x00,0x00}, {0xFF,0xFF,0xFF,0x00}
};

// Own the real message entries and runtime-class name in native order.
struct DocumentMessageTables {
    AFX_MSGMAP_ENTRY document[15];
    char className[sizeof("CDeskcppDoc")];
};

void PASCAL CDeskcppDoc::Construct(void *p)
    { new(p) CDeskcppDoc; }

CRuntimeClass AFXAPP_DATA CDeskcppDoc::classCDeskcppDoc = {
    sharedMessageTables.className, sizeof(CDeskcppDoc), 0xFFFF,
    CDeskcppDoc::Construct, RUNTIME_CLASS(CDocument), NULL
};
static AFX_CLASSINIT _init_CDeskcppDoc(&CDeskcppDoc::classCDeskcppDoc);
CRuntimeClass* CDeskcppDoc::GetRuntimeClass() const
    { return &CDeskcppDoc::classCDeskcppDoc; }

AFX_MSGMAP* CDeskcppDoc::GetMessageMap() const
    { return &CDeskcppDoc::messageMap; }
AFX_MSGMAP AFXAPP_DATA CDeskcppDoc::messageMap = {
    &(CDocument::messageMap),
    (AFX_MSGMAP_ENTRY FAR*) &CDeskcppDoc::sharedMessageTables.document[0]
};
DocumentMessageTables BASED_CODE CDeskcppDoc::sharedMessageTables = {
  {
    //{{AFX_MSG_MAP(CDeskcppDoc)
    ON_COMMAND(ID_OPTIONS_SOUND, OnSound)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_SOUND, OnUpdateSound)
    ON_COMMAND(ID_OPTIONS_MUSIC, OnMusic)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_MUSIC, OnUpdateMusic)
    ON_COMMAND(ID_NEW_WORLD, OnNewWorld)
    ON_COMMAND(ID_FILE_SAVE, OnFileSave)
    ON_COMMAND(ID_LOAD_GAME, OnLoadGame)
    ON_COMMAND(ID_REPLAY_WORLD, OnReplayWorld)
    ON_UPDATE_COMMAND_UI(ID_FILE_SAVE, OnUpdateFileSave)
    ON_UPDATE_COMMAND_UI(ID_APP_EXIT, OnUpdateAppExit)
    ON_UPDATE_COMMAND_UI(ID_WINDOW_HIDEME, OnUpdateWindowHideme)
    ON_UPDATE_COMMAND_UI(ID_NEW_WORLD, OnUpdateNewWorld)
    ON_UPDATE_COMMAND_UI(ID_LOAD_GAME, OnUpdateLoadGame)
    ON_UPDATE_COMMAND_UI(ID_REPLAY_WORLD, OnUpdateReplayWorld)
    //}}AFX_MSG_MAP
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
  },
  "CDeskcppDoc"
};

#include "ZONETYPE.H"
#include "GAME.H"
#include "ZENTITY.H"

// Return the direction of the first gateway-path neighbor.
int CDeskcppDoc::adjacentTile(int column, int row, const int *grid)
{
    int left = 0, right = 0, up = 0, down = 0;

    if (column > 0)
        left = 1;
    if (column < WORLD_GRID_LAST)
        right = 1;
    if (row > 0)
        up = 1;
    if (row < WORLD_GRID_LAST)
        down = 1;

    if (left && grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_WEST;
    if (right && grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_EAST;
    if (up && grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_NORTH;
    if (down && grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_SOUTH;

    return WORLD_GRID_DIR_NONE;
}

#include <afxwin.h>
#include "TILE.H"

#pragma pack(1)

// TILE records contain DWORD flags followed by 32x32 indexed pixels.
// Allocate every tile before reading any records.
int CDeskcppDoc::readTiles(CFile *file, long chunkSize)
{
    Tile *tile = NULL;
    int tileCount = chunkSize / (sizeof(tile->flags) + sizeof(tile->pixels));
    Tile *newTile = NULL;
    int tileIndex;
    MSG msg;

    resources.SetSize(tileCount);
    for (tileIndex = 0; tileIndex < tileCount; tileIndex++)
    {
        TRY
        {
            tile = new Tile;
        }
        CATCH_ALL(e)
        {
            THROW_LAST();
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        if (tile == NULL)
            return 0;
        resources[tileIndex] = tile;
    }
    for (tileIndex = 0; tileIndex < tileCount; tileIndex++)
    {
        PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
        tile = (Tile *)resources[tileIndex];
        file->Read(&tile->flags, sizeof(tile->flags));
        file->Read(tile->pixels, sizeof(tile->pixels));
    }
    return 1;
}

#include "RENDER.H"

// Return a cached overview-icon slot, or -1 for a cell without a usable zone.
int CDeskcppDoc::mapDisplay(int column, int row, int mapMode)
{
    int zoneId = worldCells[row][column].zoneId;
    int zoneType = worldCells[row][column].type;

    if (zoneId >= 0) {
        int questStep = worldCells[row][column].questStep;
        int rewardTileId = worldCells[row][column].rewardTileId;
        int visited = worldCells[row][column].visited;
        int objectiveComplete = worldCells[row][column].objectiveComplete;
        int rewardComplete = worldCells[row][column].rewardComplete;

        switch (zoneType) {
        default:
            return MAP_ICON_NONE;

        case ZONE_TYPE_EMPTY:
            {
                if (visited == 0 && revealMap == 0)
                    return MAP_ICON_HIDDEN;
                if (rewardTileId >= 0)
                    return rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;

                Zone *zone = (Zone *)zones[zoneId];
                int count = zone->objects.GetSize();
                if (count > 0) {
                    for (int i = 0; i < count; ++i) {
                        ZoneHotspot *object = (ZoneHotspot *)zone->objects[i];
                        if (object->type == ZOBJ_MAP_TRAVEL &&
                            (revealMap != 0 || object->enabled == 1))
                            return mapMode != 0 ? MAP_ICON_TRAVEL_TARGET : MAP_ICON_TRAVEL_POINT;
                    }
                }
                return MAP_ICON_PLAIN;
            }

        case ZONE_TYPE_BLOCKADE_NORTH:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_NORTH_DONE : MAP_ICON_BLOCKADE_NORTH;

        case ZONE_TYPE_BLOCKADE_SOUTH:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_SOUTH_DONE : MAP_ICON_BLOCKADE_SOUTH;

        case ZONE_TYPE_BLOCKADE_EAST:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_EAST_DONE : MAP_ICON_BLOCKADE_EAST;

        case ZONE_TYPE_BLOCKADE_WEST:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_WEST_DONE : MAP_ICON_BLOCKADE_WEST;

        case ZONE_TYPE_GATEWAY_START:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_GATEWAY_DONE : MAP_ICON_GATEWAY;

        case ZONE_TYPE_GATEWAY_END:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_GATEWAY_DONE : MAP_ICON_GATEWAY;

        case ZONE_TYPE_GOAL:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return rewardComplete != 0 ? MAP_ICON_GOAL_DONE : MAP_ICON_GOAL;

        case ZONE_TYPE_TOWN:
            return MAP_ICON_TOWN;

        case ZONE_TYPE_RESERVED:
            return MAP_ICON_PLAIN;

        case ZONE_TYPE_TRADE:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            if (questStep >= 0)
                return objectiveComplete != 0 && rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;
            return MAP_ICON_PLAIN;

        case ZONE_TYPE_USE:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            if (questStep >= 0)
                return objectiveComplete != 0 && rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;
            return MAP_ICON_PLAIN;

        case ZONE_TYPE_FIND:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            if (rewardTileId >= 0)
                return rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;
            return MAP_ICON_PLAIN;
        }
    }
    return MAP_ICON_NONE;
}

#include <afxcoll.h>
#include <stddef.h>

// The irregular resource order supplies mapDisplay's overview-icon slots.
void CDeskcppDoc::loadResourceSlots()
{
    overviewSprites[MAP_ICON_PLAIN] = (Tile *)resources[TILE_ID_MAP_PLAIN];
    overviewSprites[MAP_ICON_TOWN] = (Tile *)resources[TILE_ID_MAP_TOWN];
    overviewSprites[MAP_ICON_QUEST] = (Tile *)resources[TILE_ID_MAP_QUEST];
    overviewSprites[MAP_ICON_QUEST_DONE] = (Tile *)resources[TILE_ID_MAP_QUEST_DONE];
    overviewSprites[MAP_ICON_GATEWAY] = (Tile *)resources[TILE_ID_MAP_GATEWAY];
    overviewSprites[MAP_ICON_GATEWAY_DONE] = (Tile *)resources[TILE_ID_MAP_GATEWAY_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_NORTH] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_NORTH];
    overviewSprites[MAP_ICON_BLOCKADE_SOUTH] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_SOUTH];
    overviewSprites[MAP_ICON_BLOCKADE_WEST] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_WEST];
    overviewSprites[MAP_ICON_BLOCKADE_EAST] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_EAST];
    overviewSprites[MAP_ICON_BLOCKADE_NORTH_DONE] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_NORTH_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_SOUTH_DONE] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_SOUTH_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_WEST_DONE] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_WEST_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_EAST_DONE] = (Tile *)resources[TILE_ID_MAP_BLOCKADE_EAST_DONE];
    overviewSprites[MAP_ICON_GOAL_DONE] = (Tile *)resources[TILE_ID_MAP_GOAL_DONE];
    overviewSprites[MAP_ICON_PLAYER] = (Tile *)resources[TILE_ID_MAP_PLAYER];
    overviewSprites[MAP_ICON_GOAL] = (Tile *)resources[TILE_ID_MAP_GOAL];
    overviewSprites[MAP_ICON_HIDDEN] = (Tile *)resources[TILE_ID_MAP_HIDDEN];
    overviewSprites[MAP_ICON_TRAVEL_TARGET] = (Tile *)resources[TILE_ID_MAP_TRAVEL_TARGET];
    overviewSprites[MAP_ICON_TRAVEL_POINT] = (Tile *)resources[TILE_ID_MAP_TRAVEL_POINT];
}

#include "RENDER.H"

#include "BMPLIFE.H"

static inline Tile *tileAt(CDeskcppDoc *state, int id)
{
    return (Tile *)state->resources[id];
}

#define DRAW_BITMAP (this->bitmap)

// Composite ground, middle layer, actor, then foreground at the actor's cell.
void CDeskcppDoc::redrawActor()
{
    if (this->actorGuard != 0 || !this->bitmap || !this->activeZone ||
        !this->actorAnim || !this->heroFrame)
        return;

    int pixelX = this->actorX;
    int pixelY = this->actorY;
    int column = pixelX / TILE_PIXEL_SIZE;
    int row = pixelY / TILE_PIXEL_SIZE;
    int tileId;
    Tile *tile;

    tileId = this->activeZone->cell(column, row, 0);
    if (tileId >= 0)
        DRAW_BITMAP->copyPixels(
            tileAt(this, tileId)->pixels,
            TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);

    tileId = this->activeZone->cell(column, row, 1);
    if (tileId >= 0)
    {
        tile = tileAt(this, tileId);
        if (tile->flags & TILE_FLAG_TRANSPARENT)
            DRAW_BITMAP->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
        else
            DRAW_BITMAP->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
    }

    if (!this->hideHero)
        DRAW_BITMAP->copyTransparent(this->heroFrame->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);

    tileId = this->activeZone->cell(column, row, 2);
    if (tileId >= 0)
    {
        tile = tileAt(this, tileId);
        if (tile->flags & TILE_FLAG_TRANSPARENT)
            DRAW_BITMAP->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
        else
            DRAW_BITMAP->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
    }
}

#include "DESKDOC.H"

#include "RUNTIME.H"
#include "RENDER.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

extern CDeskcppDoc* NEAR g_pDoc;

/////////////////////////////////////////////////////////////////////////////
// CDeskcppDoc construction/destruction

CDeskcppDoc::CDeskcppDoc()
{
    g_pDoc = this;

    revealMap = 0;
    busy = 0;
    noPrompt = 0;
    endState = result = 0;
    soundEnabled = musicEnabled = 1;
    difficulty = 50;
    winCount = 0;
    gameSpeed = 140;
    worldSize = WORLD_SIZE_MEDIUM;
    questPick = -1;

    CWinApp* pApp = AfxGetApp();
    if (pApp != NULL) {
        soundEnabled = pApp->GetProfileInt("OPTIONS", "PlaySound", 1);
        musicEnabled = pApp->GetProfileInt("OPTIONS", "PlayMusic", 1);
        difficulty = pApp->GetProfileInt("OPTIONS", "Difficulty", 50);
        gameSpeed = pApp->GetProfileInt("OPTIONS", "GameSpeed", 140);
        winCount = pApp->GetProfileInt("OPTIONS", "Count", 0);
        worldSize = pApp->GetProfileInt("OPTIONS", "WorldSize", WORLD_SIZE_MEDIUM);
        if (gameSpeed < 95)
            gameSpeed = 95;
        if (gameSpeed > 185)
            gameSpeed = 185;
        mciMode = ((CDeskcppApp*)pApp)->m_mci;
    }

    playRect.top = playRect.left = 12;
    playRect.right = playRect.left + VIEWPORT_SIZE;
    playRect.bottom = playRect.top + VIEWPORT_SIZE;
    itemsBox.left = playRect.right + 11;
    itemsBox.right = itemsBox.left + 162;
    itemsBox.top = 11;
    itemsBox.bottom = itemsBox.top + 224;
    scrollRc.left = itemsBox.right + 7;
    scrollRc.right = scrollRc.left + 16;
    scrollRc.top = itemsBox.top;
    scrollRc.bottom = itemsBox.bottom;
    weaponRect.left = 384;
    weaponRect.right = weaponRect.left + TILE_PIXEL_SIZE;
    weaponRect.top = 256;
    weaponRect.bottom = weaponRect.top + TILE_PIXEL_SIZE;
    statusRc.left = 443;
    statusRc.right = statusRc.left + 33;
    statusRc.top = 256;
    statusRc.bottom = statusRc.top + 33;
    mapBoxRc.left = 325;
    mapBoxRc.top = 250;
    mapBoxRc.right = mapBoxRc.left + 40;
    mapBoxRc.bottom = mapBoxRc.top + 40;
    viewport.left = viewport.top = 0;
    viewport.bottom = VIEWPORT_SIZE;
    viewport.right = VIEWPORT_SIZE;
    band = status = 1;
    actorX = 256;
    actorY = 192;
    unusedMoveStateA = unusedMoveStateB = 0;
    heroFrame = 0;
    animation = NULL;
    actorGuard = 0;
    loadCount = 0;
    resetTmp = -1;
    scrollX = 0;
    scrollDY = 0;
    unusedStateA = 0;
    unusedStateB = 0;
    hideHero = 0;
    column = row = 0;
    selectedResource = NULL;
    colors = gamePalette;
    palette = new CPalette;
    logicalPaletteVersion = LOGICAL_PALETTE_VERSION;
    palNumEntries = sizeof(palEntries) / sizeof(palEntries[0]);
    bitmap = NULL;
    activeZone = NULL;
    zoneIdx = 0;
    zoneNum = 0;
    actorAnim = 0;
    cycleEnabled = 0;
}

// The document owns the objects stored in its collections.
CDeskcppDoc::~CDeskcppDoc()
{
    CWinApp* pApp = AfxGetApp();
    if (pApp != NULL) {
        pApp->WriteProfileInt("OPTIONS", "PlaySound", soundEnabled);
        pApp->WriteProfileInt("OPTIONS", "PlayMusic", musicEnabled);
        pApp->WriteProfileInt("OPTIONS", "Difficulty", difficulty);
        pApp->WriteProfileInt("OPTIONS", "GameSpeed", gameSpeed);
        pApp->WriteProfileInt("OPTIONS", "WorldSize", worldSize);
        pApp->WriteProfileInt("OPTIONS", "Count", winCount);
    }

    int index, count;

    count = inventory.GetSize();
    for (index = 0; index < count; index++)
        delete inventory[index];
    inventory.RemoveAll();

    count = resources.GetSize();
    for (index = 0; index < count; index++) {
        CObject* object = resources[index];
        if (object != NULL)
            delete object;
    }
    resources.RemoveAll();

    count = zones.GetSize();
    for (index = 0; index < count; index++)
        delete zones[index];
    zones.RemoveAll();

    count = animations.GetSize();
    for (index = 0; index < count; index++)
        delete animations[index];
    animations.RemoveAll();

    count = puzzles.GetSize();
    for (index = 0; index < count; index++)
        delete puzzles[index];
    puzzles.RemoveAll();

    count = objects.GetSize();
    for (index = 0; index < count; index++) {
        CObject* object = objects[index];
        if (object != NULL)
            delete object;
    }
    objects.RemoveAll();

    count = itemLedger.GetSize();
    for (index = 0; index < count; index++) {
        CObject* object = itemLedger[index];
        if (object != NULL)
            delete object;
    }
    itemLedger.RemoveAll();

    questIds.RemoveAll();
    usedRecs.RemoveAll();

    delete palette;
    delete bitmap;
}

BOOL CDeskcppDoc::OnNewDocument()
{
    int reportedColorCount = -1;
    if (!CDocument::OnNewDocument())
        return FALSE;

    int mapRow, index;
    for (mapRow = 0; mapRow < WORLD_GRID_SIZE; mapRow++)
        for (index = 0; index < WORLD_GRID_SIZE; index++)
            worldZones[mapRow][index] = NULL;

    HDC hdc = ::GetDC(NULL);
    int bitsPerPixel = ::GetDeviceCaps(hdc, BITSPIXEL);
    cycleEnabled = 1;
    int paletteIndex;
    int systemColorCount = ::GetDeviceCaps(hdc, NUMCOLORS);
    if (systemColorCount > 20) {
        reportedColorCount = systemColorCount;
        systemColorCount = 20;
    }
    ::GetSystemPaletteEntries(hdc, 0,
        sizeof(palEntries) / sizeof(palEntries[0]), palEntries);
    systemColorCount /= 2;

    if (reportedColorCount < 0) {
        for (paletteIndex = 0; paletteIndex < systemColorCount; paletteIndex++) {
            palEntries[paletteIndex].peFlags = 0;
            colors[paletteIndex].rgbRed = palEntries[paletteIndex].peRed;
            colors[paletteIndex].rgbGreen = palEntries[paletteIndex].peGreen;
            colors[paletteIndex].rgbBlue = palEntries[paletteIndex].peBlue;
        }
    } else {
        // Original loop clears entry zero repeatedly, not each reserved entry.
        for (paletteIndex = 0; paletteIndex < systemColorCount; paletteIndex++)
            palEntries[0].peFlags = 0;
        colors[0].rgbRed = colors[0].rgbGreen = colors[0].rgbBlue =
            palEntries[0].peRed = palEntries[0].peGreen = palEntries[0].peBlue = 0;

        COLORREF systemColor = ::GetSysColor(COLOR_BTNFACE);
        colors[1].rgbRed = palEntries[1].peRed = GetRValue(systemColor);
        colors[1].rgbGreen = palEntries[1].peGreen = GetGValue(systemColor);
        colors[1].rgbBlue = palEntries[1].peBlue = GetBValue(systemColor);
        systemColor = ::GetSysColor(COLOR_BTNSHADOW);
        colors[2].rgbRed = palEntries[2].peRed = GetRValue(systemColor);
        colors[2].rgbGreen = palEntries[2].peGreen = GetGValue(systemColor);
        colors[2].rgbBlue = palEntries[2].peBlue = GetBValue(systemColor);
        systemColor = ::GetSysColor(COLOR_BTNHIGHLIGHT);
        colors[3].rgbRed = palEntries[3].peRed = GetRValue(systemColor);
        colors[3].rgbGreen = palEntries[3].peGreen = GetGValue(systemColor);
        colors[3].rgbBlue = palEntries[3].peBlue = GetBValue(systemColor);

        colors[255].rgbRed = colors[255].rgbGreen = colors[255].rgbBlue =
            palEntries[255].peRed = palEntries[255].peGreen = palEntries[255].peBlue = 0xFF;
    }

    int gameColorLimit = DIB_COLOR_COUNT - systemColorCount;
    for (; paletteIndex < gameColorLimit; paletteIndex++) {
        palEntries[paletteIndex].peRed = colors[paletteIndex].rgbRed;
        palEntries[paletteIndex].peGreen = colors[paletteIndex].rgbGreen;
        palEntries[paletteIndex].peBlue = colors[paletteIndex].rgbBlue;
        palEntries[paletteIndex].peFlags = PC_RESERVED;
    }
    for (paletteIndex = DIB_COLOR_COUNT - systemColorCount; paletteIndex < DIB_COLOR_COUNT; paletteIndex++)
        palEntries[paletteIndex].peFlags = 0;

    palette->CreatePalette((LPLOGPALETTE)&logicalPaletteVersion);

    if (bitmap == NULL) {
        TRY
        {
            bitmap = new GameBitmapSurface(ZONE_BITMAP_SIZE, ZONE_BITMAP_SIZE);
        }
        CATCH_ALL(e)
        {
            THROW_LAST();
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
    }
    if (bitmap != NULL)
        bitmap->setColors(0, DIB_COLOR_COUNT, colors);
    bitmap->clear();

    for (index = 0; index < MAP_ICON_BASE_COUNT; index++)
        overviewSprites[index] = NULL;
    ::ReleaseDC(NULL, hdc);
    return TRUE;
}

#include "ZENTITY.H"
#include "ENTITYVW.H"
#include "DESKDOC.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

int CDeskcppDoc::readZones(CFile *file)
{
    int zoneCount;
    Zone *zone;
    int zoneIndex;
    MSG msg;

    file->Read(&zoneCount, sizeof(zoneCount));
    zones.SetSize(zoneCount);
    for (zoneIndex = 0; zoneIndex < zoneCount; zoneIndex++)
    {
        PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
        TRY
        {
            zone = new Zone(18, 18);
        }
        CATCH_ALL(e)
        {
            THROW_LAST();
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        if (zone == NULL)
            return 0;
        zones[zoneIndex] = zone;
        ((RoomTileReader *)zone)->read(file);
    }
    return 1;
}

#include "DOCZONE.INL"
#include "DOCGRID.INL"
#include "DOCWORLD.INL"
#include "DOCDATA.INL"
#include "DOCDRAW.INL"
#include "DOCSAVE.INL"
