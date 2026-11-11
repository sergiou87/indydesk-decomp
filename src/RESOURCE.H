// Application/UI IDs and view-only game-data IDs recovered from their callers.
// Recovered names follow AppWizard conventions, not MFC's AFX_IDP_* meanings.
#ifndef RESOURCE_H
#define RESOURCE_H

#define IDC_INVENTORY_SCROLL                     101
#define IDC_GOTO_ZONE                            117

#define ID_WINDOW_HIDEME                0x8001  // "&Hide Me!"
#define ID_OPTIONS_PAUSE                0x8002  // "&Pause"
#define ID_OPTIONS_DIFFICULTY           0x8005  // "&Combat Difficulty..."
#define ID_OPTIONS_SPEED                0x800C  // "&Game Speed..."
#define ID_OPTIONS_WORLDSIZE            0x800D  // "&World Control..."

// Embedded WAVE resource, not a playSound audio-table index.
#define IDR_WAVE_BANANA_EASTER_EGG       102

// View-only DESKTOP.DAW zone index, not a Windows resource ID.
#define ZONE_ID_BANANA_EASTER_EGG        113

#define IDT_GAME_UPDATE                         0x1D1D
// Also accepted by OnTimer; no timer creation site has been recovered.
#define IDT_GAME_UPDATE_ALT                     0xABCD
#define IDT_SPEECH_SCROLL                       1

// Message-box text is stored in the same string table as other text.
#define IDS_MSG_CONFIRM_LOAD_WORLD              3
#define IDS_MSG_MIDI_PLAYBACK_DISABLED           4
#define IDS_MSG_DATA_FILE_OPEN_ERROR             5
#define IDS_MSG_DATA_FILE_SHARING_VIOLATION      6
#define IDS_MSG_DISK_FULL_OR_WRITE_PROTECTED     7
#define IDS_MSG_FILE_OPEN_ERROR                  8
#define IDS_MSG_FILE_CREATE_ERROR                9
#define IDS_MSG_CONFIRM_NEW_WORLD                0xE001
#define IDS_MSG_DATA_FILE_OPEN_ERROR_SHORT       0xE002
#define IDS_MSG_DATA_FILE_VERSION_ERROR          0xE003
#define IDS_MSG_INVALID_SAVED_WORLD              0xE008
#define IDS_MSG_CONFIRM_REPLAY_WORLD             0xE009
#define IDS_MSG_256_COLORS_REQUIRED              0xE00A
#define IDS_MSG_CONFIRM_QUIT                     0xE01B
#define IDS_MSG_NO_STORY_TO_REPLAY               0xE01C
#define IDS_MSG_NOT_ENOUGH_MEMORY                0xE01D
#define IDS_MSG_UNRECOVERABLE_ERROR              0xE01E

#define IDS_STATUS_LOADING_GAME_DATA            0xE004
#define IDS_STATUS_BUILDING_WORLD               0xE005
#define IDS_SAVE_WORLD_FILTER                   0xE006
#define IDS_LOAD_WORLD_FILTER                   0xE007
#define IDS_VICTORY_GREETING                    0xE00B
#define IDS_VICTORY_RETURN_MARCUS               0xE00C
#define IDS_HINT_SOLVED                         0xE00D
#define IDS_HINT_REQUIRES                       0xE00E
#define IDS_HINT_FIND                           0xE00F
#define IDS_HINT_REWARD_MAP                     0xE010
#define IDS_HINT_REWARD_ITEM                    0xE011
#define IDS_HINT_REWARD_WEAPON                  0xE012
#define IDS_TOWN_NAME                           0xE013
#define IDS_VICTORY_STATUS                      0xE014
#define IDS_HINT_UNKNOWN                        0xE015
#define IDS_HINT_REQUIRED_TOOL                  0xE016
#define IDS_HINT_REQUIRED_PART                  0xE017
#define IDS_HINT_REQUIRED_VALUABLE               0xE018
#define IDS_HINT_REQUIRED_KEY                   0xE019
#define IDS_HINT_OPEN                           0xE01A

#endif
