#include "WPrefs.h"

#undef NDEBUG
#include <assert.h>

#include "Preferences.c"
#include "Icons.c"

static WMPropList *domain;

char *GetStringForKey(const char *key)
{
	WMPropList *name = WMCreatePLString(key);
	WMPropList *value = WMGetFromPLDictionary(domain, name);

	WMReleasePropList(name);
	return value ? WMGetFromPLString(value) : NULL;
}

void SetStringForKey(const char *value, const char *key)
{
	WMPropList *name = WMCreatePLString(key);
	WMPropList *text = WMCreatePLString(value);

	WMPutInPLDictionary(domain, name, text);
	WMReleasePropList(name);
	WMReleasePropList(text);
}

int GetIntegerForKey(const char *key)
{
	char *value = GetStringForKey(key);

	return value ? atoi(value) : 0;
}

void SetIntegerForKey(int value, const char *key)
{
	char text[32];

	sprintf(text, "%d", value);
	SetStringForKey(text, key);
}

Bool GetBoolForKey(const char *key)
{
	char *value = GetStringForKey(key);

	return value && strcmp(value, "YES") == 0;
}

void SetBoolForKey(Bool value, const char *key)
{
	SetStringForKey(value ? "YES" : "NO", key);
}

void AddSection(Panel *panel, const char *iconFile)
{
	(void)panel;
	(void)iconFile;
}

char *LocateImage(const char *name)
{
	(void)name;
	return NULL;
}

static void checkBounds(WMView *view)
{
	for (WMView *child = view->childrenList; child; child = child->nextSister) {
		assert(child->pos.x >= 0 && child->pos.y >= 0);
		assert(child->pos.x + child->size.width <= view->size.width);
		assert(child->pos.y + child->size.height <= view->size.height);
		checkBounds(child);
	}
}

static void testPanel(WMScreen *screen)
{
	int sizes[] = { 11, 24, 32 };
	WMSize previous = { 0, 0 };

	for (int i = 0; i < 3; i++) {
		WMFont *font = WMSystemFontOfSize(screen, sizes[i]);
		WMWindow *window;
		_Panel *panel;
		WMSize size;

		domain = WMCreatePLDictionary(NULL, NULL);
		WMSetWidgetDefaultFont(screen, font);
		WMReleaseFont(font);
		SetStringForKey("trh", "IconPosition");
		SetStringForKey("flip", "IconificationStyle");
		SetIntegerForKey(96, "IconSize");
		SetBoolForKey(True, "MiniwindowPreviewBalloons");
		SetIntegerForKey(137, "MiniPreviewSize");
		SetStringForKey("line", "ResizeDisplay");
		SetStringForKey("floating", "MoveDisplay");
		SetStringForKey("LeftRight", "WorkspaceBorder");
		SetIntegerForKey(4, "WorkspaceBorderSize");
		SetBoolForKey(True, "WindowTitleBalloons");
		SetBoolForKey(True, "AppIconBalloons");
		SetBoolForKey(True, "DoNotMakeAppIconsBounce");
		SetBoolForKey(False, "BounceAppIconsWhenUrgent");
		SetBoolForKey(True, "RaiseAppIconsWhenBouncing");
		window = WMCreateWindow(screen, "iconsTest");
		WMRealizeWidget(window);
		panel = (_Panel *)InitIcons(window);
		assert(panel->common.callbacks.automaticLayout);
		createPanel((Panel *)panel);
		size = WMGetBoxMinimumSize(panel->common.box);
		assert(size.width > previous.width && size.height > previous.height);
		previous = size;
		WMResizeWidget(window, size.width + 4, size.height + 4);
		checkBounds(WMWidgetView(panel->common.box));
		assert(panel->position.position == 3);
		assert(WMGetPopUpButtonSelectedItem(panel->sizeP) == 9);
		assert(WMGetPopUpButtonSelectedItem(panel->animP) == 2);
		assert(WMGetSliderValue(panel->minipreview.slider) == ICON_PREVIEW_DEFAULT_SIZE);
		assert(WMGetPopUpButtonSelectedItem(panel->misc->sizeP) == 3);
		assert(WMGetPopUpButtonSelectedItem(panel->misc->posiP) == 2);
		assert(WMGetSliderValue(panel->misc->borderS) == 4);
		assert(WMGetButtonSelected(panel->misc->lrB));
		assert(!WMGetButtonSelected(panel->misc->tbB));
		assert(WMGetButtonSelected(panel->misc->ballB[0]));
		assert(!WMGetButtonSelected(panel->misc->ballB[1]));
		assert(WMGetButtonSelected(panel->misc->ballB[2]));
		assert(WMGetButtonSelected(panel->misc->bounceB[0]));
		assert(!WMGetButtonSelected(panel->misc->bounceB[1]));
		assert(WMGetButtonSelected(panel->misc->bounceB[2]));
		for (int j = 0; j < wlengthof(balloon_choices); j++) {
			WMSize preferred = WMGetButtonPreferredSize(panel->misc->ballB[j]);

			assert(WMWidgetWidth(panel->misc->ballB[j]) >= preferred.width);
			assert(WMWidgetHeight(panel->misc->ballB[j]) >= preferred.height);
		}
		assert(WMWidgetWidth(panel->misc->sizeP) >= WMGetPopUpButtonPreferredSize(panel->misc->sizeP).width);
		assert(WMWidgetWidth(panel->misc->posiP) >= WMGetPopUpButtonPreferredSize(panel->misc->posiP).width);
		SetIntegerForKey(137, "IconPreviewSize");
		showData(panel);
		assert(WMGetSliderValue(panel->minipreview.slider) == 137);
		for (int j = 0; j < 8; j++) {
			WMPerformButtonClick(panel->position.buttons[j]);
			storeData(panel);
			assert(strcmp(GetStringForKey("IconPosition"), icon_position_dbvalue[j]) == 0);
			checkBounds(WMWidgetView(panel->position.box));
		}
		assert(GetIntegerForKey("IconPreviewSize") == 136);
		assert(strcmp(GetStringForKey("ResizeDisplay"), "line") == 0);
		assert(strcmp(GetStringForKey("MoveDisplay"), "floating") == 0);
		assert(strcmp(GetStringForKey("WorkspaceBorder"), "LeftRight") == 0);
		assert(GetIntegerForKey("WorkspaceBorderSize") == 4);
		assert(GetBoolForKey("WindowTitleBalloons") && GetBoolForKey("AppIconBalloons"));
		assert(!GetBoolForKey("BounceAppIconsWhenUrgent"));
		for (int j = 0; j < wlengthof(icon_animation); j++) {
			WMSetPopUpButtonSelectedItem(panel->animP, j);
			assert(panel->common.callbacks.updateDomain);
			panel->common.callbacks.updateDomain((Panel *)panel);
			assert(strcmp(GetStringForKey("IconificationStyle"), icon_animation[j].db_value) == 0);
		}
		WMSetSliderValue(panel->minipreview.slider, minipreview_minimum_size);
		minipreview_slider_changed(NULL, panel);
		storeData(panel);
		assert(GetIntegerForKey("IconPreviewSize") == 0);
		showData(panel);
		assert(WMGetSliderValue(panel->minipreview.slider) == minipreview_minimum_size);
		WMSetSliderValue(panel->minipreview.slider, 512);
		minipreview_slider_changed(NULL, panel);
		storeData(panel);
		assert(GetIntegerForKey("IconPreviewSize") == 512);
		WMSetPopUpButtonSelectedItem(panel->sizeP, 29);
		WMPerformButtonClick(panel->arrB);
		WMPerformButtonClick(panel->omnB);
		WMPerformButtonClick(panel->sclB);
		WMPerformButtonClick(panel->marginB);
		storeData(panel);
		assert(GetIntegerForKey("IconSize") == 256);
		assert(GetBoolForKey("AutoArrangeIcons") && GetBoolForKey("StickyIcons"));
		assert(GetBoolForKey("SingleClickLaunch") && GetBoolForKey("EnforceIconMargin"));
		WMSetPopUpButtonSelectedItem(panel->misc->sizeP, 2);
		WMSetPopUpButtonSelectedItem(panel->misc->posiP, 3);
		WMSetSliderValue(panel->misc->borderS, 2);
		WMSetButtonSelected(panel->misc->lrB, False);
		WMSetButtonSelected(panel->misc->tbB, True);
		for (int j = 0; j < wlengthof(balloon_choices); j++)
			WMSetButtonSelected(panel->misc->ballB[j], j % 2);
		for (int j = 0; j < wlengthof(appicon_bouncing); j++)
			WMSetButtonSelected(panel->misc->bounceB[j], j % 2);
		storeData(panel);
		assert(strcmp(GetStringForKey("ResizeDisplay"), "floating") == 0);
		assert(strcmp(GetStringForKey("MoveDisplay"), "none") == 0);
		assert(strcmp(GetStringForKey("WorkspaceBorder"), "TopBottom") == 0);
		assert(GetIntegerForKey("WorkspaceBorderSize") == 2);
		for (int j = 0; j < wlengthof(balloon_choices); j++)
			assert(GetBoolForKey(balloon_choices[j].db_key) == (j % 2));
		for (int j = 0; j < wlengthof(appicon_bouncing); j++)
			assert(GetBoolForKey(appicon_bouncing[j].db_key) == (j % 2));
		{
			const char *borders[] = { "None", "LeftRight", "TopBottom", "AllDirections" };

			for (int j = 0; j < 4; j++) {
				WMSetButtonSelected(panel->misc->lrB, j & 1);
				WMSetButtonSelected(panel->misc->tbB, j & 2);
				panel->common.callbacks.updateDomain((Panel *)panel);
				assert(strcmp(GetStringForKey("WorkspaceBorder"), borders[j]) == 0);
			}
		}
		{
			int width = WMWidgetWidth(panel->position.screen);
			int height = WMWidgetHeight(panel->position.screen);

			WMResizeWidget(window, size.width + 304, size.height + 204);
			assert(WMWidgetWidth(panel->position.screen) > width);
			assert(WMWidgetHeight(panel->position.screen) > height);
		}
		checkBounds(WMWidgetView(panel->common.box));
		assert(panel->position.position == 7);
		assert(WMWidgetWidth(panel->position.screen) >
		       WMWidgetWidth(panel->position.marker) + 4);
		for (int j = 0; j < 8; j++) {
			WMPerformButtonClick(panel->position.buttons[j]);
			checkBounds(WMWidgetView(panel->position.box));
		}
		panel->common.callbacks.prepareForClose((Panel *)panel);
		WMDestroyWidget(window);
		wfree(panel);
		WMReleasePropList(domain);
	}
}

int main(int argc, char **argv)
{
	Display *display;
	WMScreen *screen;

	if (!getenv("DISPLAY")) {
		puts("SKIP: icons_test needs an X server");
		return 77;
	}
	WMInitializeApplication("icons_test", &argc, argv);
	display = XOpenDisplay(NULL);
	assert(display);
	screen = WMCreateScreen(display, DefaultScreen(display));
	assert(screen);
	testPanel(screen);
	WMReleaseApplication();
	XCloseDisplay(display);
	puts("Font-aware icon preferences tests passed");
	return 0;
}
