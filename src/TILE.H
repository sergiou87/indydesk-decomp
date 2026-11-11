#ifndef TILE_H
#define TILE_H

#include <afx.h>
#include "GAMESIZE.H"

// 32x32 indexed tile: sub_162D6 constructor, sub_16332 destructor.
// The file puts flags before pixels; this in-memory class puts pixels first.
class Tile : public CObject {
public:
    Tile();
    ~Tile();

    unsigned char pixels[TILE_PIXEL_SIZE * TILE_PIXEL_SIZE];
    unsigned long flags;
#if _SPANISH
    int gender;
#endif
    CString name;
};

// Named entries in the DESKTOP.DAW tile table, not Windows resource IDs.
#define TILE_ID_MACHETE  0x1B6
#define TILE_ID_MAP      0x1BB
#define TILE_ID_WHIP         0x1C1
#define TILE_ID_LUGER    0x1C2
#define TILE_ID_SPEAR    0x1C6
#define TILE_ID_BOW      0x203
#define TILE_ID_BAMBOO_POLE  0x213
#define TILE_ID_CHICO        0x21C
#define TILE_ID_CONCHITA     0x21E
#define TILE_ID_LOLA         0x21F
#define TILE_ID_PLANK        0x285
#define TILE_ID_YERBA_BUENA  0x2B8
#define TILE_ID_AZTEC_SWORD  0x42A
#define TILE_ID_PADDLE       0x433
#define TILE_ID_FIRST_AID_KIT  0x43D
#define TILE_ID_TREE_BRANCH  0x43F
#define TILE_ID_BANANAS        0x46D

// Marcus interaction sprites.
#define TILE_ID_MARCUS_DESK   0x31A
#define TILE_ID_MARCUS_BRODY  0x317

// Overview graphics indexed by the document's MAP_ICON_* cache.
#define TILE_ID_MAP_PLAIN                   0x179
#define TILE_ID_MAP_TOWN                    0x177
#define TILE_ID_MAP_QUEST                   0x16B
#define TILE_ID_MAP_QUEST_DONE              0x16C
#define TILE_ID_MAP_GATEWAY                 0x16D
#define TILE_ID_MAP_GATEWAY_DONE            0x16E
#define TILE_ID_MAP_BLOCKADE_NORTH          0x16F
#define TILE_ID_MAP_BLOCKADE_SOUTH          0x173
#define TILE_ID_MAP_BLOCKADE_WEST           0x175
#define TILE_ID_MAP_BLOCKADE_EAST           0x171
#define TILE_ID_MAP_BLOCKADE_NORTH_DONE     0x170
#define TILE_ID_MAP_BLOCKADE_SOUTH_DONE     0x174
#define TILE_ID_MAP_BLOCKADE_WEST_DONE      0x176
#define TILE_ID_MAP_BLOCKADE_EAST_DONE      0x172
#define TILE_ID_MAP_GOAL_DONE               0x178
#define TILE_ID_MAP_PLAYER                  0x27F
#define TILE_ID_MAP_GOAL                    0x198
#define TILE_ID_MAP_HIDDEN                  0x472
#define TILE_ID_MAP_TRAVEL_TARGET           0x46B
#define TILE_ID_MAP_TRAVEL_POINT            0x473

// Low bits identify drawing/storage categories; draggable modifies objects.
#define TILE_FLAG_TRANSPARENT           0x0001
#define TILE_FLAG_FLOOR                 0x0002
#define TILE_FLAG_OBJECT                0x0004
#define TILE_FLAG_DRAGGABLE             0x0008
#define TILE_FLAG_ROOF                  0x0010
#define TILE_FLAG_MAP                   0x0020
#define TILE_FLAG_WEAPON                0x0040
#define TILE_FLAG_ITEM                  0x0080
#define TILE_FLAG_CHARACTER             0x0100

// High bits are category-dependent, not one shared set of properties.
// Ground cells with this bit are excluded by NPC movement.
#define TILE_FLAG_FLOOR_NO_NPC          0x00010000UL
#define TILE_FLAG_CHARACTER_PLAYER      0x00010000L
#define TILE_FLAG_CHARACTER_ENEMY       0x00020000L
#define TILE_FLAG_CHARACTER_NPC         0x00040000L

// Key-type items are retained after use, including the original tool exceptions.
#define TILE_FLAG_ITEM_KEY              0x00010000L
#define TILE_FLAG_ITEM_TOOL             0x00020000L
#define TILE_FLAG_ITEM_PART             0x00040000L
#define TILE_FLAG_ITEM_VALUABLE         0x00080000L
#define TILE_FLAG_ITEM_LOCATOR          0x00100000L
#define TILE_FLAG_ITEM_HARMFUL          0x00200000L
#define TILE_FLAG_ITEM_HEALING          0x00400000L

// Observed weapon families: Luger, Spear/Bow, Machete/Sword, and Whip.
#define TILE_FLAG_WEAPON_HANDGUN        0x00010000L
#define TILE_FLAG_WEAPON_PROJECTILE     0x00020000L
#define TILE_FLAG_WEAPON_BLADE          0x00040000L
#define TILE_FLAG_WEAPON_SPECIAL        0x00080000L

// Stored map attributes are independent of MAP_ICON_* cache-slot numbers.
#define TILE_FLAG_MAP_PLAIN             0x00010000UL
#define TILE_FLAG_MAP_TOWN              0x00020000UL
#define TILE_FLAG_MAP_QUEST             0x00040000UL
#define TILE_FLAG_MAP_QUEST_DONE        0x00080000UL
#define TILE_FLAG_MAP_GATEWAY           0x00100000UL
#define TILE_FLAG_MAP_GATEWAY_DONE      0x00200000UL
#define TILE_FLAG_MAP_BLOCKADE_NORTH    0x00400000UL
#define TILE_FLAG_MAP_BLOCKADE_SOUTH    0x00800000UL
#define TILE_FLAG_MAP_BLOCKADE_WEST     0x01000000UL
#define TILE_FLAG_MAP_BLOCKADE_EAST     0x02000000UL
#define TILE_FLAG_MAP_BLOCKADE_NORTH_DONE 0x04000000UL
#define TILE_FLAG_MAP_BLOCKADE_SOUTH_DONE 0x08000000UL
#define TILE_FLAG_MAP_BLOCKADE_WEST_DONE  0x10000000UL
#define TILE_FLAG_MAP_BLOCKADE_EAST_DONE  0x20000000UL
#define TILE_FLAG_MAP_GOAL              0x40000000UL
#define TILE_FLAG_MAP_PLAYER            0x80000000UL

// An any-bit pickup mask versus an exact full attribute word.
#define TILE_MASK_ITEM_OR_LOCATOR       0x00100080UL
#define TILE_FLAGS_LOCATOR_ITEM         0x00100081L

#endif
