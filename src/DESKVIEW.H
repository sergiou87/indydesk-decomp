#ifndef DESKVIEW_H
#define DESKVIEW_H

#include <afxwin.h>

// Cursor-handle array slots, not the IDC_* resource identifiers.
#define CURSOR_MOVE_WEST       0
#define CURSOR_MOVE_EAST       1
#define CURSOR_ARROW           2
#define CURSOR_MOVE_NORTHWEST  3
#define CURSOR_MOVE_SOUTHWEST  4
#define CURSOR_MOVE_NORTH      5
#define CURSOR_MOVE_NORTHEAST  6
#define CURSOR_MOVE_SOUTHEAST  7
#define CURSOR_MOVE_SOUTH      8
#define CURSOR_MOVE_NEUTRAL    9
#define CURSOR_PICKUP         10
#define CURSOR_COUNT          11

// Visible rows, not a limit on the number of carried items.
#define INVENTORY_VISIBLE_ITEMS  7

struct ViewMessageTables;

// AppWizard view: input, game ticks, rendering and audio for one document.
// Resource/zone pointers are borrowed; drawing and drag buffers are owned.
// Numbered members retain names whose original purpose is not established.
class CDeskcppDoc;
class CSpeechDlg;
class Zone;
class ZoneHotspot;
class Tile;
class GameBitmapSurface;

#pragma pack(1)

class CDeskcppView : public CView {
protected: // create from serialization only
    CDeskcppView();
    DECLARE_DYNCREATE(CDeskcppView)

// Attributes (names provisional)
public:
    static ViewMessageTables BASED_CODE sharedMessageTables;
    CDeskcppDoc* GetDocument();
    class CDeskScrollBar* m_pScrollBar;
    CDeskcppDoc* m_pState;
    CSpeechDlg* m_pSpeechDlg;
    int m_bBusy;
    int theme;              // Deferred theme music has started.
    int curOn;               // Custom cursor enabled while the view is active.
    int m_nInitialUpdateCount;
    int mciMk;              // MIDILoad profile marker has been checked.
    int sMode;               // Document mode saved across pause/resume.
    UINT m_nTimer;
    int steer;               // Mouse-driven movement/capture, not mere containment.
    int invDn;               // Inventory mouse-press latch.
    int objDn;               // Pending pickup mouse-press latch.
    int keyDn;              // Pending direction-key event.
    int kbCtl;              // Continuous keyboard control of movement.
    int enter;
    int m_nMoveKey;
    int noEvt;
    int blink;
    CPoint m_mouse;
    int palCt;
    int exits;
    char* pBack;             // Saved display-format pixels behind the drag image.
    char* pScrn;             // Display-format screen-capture scratch buffer.
    int ticks;              // Entity-update tick count.
    int m_nGameSpeed;
    int unused;             // Initialization-only leftover in the recovered release.
    int inMov;              // Movement is being processed.
    int mapGo;              // Overview allows travel, rather than display only.
    HANDLE m_hWaveMix;
    HCURSOR m_hCursors[CURSOR_COUNT];
    int aMark;              // Set on attack start; no recovered consumer.
    int atkDx;
    int atkDy;
    int aStep;               // Current actor action phase.
    int itemX;
    int itemY;
    int pickupTileId;        // Tile-table index of the pending pickup.
    ZoneHotspot* pickupHotspot;             // Optional borrowed hotspot for a pending pickup.
    int nZone;              // Pending room-entry destination.
    int nStep;              // Mode-local sequence/blink/delay counter.
    int shift;
    int keySt;              // Reset-only input scratch word; original purpose unknown.
    int walkF;
    int moveX;
    int moveY;
    int mapOn;
    Zone* pZone;             // Borrowed active zone saved while the map is open.
    GameBitmapSurface* pIcon; // Owned 32x32 inventory/drag bitmap.
    Tile* pDrag;             // Borrowed dragged tile.
    int iDrag;               // Absolute dragged inventory index; -1 means none.
    int bDrag;               // Inventory drag in progress.
    int m_nDragX;            // Previous client coordinates for background restore.
    int m_nDragY;
    int unusedInit;         // Only cleared by initial update; retain the original slot.

// Overrides
public:
    virtual void OnDraw(CDC* pDC);  // overridden to draw this view
    virtual void OnInitialUpdate();
    virtual ~CDeskcppView();
protected:
    virtual void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);
    virtual void OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactiveView);

// Operations
public:
    void playSound(int soundId);
    void redrawCell(int x, int y);
    void redrawRectangle(int left, int top, int right, int bottom);
    void redrawSquare();
    void runSequence(int first, int second);
    void present(CDC* pDC);
    // This helper's argument order is y, x; do not exchange it at callers.
    void drawTile(int y, int x, int layer, Tile* resource);
    void drawCell(int x, int y, int layer);
    void performActorAction(int mode);
    void initializeEntityTiles();
    int findEntityId(int x, int y);
    void updateEntities();
    int objectAt(int dx, int dy, int x, int y);
    int useExit(ZoneHotspot *object);
    void usePortal(ZoneHotspot *hotspot);
    void enableZoneHotspots();
    int tryExit();
    void processCellObjects();
    void drawInformation(CDC* pDC);
    void interactAt(int x, int y, int dx, int dy);
    void dropItem(int x, int y, Tile * item);
    void animateTransition();
    void initializeAudio();
    void prepareDragImage(int restoreOnly);
    void playMusic();
    void stopMusic();
    void pickUpObjectAt(int dx, int dy, int x, int y);
    void redrawActorCell();
    void moveActor(int dx, int dy);
    void refreshActorFrame();
    void cyclePalette();
    void confirmQuit();
    void drawMapStatus(CDC* pDC);
    int showInteraction(const CString& text, int x, int y, int mode);
    void drawStatusBorder(CDC* pDC);
    void adjustStatus(int amount);
    void drawStatus(CDC* pDC);
    void attackTiles(int x, int y, int dx, int dy, int mode);
    void drawWeapon(CDC* pDC);
    void activateTile(Tile *tile);
    void removeInventoryItem(Tile * item);

// Generated message map functions
public:
    //{{AFX_MSG(CDeskcppView)
    afx_msg void OnWindowHideme();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnTimer(UINT nIDEvent);
    afx_msg void OnDestroy();
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnAppExit();
    afx_msg void OnOptionsDifficulty();
    afx_msg void OnOptionsPause();
    afx_msg void OnUpdateOptionsPause(CCmdUI* pCmdUI);
    afx_msg void OnOptionsSpeed();
    afx_msg void OnUpdateOptionsSpeed(CCmdUI* pCmdUI);
    afx_msg void OnOptionsWorldSize();
    afx_msg void OnUpdateOptionsWorldSize(CCmdUI* pCmdUI);
    afx_msg void OnUpdateOptionsDifficulty(CCmdUI* pCmdUI);
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

#pragma pack()

#ifndef _DEBUG  // debug version in DESKVIEW.CPP
inline CDeskcppDoc* CDeskcppView::GetDocument()
   { return (CDeskcppDoc*)m_pDocument; }
#endif

// Game tick counter of the view (deskcvw.cpp).
#if !_SPANISH
extern DWORD viewTicks;
#endif

#define SOUND_ID_ITEM_USE        0
#define SOUND_ID_PUSH            1
#define SOUND_ID_ITEM_PICKUP     3
#define SOUND_ID_PLAYER_HURT     4
#define SOUND_ID_NO_GO           8
#define SOUND_ID_ENTITY_HIT      19

// The extra WaveMix slot is not its playSound ID.
#define SOUND_SLOT_ENTITY_HIT    14

#define MUSIC_ID_FLOURISH        14
#define MUSIC_ID_THEME           15
#define MUSIC_ID_DEFEAT          16
#define MUSIC_ID_VICTORY         17
#define MUSIC_ID_EERIE           18

#include "GAMESIZE.H"

#endif
