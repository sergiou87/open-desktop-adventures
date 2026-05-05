// Application resource IDs and timer IDs recovered from their callers.
// Recovered names follow AppWizard conventions, not MFC's AFX_IDP_* meanings.
#ifndef RESOURCE_H
#define RESOURCE_H

// Scroll roles follow controller behavior, not the bitmap resource names.
#define IDC_CONVERSATION_CLOSE                   5001
#define IDC_CONVERSATION_UP                      5002
#define IDC_CONVERSATION_DOWN                    5003
#define IDC_CONVERSATION_TEXT                    5004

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
#define IDS_MSG_DATA_FILE_VERSION_ERROR          0xE003
#define IDS_MSG_INVALID_SAVED_WORLD              0xE008
#define IDS_MSG_CONFIRM_REPLAY_WORLD             0xE009
#define IDS_MSG_256_COLORS_REQUIRED              0xE00A
#define IDS_MSG_CONFIRM_QUIT                     0xE01B
#define IDS_MSG_NO_STORY_TO_REPLAY               0xE01C
#define IDS_MSG_NOT_ENOUGH_MEMORY                0xE01D
#define IDS_MSG_UNRECOVERABLE_ERROR              0xE01E

#define IDS_SAVE_WORLD_FILTER                   0xE006
#define IDS_LOAD_WORLD_FILTER                   0xE007
#define IDS_VICTORY_GREETING                    0xE00B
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

#define IDS_SCANNER_STORAGE_DEVICE              0xE020
#define IDS_SCANNER_X_WING                      0xE021
#define IDS_SCANNER_ENEMY                       0xE022
#define IDS_SCANNER_DOOR                        0xE023
#define IDS_SCANNER_PUSHABLE_OBJECT             0xE024
#define IDS_SCANNER_CHARACTER                   0xE025
#define IDS_SCANNER_YODA                        0xE026
#define IDS_SCANNER_HELP_WALKING                0xE027
#define IDS_SCANNER_HELP_FINDING_ITEMS          0xE028
#define IDS_SCANNER_HELP_USING_ITEMS            0xE029
#define IDS_SCANNER_HELP_JEDI_WEAPONS            0xE02A
#define IDS_SCANNER_HELP_HEALTH                 0xE02B
#define IDS_SCANNER_DARTH_VADER                  0xE02C
#define IDS_SCANNER_VICTORY                     0xE02D
#define IDS_SCANNER_DEFEAT                      0xE02E
#define IDS_SCANNER_EWOK                        0xE02F
#define IDS_SCANNER_JAWA                        0xE030
#define IDS_SCANNER_DROID                       0xE031
#define IDS_SAVE_DIRECTORY                     0xE032
#define IDS_SCANNER_LUKE                        0xE033
#define IDS_SCANNER_TELEPORT_ACTIVE             0xE034
#define IDS_SCANNER_TELEPORT_INACTIVE           0xE035
#define IDS_SCANNER_MEDICAL_DROID               0xE036
#define IDS_SCANNER_WEAPON                      0xE038

#endif
