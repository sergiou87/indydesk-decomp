#ifndef DESKDOC_H
#define DESKDOC_H
#define MAP_ICON_COUNT 20

#include <afxwin.h>
#include <afxcoll.h>
#include <stddef.h>
#include "MAPCELL.H"

class Tile;
class Zone;
class ActorAnimation;
class GameBitmapSurface;

#pragma pack(1)

// Application object (DESKCPP.CPP).
class CDeskcppApp : public CWinApp {
public:
    CDeskcppApp();

    CString m_strDataPath;
    int m_mci;               // Win3-era MIDI compatibility level: 30 or 40.

// Overrides
    virtual BOOL InitInstance();
    virtual BOOL OnIdle(LONG lCount);

// Implementation
    //{{AFX_MSG(CDeskcppApp)
    afx_msg void OnAppAbout();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

class CDeskcppDoc;
#include "GAMESIZE.H"

#define VIEW_HINT_REDRAW_ALL      0
#define VIEW_HINT_INFORMATION     1
#define VIEW_HINT_WEAPON          2
#define VIEW_HINT_PLAY_AREA       3
#define VIEW_HINT_STATUS          4
#define VIEW_HINT_INITIALIZE      0x18F
// VERS stores a version in the chunk-size field, not a payload length.
#define GAME_DATA_VERSION    0x200L

// The AppWizard document class (document module DESKDOC.CPP).
// Owns loaded game records and the generated world; views borrow their
// resources and active-zone pointers from this document.
class CDeskcppDoc : public CDocument {
protected: // create from serialization only
    CDeskcppDoc();
    DECLARE_DYNCREATE(CDeskcppDoc)

public:
    int zoneIdx;
    int zoneNum;            // Snapshot of the number of loaded zones.
    int scale;              // World-complexity divisor for elapsed-time scoring.
    int mode;              // GAME_MODE_* dispatch state, not animation mode.
    int transition;        // SCREEN_KIND_* in screen mode; otherwise zone-entry effects.
    int endState;           // Pending win/loss request: 1/-1.
    int result;             // Persistent game outcome, separate from the request.
    int questPick;          // Forced final puzzle index; -1 chooses automatically.
    int score;
    int mciMode;
    long startSec;
    // CObArray entries are owned CObject-derived game records.
    CObArray resources;
    CObArray zones;
    CObArray inventory;
    CObArray animations;
    CObArray puzzles;
    CString audio[SOUND_SLOT_COUNT];
    CWordArray questIds;     // Puzzle indices in generation-chain order.
    CWordArray usedRecs;
    CWordArray excludedZones;
    CWordArray awardIds;
    CWordArray diffHist;     // Difficulty samples used in scoring, not time samples.
    CObArray objects;        // Queued item-placement requests.
    CObArray itemLedger;     // Assigned item IDs; distinct from displayed inventory.
    CWordArray goalLog;
    Zone *activeZone;
    CPalette *palette;
    unsigned char unknown1AA[2];
    long seed;
    // Parallel world-coordinate grids: assigned Zone pointers and per-square
    // metadata. Visible world cells need not yet have an assigned Zone.
    Zone *worldZones[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    Tile *overviewSprites[MAP_ICON_COUNT]; // Borrowed from resources.
    MapCell worldCells[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    int column;
    int row;
    unsigned char unknownC2C[2];
    ActorAnimation *animation;
    int weaponCode;
    int resetTmp;           // Generation/reset leftover; starts at -1, then cleared.
    int goalTile;
    int hideHero;
    int noPrompt;
    int cycleEnabled;
    int revealMap;
    int bareRoom;
    WORD logicalPaletteVersion;
    WORD palNumEntries;
    PALETTEENTRY palEntries[DIB_COLOR_COUNT];
    RGBQUAD *colors;
    GameBitmapSurface *bitmap;
    RECT playRect;
    RECT itemsBox;
    RECT scrollRc;
    RECT weaponRect;
    RECT statusRc;
    RECT viewport;
    CRect mapBoxRc;
    int actorGuard;
    int loadCount;
    int savedX;
    int savedY;
    Zone *savedZone;
    int soundEnabled;
    int musicEnabled;
    int status;
    int band;
    int difficulty;
    int gameSpeed;
    int worldSize;
    int winCount;
    int actorX;
    int actorY;
    int unusedMoveStateA;
    int unusedMoveStateB;
    int clickX;
    int clickY;
    Tile *heroFrame;
    ActorAnimation *actorAnim;
    int scrollX;
    int scrollDY;
    int unusedStateA;
    int unusedStateB;
    int activeUse;
    Tile *selectedResource;
    int ignoreCollisions;
    int busy;               // Suppresses entry setup after restore/replay, not view reentry.
    int awardTile;
    int reqTileId;
    int useTileId;
    int questStep;
    int nRoomType;
    int recordIndex;

public:
    virtual ~CDeskcppDoc();
    virtual BOOL OnNewDocument();
    virtual void Serialize(CArchive& ar);

    // Chunk readers populate the collections from DESKTOP.DAW. They read
    // fields individually; the serialized records are not C++ object images.
    int readZones(CFile *file);
    int readAnimations(CFile *file);
    int loadZoneData();
    int readHotspots(CFile *file);
    int readActions(CFile *file);
    int readPuzzles(CFile *file);
    int readTileNames(CFile *file);
#if _SPANISH
    int readTileGenders(CFile *file);
#endif
    int readSounds(CFile *file);
    int loadGameData();
    // TILE records store DWORD flags followed by 32x32 indexed pixels.
    int readTiles(CFile *file, long size);
    int mapDisplay(int x, int y, int mode);
    void loadResourceSlots();
    // Placement helpers share a 10x10 scratch grid. Keep RNG calls in order:
    // the stored seed must reproduce the same generated world.
    void placeCells(int mode, int requestedCount, int *grid,
        int extraLimit, int *extraCount, int limitB,
        int *countB, int *countA);
    int selectRecord(int requiredId, int unused0E, int mode, int unused0A);
    void shuffleRecords(CWordArray *values);
    void collectLinkedObjects(int zoneIndex);
    int readZoneEntitiesAndItems(CFile *file);
    int readZoneTriggerItems(CFile *file);
    int readZoneRewardItems(CFile *file);
    int readAnimationFlags(CFile *file);
    int readAnimationState(CFile *file);
    void selectInitialZone();
    void readBitmapRows(CFile *file);
    int adjacentTile(int x, int y, const int* tile);
    int cell(int column, int row);
    void redrawActor();
    int hasRequiredTile(int zoneIndex, int tileId);
    int hasLinkedRewardTile(int zoneIndex, int tileId);
    int getUseId(int zoneIndex);
    int containsTargetTile(int zoneIndex, int tileId);
    int findReqId(int zoneIndex, int tileId);
    int setAward(int zoneIndex, int tileId);
    int setUseId(int zoneIndex, int tileId);
    int setupGoalZone(int zoneIndex, int questStep, int placementDepth);
    int configureUseZone(int zoneIndex, int questStep, int placementDepth);
    int assignRequiredTile(int zoneIndex, int recordIndex,
        int placementDepth, int tileId);
    int setAwardId(int zoneIndex, int recordIndex,
        int placementDepth, int tileId);
    int setupTradeZone(int zoneIndex, int questStep, int placementDepth);
    int placeZoneChain(int a, int b, int c);
    int placeZoneObject(int a, int b);
    int containsObjectId(int id);
    void insertQueuedId(int id, int mode);
    void removeQueuedId(int id);
    void removeInventoryId(int id);
    void addId(int id, int mode);
    int isZoneExcluded(int zone);
    void excludeZone(int zone);
    void placeEdgeRuns(int mode, int* grid);
    int getReqId(int zoneIndex, int mode);
    int generateZone(int a, int b, int c, int d);
    int zoneAvailable(int zone);
    int generateWorld(long seed);
    int containsId(int id);
    int findGridCell(int limit, int* grid, int* x, int* y);
    int planGridZones(int* grid);
    int findZone(Zone *zone);
    void drawOverview(CDC* pDC, int highlight, int mapMode);
    void updateViewport();
    void drawBevel(CDC* pDC, const RECT* rect, int style, int width);
    unsigned long randomPackedValue();
    void updateTimingValue();
    int findVictoryZoneIndex();
    Zone * findDefeatZone();
    int zoneAt(int x, int y);
    void readGoalHistory();
    void readExcludedZoneHistory();
    void writeGoalHistory();
    void finishWorldA();
    void filterExcludedZones();
    void refreshObjectTiles(int zone);
    int findZoneCell(int zone, int* x, int* y);
    unsigned char neighborMask();
    // Follow linked-zone hotspots when saving/restoring mutable room state.
    void writeLinkedZones(CFile* file, int a, int b);
    void readLinkedZones(CFile* file, int a, int b);
    int resetWorld(unsigned long seed, int mode);
    Tile * resourceAt(int index);
    Zone * zoneAtIndex(int index);
    int findTile(Tile *tile);
    void redrawZone();
    int adjustGrid(int* a, int* b);

protected:
    static struct DocumentMessageTables BASED_CODE sharedMessageTables;
    //{{AFX_MSG(CDeskcppDoc)
    afx_msg void OnSound();
    afx_msg void OnUpdateSound(CCmdUI* pCmdUI);
    afx_msg void OnMusic();
    afx_msg void OnUpdateMusic(CCmdUI* pCmdUI);
    afx_msg void OnNewWorld();
    afx_msg void OnFileSave();
    afx_msg void OnLoadGame();
    afx_msg void OnReplayWorld();
    afx_msg void OnUpdateFileSave(CCmdUI* pCmdUI);
    afx_msg void OnUpdateAppExit(CCmdUI* pCmdUI);
    afx_msg void OnUpdateWindowHideme(CCmdUI* pCmdUI);
    afx_msg void OnUpdateNewWorld(CCmdUI* pCmdUI);
    afx_msg void OnUpdateLoadGame(CCmdUI* pCmdUI);
    afx_msg void OnUpdateReplayWorld(CCmdUI* pCmdUI);
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

#pragma pack()

#define GAME_MODE_SUSPENDED        0
#define GAME_MODE_SCRIPT           1
#define GAME_MODE_WALKING          2
#define GAME_MODE_IDLE             3
#define GAME_MODE_DRAGGING         4
#define GAME_MODE_DIALOG           5
#define GAME_MODE_ZONE_TRANSITION  6
#define GAME_MODE_SCREEN           7
#define GAME_MODE_ATTACKING        8
#define GAME_MODE_PICKUP           9
#define GAME_MODE_WORLD_START      11
#define GAME_MODE_FATAL_ERROR      12

// transition values only while mode == GAME_MODE_SCREEN.
#define SCREEN_KIND_LOADING        1
#define SCREEN_KIND_VICTORY         2
#define SCREEN_KIND_DEFEAT          3
#define SCREEN_KIND_OVERVIEW        4

// Initial entry and new-world reset animation use this fixed zone index.
#define ZONE_ID_START               0x78

// Temporary generation topology, not MapCell::type or Zone::type.
#define WORLD_GRID_EMPTY            0
#define WORLD_GRID_NORMAL           1
#define WORLD_GRID_GATEWAY_START    101
#define WORLD_GRID_GATEWAY_END      102
#define WORLD_GRID_GATEWAY_PATH     104
#define WORLD_GRID_START            201
#define WORLD_GRID_BLOCKADE_PATH    300
#define WORLD_GRID_BLOCKADE_WEST    301
#define WORLD_GRID_BLOCKADE_EAST    302
#define WORLD_GRID_BLOCKADE_NORTH   303
#define WORLD_GRID_BLOCKADE_SOUTH   304
#define WORLD_GRID_RESERVED         305
#define WORLD_GRID_QUEST_SITE       306

// adjacentTile's one-based direction result, not an actor-facing value.
#define WORLD_GRID_DIR_NONE         0
#define WORLD_GRID_DIR_WEST         1
#define WORLD_GRID_DIR_NORTH        2
#define WORLD_GRID_DIR_EAST         3
#define WORLD_GRID_DIR_SOUTH        4

// Overview cache slots, not tile IDs or Windows resources.
#define MAP_ICON_NONE                   -1
#define MAP_ICON_PLAIN                   0
#define MAP_ICON_TOWN                    1
#define MAP_ICON_QUEST                   2
#define MAP_ICON_QUEST_DONE              3
#define MAP_ICON_GATEWAY                 4
#define MAP_ICON_GATEWAY_DONE            5
#define MAP_ICON_BLOCKADE_NORTH          6
#define MAP_ICON_BLOCKADE_SOUTH          7
#define MAP_ICON_BLOCKADE_WEST           8
#define MAP_ICON_BLOCKADE_EAST           9
#define MAP_ICON_BLOCKADE_NORTH_DONE     10
#define MAP_ICON_BLOCKADE_SOUTH_DONE     11
#define MAP_ICON_BLOCKADE_WEST_DONE      12
#define MAP_ICON_BLOCKADE_EAST_DONE      13
#define MAP_ICON_GOAL_DONE               14
#define MAP_ICON_PLAYER                  15
#define MAP_ICON_GOAL                    16
#define MAP_ICON_HIDDEN                  17
#define MAP_ICON_TRAVEL_TARGET           18
#define MAP_ICON_TRAVEL_POINT            19
// Original initialization/fallback covers only slots 0 through 15.
#define MAP_ICON_BASE_COUNT              16

#endif
