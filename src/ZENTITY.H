#ifndef ZENTITY_H
#define ZENTITY_H

class ZoneHotspot;

#include <afx.h>
#include <afxcoll.h>
#undef _AFX_ENABLE_INLINES
#include <afxwin.h>
class Zone;
class Tile;
class ZoneEntity;
#include "GAMESIZE.H"

// Runtime script triggers, separate from condition opcodes and result flags.
#define ACTION_EVENT_STAND             1
#define ACTION_EVENT_BUMP              2
#define ACTION_EVENT_USE_ITEM          3
#define ACTION_EVENT_ENTER             4
#define ACTION_EVENT_ZONE_READY        5

// Runtime script results, not serialized opcodes or event selectors.
#define ACTION_RESULT_SOUND_HANDLED     0x0001
#define ACTION_RESULT_SPEECH            0x0002
#define ACTION_RESULT_ACTOR_MOVED       0x0004
#define ACTION_RESULT_PICKUP            0x0008
#define ACTION_RESULT_HOTSPOTS          0x0010
#define ACTION_RESULT_TILES             0x0020
#define ACTION_RESULT_ENTITIES          0x0040
#define ACTION_RESULT_PRESENTED         0x0080
#define ACTION_RESULT_ACTOR_VISIBILITY  0x0100
#define ACTION_RESULT_GAME_END          0x0200
#define ACTION_RESULT_INVENTORY         0x0400
#define ACTION_RESULT_ZONE_CHANGE       0x0800
// Speech, pickup, or tile work suppresses the normal blocked-cell fallback.
#define ACTION_RESULT_BUMP_HANDLED_MASK 0x002A

// Moving creature/actor state; x/y and secondaryX/Y are tile coordinates.
// Save files transfer the sixteen words after CObject individually.
class ZoneEntity : public CObject {
public:
    int id;                 // Animation-table index, not the entity-array index.
    int x;
    int y;
    int damage;             // Accumulated damage, not remaining health.
    int active;             // Enables updates and combat interaction.
    int aiPhase;            // Chase/avoid phase for movement behavior 6.
    int secondaryX;         // Projectile position or falling origin.
    int secondaryY;
    int behaviorCount;      // Pursuit/retreat counter for movement behavior 1.
    int falling;
    int retreat;
    int auxWord;            // Saved opaque state; no gameplay reader identified.
    int shot_dx;            // Secondary projectile direction, in tiles.
    int shot_dy;
    int auxStep;            // Projectile step count or falling-origin init flag.
    int animIdx;            // Four-step frame selector for falling entities.

    ZoneEntity();
    virtual ~ZoneEntity();
};

class CDeskcppDoc;
class CDeskcppView;

// Room tile layers and owned hotspots, action scripts and moving entities.
// The three word arrays contain the room's linked puzzle/item IDs.
class Zone : public CObject {
public:
    unsigned long type;
    int entered;
    int width;
    int height;
    int tiles[ZONE_MAX_SIZE][ZONE_MAX_SIZE][ZONE_LAYER_COUNT];
    CObArray objects;
    CObArray actions;
    CObArray entities;
    CWordArray reqIds;
    CWordArray outIds;
    CWordArray useIds;
    int savedState[ZONE_STATE_COUNT]; // Last two words preserve actor x/y on exit.

    Zone(int width, int height);
    ~Zone();
    ZoneHotspot* findEnabledHotspot(int x, int y);
    int classify(int x, int y);
    int cell(int x, int y, int layer);
    void setCell(int x, int y, int layer, int value);
    void enableLoadedHotspots();
    int damageEntity(int x, int y, CObArray *animations, int damage,
        CDeskcppDoc *state, CDeskcppView *view);
    // event uses ACTION_EVENT_*; both entry points return ACTION_RESULT_* bits.
    int evaluateActions(int event, int x, int y, int dx, int dy,
        int unused, CDC *dc, CDeskcppDoc *state, CDeskcppView *view);
    int executeAction(int actionIndex, CDC *dc,
        CDeskcppDoc *state, CDeskcppView *view);
    int isTileOpen(int x, int y, CObArray *tileList);
    void readZone(CFile *file, int includeFullState);
    void writeZone(CFile *file, int includeFullState);
    void readEntitiesAndItems(CFile *file);
    void readRewardItems(CFile *file);
    void readTriggerItems(CFile *file);
};

#include "TILE.H"

// Zone hotspot record: sub_1636A constructor, sub_1639E reader,
// sub_1649A destructor.
class ZoneHotspot : public CObject {
public:
    unsigned long type;     // ZOBJ_* hotspot kind, separate from Zone::type.
    int enabled;
    int x;
    int y;
    int param;

    ZoneHotspot();
    void readTypedRecord(CFile *file);
    ~ZoneHotspot();
};

// Explicit Zone receiver retains the original Win16 far-pascal call ABI.
int FAR PASCAL findZoneDetour(int x, int y, int dx, int dy,
    CObArray *resources, int allowOccupiedDetour, Zone *zone);

#define ZOBJ_QUEST_ITEM             0
#define ZOBJ_QUEST_NPC              1
#define ZOBJ_QUEST_WEAPON           2
#define ZOBJ_VEHICLE_TO             3
#define ZOBJ_VEHICLE_BACK           4
#define ZOBJ_MAP_ITEM               5
#define ZOBJ_ITEM                   6
#define ZOBJ_NPC                    7
#define ZOBJ_WEAPON                 8
#define ZOBJ_DOOR_IN                9
#define ZOBJ_DOOR_OUT               10
#define ZOBJ_BONUS_ITEM             11
#define ZOBJ_ITEM_LOCK              12
#define ZOBJ_MAP_TRAVEL             13

#endif
