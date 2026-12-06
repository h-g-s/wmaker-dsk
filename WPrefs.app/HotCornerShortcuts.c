/* HotCornerShortcuts.c - screen corners actions
 *
 *  WPrefs - Window Maker Preferences Program
 *
 *  Copyright (c) 2023 Window Maker Team
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, see <https://www.gnu.org/licenses/>.
 */

#include "WPrefs.h"
#include "FontControls.h"
#include "PanelLayout.h"
#include "Workspace.h"

typedef struct _Panel {
	PanelRec common;
	WMWidget *parent;
	WPrefsWorkspace workspace;

	WMButton *hcB;
	WMSlider *hceS;
	WMLabel *hceL;

	WMButton *hcdelayB[5];
	WMTextField *hcdelayT;
	WMLabel *icornerL[4];

	WMTextField *hcactionsT[4];
	Bool hotcornerDelaySelected;
} _Panel;

#define ICON_FILE "workspace"
#define CORNERS_IMAGE "hotcorners"

static const int delayValues[] = { 0, 250, 500, 750, 1000 };

_Static_assert(wlengthof_nocheck(delayValues) == wlengthof_nocheck(((_Panel *)0)->hcdelayB),
	       "hot corner delay count mismatch");

static void edgeCallback(WMWidget *w, void *data)
{
	_Panel *panel = data;
	char buffer[64];
	int value = WMGetSliderValue(panel->hceS);

	(void)w;
	if (value == 0)
		snprintf(buffer, sizeof(buffer), "%s", _("OFF"));
	else if (value == 1)
		snprintf(buffer, sizeof(buffer), "%s", _("1 pixel"));
	else
		snprintf(buffer, sizeof(buffer), _("%i pixels"), value);
	WMSetLabelText(panel->hceL, buffer);
}

static void showData(_Panel *panel)
{
	int value = GetObjectForKey("HotCornerDelay") ? GetIntegerForKey("HotCornerDelay") : 250;
	char buffer[32];
	WMPropList *array;

	snprintf(buffer, sizeof(buffer), "%i", value);
	WMSetTextFieldText(panel->hcdelayT, buffer);
	panel->hotcornerDelaySelected = False;
	for (int i = 0; i < wlengthof(panel->hcdelayB); i++)
		WMSetButtonSelected(panel->hcdelayB[i], False);
	for (int i = 0; i < wlengthof(delayValues); i++) {
		if (value == delayValues[i]) {
			WMSetButtonSelected(panel->hcdelayB[i], True);
			panel->hotcornerDelaySelected = True;
		}
	}

	value = GetIntegerForKey("HotCornerEdge");
	WMSetSliderValue(panel->hceS, value < 0 ? 2 : WMIN(value, 10));
	edgeCallback(NULL, panel);
	WMSetButtonSelected(panel->hcB, GetBoolForKey("HotCorners"));

	for (int i = 0; i < wlengthof(panel->hcactionsT); i++)
		WMSetTextFieldText(panel->hcactionsT[i], NULL);
	WPrefsLoadWorkspace(&panel->workspace);
	array = GetObjectForKey("HotCornerActions");
	if (array) {
		if (!WMIsPLArray(array) || WMGetPropListItemCount(array) != wlengthof(panel->hcactionsT)) {
			wwarning(_("invalid data in option HotCornerActions."));
			return;
		}
		for (int i = 0; i < wlengthof(panel->hcactionsT); i++)
			if (!WMIsPLString(WMGetFromPLArray(array, i))) {
				wwarning(_("invalid data in option HotCornerActions."));
				return;
			}
		for (int i = 0; i < wlengthof(panel->hcactionsT); i++) {
			char *action = WMGetFromPLString(WMGetFromPLArray(array, i));

			if (strcasecmp(action, "None") != 0)
				WMSetTextFieldText(panel->hcactionsT[i], action);
		}
	}
}

static void storeData(_Panel *panel)
{
	WMPropList *list, *item;
	char *text;
	int value;

	SetBoolForKey(WMGetButtonSelected(panel->hcB), "HotCorners");
	text = WMGetTextFieldText(panel->hcdelayT);
	if (sscanf(text, "%i", &value) != 1)
		value = 0;
	SetIntegerForKey(value, "HotCornerDelay");
	wfree(text);
	SetIntegerForKey(WMGetSliderValue(panel->hceS), "HotCornerEdge");

	list = WMCreatePLArray(NULL, NULL);
	for (int i = 0; i < wlengthof(panel->hcactionsT); i++) {
		text = WMGetTextFieldText(panel->hcactionsT[i]);
		item = WMCreatePLString(*text ? text : "None");
		wfree(text);
		WMAddToPLArray(list, item);
		WMReleasePropList(item);
	}
	SetObjectForKey(list, "HotCornerActions");
	WMReleasePropList(list);
	WPrefsStoreWorkspace(&panel->workspace);
}

static void pushDelayButton(WMWidget *w, void *data)
{
	_Panel *panel = data;
	char buffer[32];

	for (int i = 0; i < wlengthof(delayValues); i++)
		if (w == panel->hcdelayB[i]) {
			snprintf(buffer, sizeof(buffer), "%i", delayValues[i]);
			WMSetTextFieldText(panel->hcdelayT, buffer);
			panel->hotcornerDelaySelected = True;
			break;
		}
}

static void delayTextChanged(void *observerData, WMNotification *notification)
{
	_Panel *panel = observerData;

	(void)notification;
	if (panel->hotcornerDelaySelected) {
		for (int i = 0; i < wlengthof(panel->hcdelayB); i++)
			WMSetButtonSelected(panel->hcdelayB[i], False);
		panel->hotcornerDelaySelected = False;
	}
}

static void setCornerImage(WMLabel *label, WMFont *font, RImage *source, int corner)
{
	RImage *image, *scaled;
	WMPixmap *pixmap;
	RColor background = WMGetRColorFromColor(WMGetWidgetBackgroundColor(label));
	int width = source->width / 2, height = source->height / 2;
	int unit = WMAX(17, WMFontHeight(font));

	image = RGetSubImage(source, (corner % 2) * width, (corner / 2) * height, width, height);
	if (!image)
		goto failed;
	if (unit > 17) {
		RCombineImageWithColor(image, &background);
		scaled = RSmoothScaleImage(image, width * unit / 17, height * unit / 17);
		RReleaseImage(image);
		image = scaled;
		if (!image)
			goto failed;
	}
	pixmap = WMCreatePixmapFromRImage(WMWidgetScreen(label), image, 127);
	RReleaseImage(image);
	if (!pixmap)
		goto failed;
	WMSetLabelImage(label, pixmap);
	WMReleasePixmap(pixmap);
	return;
failed:
	wwarning(_("could not resize preference preview: %s"), RMessageForError(RErrorCode));
}

static void createPanel(Panel *p)
{
	_Panel *panel = (_Panel *)p;
	WMScreen *screen = WMWidgetScreen(panel->parent);
	WMFont *font = WMDefaultSystemFont(screen);
	WMColor *color = WMDarkGrayColor(screen);
	WPrefsGroup enable, edge, delay, actions;
	WMBox *columns, *left, *right, *row;
	WMLabel *delayLabel;
	WMSize labelSize, size, cornerSize = wmksize(0, 0);
	int unit = WMAX(17, WMFontHeight(font));
	const char *actionHelp = _("Enter a shell command, or WindowOverview to open the window overview.\n"
				   "Leave the field empty to disable that corner.");
	const char *cornerNames[] = { _("Top left"), _("Top right"), _("Bottom left"), _("Bottom right") };
	char *path;
	RImage *image = NULL;

	panel->common.box = WPrefsCreatePanelBox(panel->parent);
	columns = WMCreateBox(panel->common.box);
	WMSetBoxHorizontal(columns, True);
	left = WMCreateBox(columns);
	right = WMCreateBox(columns);

	WPrefsCreateWorkspace(&panel->workspace, left);
	enable = WPrefsCreateGroup(left, _("Hot Corners"));
	panel->hcB = WMCreateSwitchButton(enable.content);
	WMSetButtonText(panel->hcB, _("Enable hot corners"));
	WMSetBalloonTextForView(_("Run the assigned action when the pointer stays in a screen corner."),
				WMWidgetView(panel->hcB));
	WPrefsPackButton(enable.content, panel->hcB, 0);
	WPrefsPackGroup(left, &enable, False, 8);

	edge = WPrefsCreateGroup(left, _("Corner Activation Area"));
	row = WMCreateBox(edge.content);
	WMSetBoxHorizontal(row, True);
	panel->hceS = WMCreateSlider(row);
	WMSetBalloonTextForView(_("Set the size in pixels of the activation area at each screen corner."),
				WMWidgetView(panel->hceS));
	WMSetSliderMinValue(panel->hceS, 2);
	WMSetSliderMaxValue(panel->hceS, 10);
	WMSetSliderAction(panel->hceS, edgeCallback, panel);
	WMPackBoxSubview(row, panel->hceS, wmksize(100 * unit / 17, 20 * unit / 17), True, 10);
	panel->hceL = WMCreateLabel(row);
	labelSize = wmksize(1, 1);
	for (int i = 2; i <= 10; i++) {
		WMSetSliderValue(panel->hceS, i);
		edgeCallback(NULL, panel);
		size = WMGetLabelPreferredSize(panel->hceL);
		labelSize.width = WMAX(labelSize.width, size.width);
		labelSize.height = WMAX(labelSize.height, size.height);
	}
	WMPackBoxSubview(row, panel->hceL, labelSize, False, 0);
	WMPackBoxSubview(edge.content, row, WMGetBoxMinimumSize(row), False, 0);
	WMMapSubwidgets(row);
	WPrefsPackGroup(left, &edge, False, 0);

	delay = WPrefsCreateGroup(right, _("Corner Activation Delay"));
	WMSetBalloonTextForView(_("Set how long the pointer must stay in a corner before its action runs."),
				WMWidgetView(delay.frame));
	row = WMCreateBox(delay.content);
	WMSetBoxHorizontal(row, True);
	for (int i = 0; i < wlengthof(panel->hcdelayB); i++) {
		char help[128];

		panel->hcdelayB[i] = WMCreateCustomButton(row, WBBStateChangeMask);
		WPrefsSetClockButtonFont(panel->hcdelayB[i], font, i);
		snprintf(help, sizeof(help), _("Set the corner activation delay to %d ms."), delayValues[i]);
		WMSetBalloonTextForView(help, WMWidgetView(panel->hcdelayB[i]));
		WMSetButtonAction(panel->hcdelayB[i], pushDelayButton, panel);
		if (i)
			WMGroupButtons(panel->hcdelayB[0], panel->hcdelayB[i]);
		WMPackBoxSubview(row, panel->hcdelayB[i], WMGetViewSize(WMWidgetView(panel->hcdelayB[i])),
				 False, i == 4 ? 12 : 2);
	}
	panel->hcdelayT = WMCreateTextField(row);
	WMSetBalloonTextForView(_("Delay in milliseconds before a corner action runs; 0 means immediately."),
				WMWidgetView(panel->hcdelayT));
	WMPackBoxSubview(row, panel->hcdelayT, WMGetTextFieldPreferredSize(panel->hcdelayT, 5), False, 8);
	WMAddNotificationObserver(delayTextChanged, panel, WMTextDidChangeNotification, panel->hcdelayT);
	delayLabel = WMCreateLabel(row);
	WMSetLabelText(delayLabel, _("ms"));
	WMSetLabelTextColor(delayLabel, color);
	WPrefsPackLabel(row, delayLabel, 0);
	WMPackBoxSubview(delay.content, row, WMGetBoxMinimumSize(row), False, 0);
	WMMapSubwidgets(row);
	WPrefsPackGroup(right, &delay, False, 8);

	actions = WPrefsCreateGroup(right, _("Corner Actions"));
	WMSetBalloonTextForView(actionHelp, WMWidgetView(actions.frame));
	path = LocateImage(CORNERS_IMAGE);
	if (path) {
		image = RLoadImage(WMScreenRContext(screen), path, 0);
		if (!image)
			wwarning(_("could not load image file %s"), path);
		wfree(path);
	}
	for (int i = 0; i < wlengthof(panel->hcactionsT); i++) {
		row = WMCreateBox(actions.content);
		WMSetBoxHorizontal(row, True);
		panel->icornerL[i] = WMCreateLabel(row);
		WMSetLabelImagePosition(panel->icornerL[i], WIPLeft);
		if (image)
			setCornerImage(panel->icornerL[i], font, image, i);
		if (!i) {
			for (int j = 0; j < wlengthof(cornerNames); j++) {
				WMSetLabelText(panel->icornerL[i], cornerNames[j]);
				size = WMGetLabelPreferredSize(panel->icornerL[i]);
				cornerSize.width = WMAX(cornerSize.width, size.width);
				cornerSize.height = WMAX(cornerSize.height, size.height);
			}
		}
		WMSetLabelText(panel->icornerL[i], cornerNames[i]);
		WMSetBalloonTextForView(actionHelp, WMWidgetView(panel->icornerL[i]));
		size = WMGetLabelPreferredSize(panel->icornerL[i]);
		size.width = WMAX(cornerSize.width, size.width);
		size.height = WMAX(size.height, 24 * unit / 17);
		WMPackBoxSubview(row, panel->icornerL[i], size, False, 10);
		panel->hcactionsT[i] = WMCreateTextField(row);
		WMSetBalloonTextForView(actionHelp, WMWidgetView(panel->hcactionsT[i]));
		WMPackBoxSubview(row, panel->hcactionsT[i], WMGetTextFieldPreferredSize(panel->hcactionsT[i], 16),
				 True, 0);
		WMPackBoxSubview(actions.content, row, WMGetBoxMinimumSize(row), False, i == 3 ? 0 : 8);
		WMMapSubwidgets(row);
	}
	if (image)
		RReleaseImage(image);
	WPrefsPackGroup(right, &actions, False, 0);
	WMPackBoxSubview(columns, left, WMGetBoxMinimumSize(left), True, 12);
	WMPackBoxSubview(columns, right, WMGetBoxMinimumSize(right), True, 0);
	WMPackBoxSubview(panel->common.box, columns, WMGetBoxMinimumSize(columns), True, 0);
	WMMapSubwidgets(left);
	WMMapSubwidgets(right);
	WMMapSubwidgets(columns);
	WMReleaseColor(color);
	WMReleaseFont(font);
	WMRealizeWidget(panel->common.box);
	WMMapSubwidgets(panel->common.box);
	showData(panel);
}

static void undo(_Panel *panel)
{
	showData(panel);
}

static void prepareForClose(Panel *p)
{
	WMRemoveNotificationObserver(p);
}

Panel *InitWorkspace(WMWidget *parent)
{
	_Panel *panel = wmalloc(sizeof(_Panel));

	panel->common.sectionName = _("Workspace and Hot Corner Preferences");
	panel->common.description = _("Workspace navigation and actions for screen corners.");
	panel->parent = parent;
	panel->common.callbacks.createWidgets = createPanel;
	panel->common.callbacks.automaticLayout = True;
	panel->common.callbacks.updateDomain = storeData;
	panel->common.callbacks.undoChanges = undo;
	panel->common.callbacks.prepareForClose = prepareForClose;
	AddSection(panel, ICON_FILE);
	return panel;
}
