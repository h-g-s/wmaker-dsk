#include "winoverview.c"

#undef NDEBUG
#include <assert.h>
#include <stdio.h>

Display *dpy;
struct WPreferences wPreferences;
struct wmaker_global_variables w_global;
WShortKey wKeyBindings[WKBD_LAST];

static KeySym test_keysym;
static unsigned int lookup_state;
static XEvent events[8];
static int event_count, event_index;
static WWindow *test_window;
static int close_requests;

int XLookupString(XKeyEvent *event, char *buffer, int length, KeySym *symbol, XComposeStatus *status)
{
	lookup_state = event->state;
	*symbol = test_keysym;
	return 0;
}

int XClearArea(Display *display, Window window, int x, int y, unsigned int width,
	       unsigned int height, Bool exposures) { return 1; }
int XSetForeground(Display *display, GC gc, unsigned long foreground) { return 1; }
int XDrawRectangle(Display *display, Drawable drawable, GC gc, int x, int y,
		   unsigned int width, unsigned int height) { return 1; }

void WMNextEvent(Display *display, XEvent *event)
{
	assert(event_index < event_count);
	*event = events[event_index++];
}

/* These window-management paths are not used by the navigation tests. */
WApplication *wApplicationOf(Window window) { assert(0); return NULL; }
WScreen *wScreenForRootWindow(Window window) { assert(0); return NULL; }
WWindow *wWindowFor(Window window)
{
	return test_window && test_window->client_win == window ? test_window : NULL;
}
void wClientSendProtocol(WWindow *wwin, Atom protocol, Time time)
{
	assert(wwin == test_window && protocol == w_global.atom.wm.delete_window);
	close_requests++;
}
int wGetHeadForPointerLocation(WScreen *scr) { assert(0); return 0; }
int wGetHeadForWindow(WWindow *wwin) { assert(0); return 0; }
WMRect wGetRectForHead(WScreen *scr, int head) { assert(0); return (WMRect){ { 0, 0 }, { 0, 0 } }; }
WMArray *wSwitchPanelWindowList(WScreen *scr, Bool class_only) { assert(0); return NULL; }
char *ShrinkString(WMFont *font, const char *string, int width) { assert(0); return NULL; }
void wMakeWindowVisible(WWindow *wwin) { assert(0); }
void wSetFocusTo(WScreen *scr, WWindow *wwin) { assert(0); }
void wRaiseFrame(WCoreWindow *frame) { assert(0); }
void CommitStacking(WScreen *scr) { assert(0); }
void wWinPreviewActivate(WWindow *wwin) { assert(0); }
void wWinPreviewHide(void) { assert(0); }
int wFrameWindowTitlebarHeight(WFrameWindow *fwin) { assert(0); return 0; }
WMRect wFrameWindowPreviewCloseRect(int width, int height)
{ return (WMRect){ { width - height, 0 }, { height, height } }; }
Bool wFrameWindowPaintPreviewTitlebar(WFrameWindow *fwin, Drawable dest, int x, int y,
				     int width, int height, const char *title, Bool close)
{ assert(0); return False; }
Bool wSnapshotUsesComposite(void) { assert(0); return False; }
Bool wSnapshotCanGrab(WWindow *wwin, Window ignore) { assert(0); return False; }
Bool wSnapshotRenderScaled(WWindow *wwin, Drawable dest, int x, int y, int w, int h)
{ assert(0); return False; }
RImage *wSnapshotGrabWindow(WWindow *wwin, Bool raise) { assert(0); return NULL; }
RImage *wSnapshotScale(RImage *img, int w, int h) { assert(0); return NULL; }
RImage *wSnapshotScaleToFit(RImage *img, int w, int h) { assert(0); return NULL; }
void wSnapshotStore(WWindow *wwin, RImage *full) { assert(0); }
void wSnapshotUpdate(WWindow *wwin, Bool raise) { assert(0); }
void wSnapshotDraw(WScreen *scr, Drawable dest, RImage *img, int x, int y) { assert(0); }

static void setupGrid(void)
{
	static WScreen screen;
	static OverviewHead heads[4];
	int i;

	memset(&ov, 0, sizeof(ov));
	memset(heads, 0, sizeof(heads));
	memset(wKeyBindings, 0, sizeof(wKeyBindings));
	ov.scr = &screen;
	ov.count = 6;
	ov.rect = (WMRect){ { 0, 0 }, { 1200, 800 } };
	ov.heads = heads;
	ov.head_count = 1;
	ov.heads[0].rect = ov.rect;
	ov.title_height = 22;
	for (i = 0; i < MAX_ENTRIES; i++)
		ov.entries[i].bar_h = 22;
	for (i = 0; i < ov.count; i++) {
		ov.entries[i].nat_w = 640;
		/* Different rounding puts centers in the same row one pixel apart. */
		ov.entries[i].nat_h = i % 2 ? 479 : 480;
		ov.entries[i].client_win = i + 1;
	}
	layoutEntries();
	assert(ov.heads[0].columns == 3);
}

static void testGridNavigation(void)
{
	int i;

	setupGrid();
	for (i = 0; i < ov.count; i++) {
		assert(neighbour(i, -1, 0) == (i + ov.count - 1) % ov.count);
		assert(neighbour(i, 1, 0) == (i + 1) % ov.count);
		assert(neighbour(i, 0, -1) == (i < 3 ? i : i - 3));
		assert(neighbour(i, 0, 1) == (i < 3 ? i + 3 : i));
		assert(neighbour(neighbour(i, 1, 0), -1, 0) == i);
		if (i < 3)
			assert(neighbour(neighbour(i, 0, 1), 0, -1) == i);
	}

	/* A short centered last row uses the nearest column in the next row. */
	ov.count = 5;
	layoutEntries();
	assert(ov.heads[0].columns == 3);
	assert(neighbour(0, 0, 1) == 3);
	assert(neighbour(2, 0, 1) == 4);
	assert(neighbour(4, 0, -1) == 1);
	assert(neighbour(4, 0, 1) == 4);

	ov.count = 1;
	layoutEntries();
	assert(neighbour(0, -1, 0) == 0);
	assert(neighbour(0, 1, 0) == 0);
	assert(neighbour(0, 0, -1) == 0);
	assert(neighbour(0, 0, 1) == 0);
}

static void press(KeySym symbol, unsigned int state)
{
	XEvent event = { 0 };

	event.xkey.type = KeyPress;
	event.xkey.keycode = 10;
	event.xkey.state = state;
	test_keysym = symbol;
	if (ov.cycling)
		handleCycleKey(&event);
	else
		handleKey(&event);
}

static void testKeyboardNavigation(Bool cycling)
{
	unsigned int held = cycling ? Mod1Mask : 0;

	setupGrid();
	ov.cycling = cycling;
	ov.hold_mask = held;
	w_global.shortcut.modifiers_mask = ~LockMask;
	press(XK_Down, held);
	assert(ov.selected == 3 && !ov.done);
	assert(lookup_state == 0);
	press(XK_Up, held);
	assert(ov.selected == 0 && !ov.done);
	press(XK_Right, held);
	assert(ov.selected == 1);
	press(XK_Left, held);
	assert(ov.selected == 0);
	press(XK_KP_Down, held | LockMask);
	assert(ov.selected == 3);
	press(XK_KP_Up, held);
	assert(ov.selected == 0);
	press(XK_KP_Right, held);
	press(XK_KP_Left, held);
	assert(ov.selected == 0);
	press(XK_Tab, held | ShiftMask);
	assert(ov.selected == 5 && lookup_state == ShiftMask);
	press(XK_Escape, held);
	assert(ov.done && ov.chosen == None);

	setupGrid();
	ov.cycling = cycling;
	ov.hold_mask = held;
	press(XK_Down, held);
	press(XK_Return, held);
	assert(ov.done && ov.chosen == ov.entries[3].client_win);
}

static void testCycleRelease(void)
{
	KeyCode modifiers[8] = { 0, 0, 0, 64, 0, 0, 0, 0 };
	XModifierKeymap modmap = { 1, modifiers };

	setupGrid();
	ov.cycling = True;
	ov.hold_mask = Mod1Mask;
	ov.modmap = &modmap;
	press(XK_Down, Mod1Mask);
	assert(ov.selected == 3);

	memset(events, 0, sizeof(events));
	events[0].xkey.type = KeyRelease;
	events[0].xkey.keycode = 10; /* releasing an arrow must not select */
	events[1].xkey.type = KeyRelease;
	events[1].xkey.keycode = 64;
	event_count = 2;
	event_index = 0;
	eventLoop();
	assert(event_index == 2);
	assert(ov.chosen == ov.entries[3].client_win);
	ov.modmap = NULL;
}

static void testCycleBindings(void)
{
	XEvent event = { 0 };

	setupGrid();
	ov.cycling = True;
	ov.hold_mask = Mod1Mask;
	wKeyBindings[WKBD_FOCUSNEXT].keycode = 23;
	wKeyBindings[WKBD_FOCUSNEXT].modifier = Mod1Mask;
	wKeyBindings[WKBD_FOCUSPREV].keycode = 23;
	wKeyBindings[WKBD_FOCUSPREV].modifier = Mod1Mask | ShiftMask;

	press(XK_Down, Mod1Mask);
	assert(ov.selected == 3);
	event.xkey.keycode = 23;
	event.xkey.state = Mod1Mask;
	handleCycleKey(&event);
	assert(ov.selected == 4);
	event.xkey.state |= ShiftMask;
	handleCycleKey(&event);
	assert(ov.selected == 3);
	press(XK_Up, Mod1Mask | ShiftMask);
	assert(ov.selected == 0 && lookup_state == ShiftMask);
}

static void setupMultiGrid(void)
{
	int i;

	setupGrid();
	ov.count = 12;
	ov.head_count = 2;
	ov.rect.size.width = 2400;
	ov.heads[1].rect = (WMRect){ { 1200, 0 }, { 1200, 800 } };
	for (i = 0; i < ov.count; i++) {
		ov.entries[i].nat_w = 640;
		ov.entries[i].nat_h = i % 3 ? 479 : 480;
		ov.entries[i].client_win = i + 1;
		ov.entries[i].head = i % 2;
	}
	layoutEntries();
	assert(ov.heads[0].columns == 3 && ov.heads[1].columns == 3);
}

static void testMonitorGrids(void)
{
	int i;

	setupMultiGrid();
	for (i = 0; i < ov.count; i++) {
		OverviewEntry *e = &ov.entries[i];
		OverviewHead *head = &ov.heads[e->head];

		assert(e->client_win == i + 1);
		assert(head->entries[e->slot] == i);
		assert(e->x >= head->rect.pos.x && e->y >= head->rect.pos.y + ov.title_height);
		assert(e->x + e->w <= head->rect.pos.x + head->rect.size.width);
		assert(e->y + e->h <= head->rect.pos.y + head->rect.size.height);
		assert(entryAt(e->x + e->w / 2, e->y + e->h / 2) == i);
	}
	assert(neighbour(0, 1, 0) == 2);
	assert(neighbour(0, 0, 1) == 6);
	assert(neighbour(6, 0, -1) == 0);
	assert(neighbour(4, 1, 0) == 1);
	assert(neighbour(1, -1, 0) == 4);
	assert(neighbour(10, 1, 0) == 7);
	assert(neighbour(7, -1, 0) == 10);
	assert(neighbour(0, -1, 0) == 10);
	assert(neighbour(11, 1, 0) == 1);
	assert(neighbour(0, 0, -1) == 0);

	ov.count = 10;
	layoutEntries();
	assert(neighbour(8, 1, 0) == 7);
	assert(neighbour(7, -1, 0) == 8);

	setupMultiGrid();
	ov.heads[1].rect.pos = wmkpoint(0, 800);
	layoutEntries();
	assert(neighbour(6, 0, 1) == 1);
	assert(neighbour(1, 0, -1) == 6);
	assert(neighbour(8, 0, 1) == 3);
	assert(neighbour(3, 0, -1) == 8);
}

static void testEmptyAndOffsetMonitors(void)
{
	int i;

	setupMultiGrid();
	ov.head_count = 4;
	ov.heads[2].rect = (WMRect){ { 2400, 100 }, { 1000, 900 } };
	ov.heads[3].rect = (WMRect){ { 200, 1000 }, { 1200, 800 } };
	ov.count = 18;
	for (i = 0; i < ov.count; i++) {
		ov.entries[i].head = i < 6 ? 0 : (i < 12 ? 2 : 3);
		ov.entries[i].nat_w = 640;
		ov.entries[i].nat_h = 480;
	}
	layoutEntries();
	assert(ov.heads[1].count == 0);
	assert(neighbourHead(0, 1, 0) == 2);
	assert(neighbourHead(2, -1, 0) == 0);
	assert(neighbourHead(0, 0, 1) == 3);
	assert(neighbourHead(0, 0, -1) == -1);
	assert(ov.entries[neighbour(5, 1, 0)].head == 2);
	assert(ov.entries[neighbour(6, -1, 0)].head == 0);
}

static void testCrowdedMonitor(void)
{
	int i, j;

	setupMultiGrid();
	ov.heads[1].rect.size.height = 600;
	ov.count = 18;
	for (i = 0; i < ov.count; i++) {
		ov.entries[i].head = i % 2;
		ov.entries[i].nat_w = 640;
		ov.entries[i].nat_h = 480;
	}
	layoutEntries();
	assert(ov.heads[1].columns > 1);
	for (i = 0; i < ov.count; i++) {
		OverviewEntry *e = &ov.entries[i];
		WMRect rect = ov.heads[e->head].rect;

		assert(e->x >= rect.pos.x && e->y - ov.title_height >= rect.pos.y);
		assert(e->x + e->w <= rect.pos.x + rect.size.width);
		assert(e->y + e->h <= rect.pos.y + rect.size.height);
	}

	setupGrid();
	ov.heads[0].rect.size = (WMSize){ 800, 600 };
	ov.count = MAX_ENTRIES;
	for (i = 0; i < ov.count; i++) {
		ov.entries[i].nat_w = 640;
		ov.entries[i].nat_h = 480;
		ov.entries[i].bar_h = 50;
	}
	layoutEntries();
	for (i = 0; i < ov.count; i++) {
		OverviewEntry *e = &ov.entries[i];

		assert(e->bar_x >= 0 && e->y - e->bar_h >= 0);
		assert(e->bar_x + e->bar_w <= 800 && e->y + e->h <= 600);
		assert(e->bar_w > e->bar_h);
		for (j = 0; j < i; j++) {
			OverviewEntry *other = &ov.entries[j];

			assert(e->bar_x >= other->bar_x + other->bar_w
			       || other->bar_x >= e->bar_x + e->bar_w
			       || e->y - e->bar_h >= other->y + other->h
			       || other->y - other->bar_h >= e->y + e->h);
		}
	}
}

static void testMultiMonitorKeys(Bool cycling)
{
	unsigned int held = cycling ? Mod1Mask : 0;

	setupMultiGrid();
	ov.cycling = cycling;
	ov.hold_mask = held;
	ov.selected = 4;
	press(XK_Right, held);
	assert(ov.selected == 1);
	press(XK_Left, held);
	assert(ov.selected == 4);
	press(XK_Down, held);
	assert(ov.selected == 10);
	press(XK_Right, held);
	assert(ov.selected == 7);
	press(XK_Tab, held);
	assert(ov.selected == 8);
	press(XK_Return, held);
	assert(ov.chosen == ov.entries[8].client_win);
}

static void testCloseAndRemoval(void)
{
	WWindow windows[6] = { { 0 } };
	int i, x, y;

	setupGrid();
	ov.win = 123;
	for (i = 0; i < ov.count; i++) {
		windows[i].client_win = i + 1;
		windows[i].protocols.DELETE_WINDOW = 1;
		ov.entries[i].wwin = &windows[i];
		ov.entries[i].closable = True;
	}
	ov.entries[0].nat_w = 1;
	layoutEntries();
	assert(ov.entries[0].bar_w > ov.entries[0].w);
	assert(entryAt(ov.entries[0].bar_x + 1, ov.entries[0].y - 1) == 0);
	x = ov.entries[1].close_rect.pos.x + 2;
	y = ov.entries[1].close_rect.pos.y + 2;
	assert(closeAt(&ov.entries[1], x, y));
	assert(!closeAt(&ov.entries[0], x, y));
	ov.entries[1].closable = False;
	assert(!closeAt(&ov.entries[1], x, y));
	ov.entries[1].closable = True;
	test_window = &windows[1];
	close_requests = 0;
	memset(events, 0, sizeof(events));
	events[0].xbutton = (XButtonEvent){ .type = ButtonPress, .window = ov.win,
		.button = Button1, .x = x, .y = y };
	events[1].xbutton = (XButtonEvent){ .type = ButtonRelease, .window = ov.win,
		.button = Button1, .x = x, .y = y, .time = 1234 };
	events[2].xkey = (XKeyEvent){ .type = KeyPress, .window = ov.win };
	test_keysym = XK_Escape;
	event_count = 3;
	event_index = 0;
	eventLoop();
	assert(close_requests == 1 && ov.chosen == None);

	ov.selected = 4;
	ov.pressed = 3;
	wWindowOverviewForgetWindow(&windows[1]);
	assert(ov.count == 5 && ov.selected == 3 && ov.pressed == -1 && ov.dirty);
	assert(ov.entries[1].client_win == 3);
	layoutEntries();
	assert(ov.heads[0].count == 5);
	wWindowOverviewForgetWindow(&windows[4]);
	assert(ov.count == 4 && ov.selected == 3 && ov.entries[3].client_win == 6);
	test_window = NULL;
	ov.win = None;
}

int main(void)
{
	testGridNavigation();
	testKeyboardNavigation(False);
	testKeyboardNavigation(True);
	testCycleRelease();
	testCycleBindings();
	testMonitorGrids();
	testEmptyAndOffsetMonitors();
	testCrowdedMonitor();
	testMultiMonitorKeys(False);
	testMultiMonitorKeys(True);
	testCloseAndRemoval();
	puts("Window overview navigation tests passed");
	return 0;
}
