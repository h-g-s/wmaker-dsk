/* Preferences.c- misc ergonomic preferences
 *
 *  WPrefs - Window Maker Preferences Program
 *
 *  Copyright (c) 1998-2003 Alfredo K. Kojima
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
#include "PanelLayout.h"
#include "Preferences.h"


/* Possible choices to display window information during a resize */
static const struct {
	const char *db_value;
	const char *label;
} resize_display[] = {
	{ "corner",   N_("Corner of screen") },
	{ "center",   N_("Center of screen") },
	{ "floating", N_("Center of resized window") },
	{ "line",     N_("Technical drawing-like") },
	{ "none",     N_("Disabled") }
};

/* Possible choices to display window information while a window is being moved */
static const struct {
	const char *db_value;
	const char *label;
} move_display[] = {
	{ "corner",   N_("Corner of screen") },
	{ "center",   N_("Center of screen") },
	{ "floating", N_("Center of moved window") },
	{ "none",     N_("Disabled") }
};

/* All the places where a balloon can be used to display more stuff to user */
static const struct {
	const char *db_key;
	const char *label;
	const char *balloon_msg;
} balloon_choices[] = {
	{ "WindowTitleBalloons", N_("Window titles"),
	  N_("Show the full window title when it is truncated.") },
	{ "MiniwindowTitleBalloons", N_("Miniwindow titles"),
	  N_("Show the titles of minimized windows.") },
	{ "AppIconBalloons", N_("App/dock icons"),
	  N_("Show information about application and dock icons.") },
	{ "HelpBalloons", N_("Inspector help"),
	  N_("Show contextual help in the Window Maker window inspector.") }
};

static const struct {
	const char *db_key;
	int default_value;
	const char *label;
	const char *balloon_msg;
} appicon_bouncing[] = {
	{ "DoNotMakeAppIconsBounce",   False, N_("Disable bouncing"),
	  N_("Disable application icon bouncing, including attention requests.") },

	{ "BounceAppIconsWhenUrgent",  True,  N_("Bounce for attention"),
	  N_("Bounce the application icon when the application requests attention.\n"
	     "This has no effect when bouncing is disabled.") },

	{ "RaiseAppIconsWhenBouncing", False, N_("Raise while bouncing"),
	  N_("Raise a bouncing application icon above windows.") }
};

struct WPrefsMiscPreferences {
	WMPopUpButton *sizeP;

	WMPopUpButton *posiP;

	WMButton *ballB[wlengthof_nocheck(balloon_choices)];

	WMButton *bounceB[wlengthof_nocheck(appicon_bouncing)];

	WMSlider *borderS;
	WMLabel *borderL;
	WMButton *lrB;
	WMButton *tbB;

};

static void borderCallback(WMWidget * w, void *data)
{
	WPrefsMiscPreferences *panel = data;
	char buffer[64];
	int i;

	/* Parameter not used, but tell the compiler that it is ok */
	(void) w;

	i = WMGetSliderValue(panel->borderS);

	if (i == 0)
		sprintf(buffer, _("OFF"));
	else if (i == 1)
		sprintf(buffer, _("1 pixel"));
	else if (i <= 4)
		/* 2-4 */
		sprintf(buffer, _("%i pixels"), i);
	else
		/* >4 */
		sprintf(buffer, _("%i pixels "), i);	/* note space! */
	WMSetLabelText(panel->borderL, buffer);
}

void WPrefsLoadMiscPreferences(WPrefsMiscPreferences *panel)
{
	char *str;
	int x;

	str = GetStringForKey("ResizeDisplay");
	if (str != NULL) {
		for (x = 0; x < wlengthof(resize_display); x++) {
			if (strcasecmp(str, resize_display[x].db_value) == 0) {
				WMSetPopUpButtonSelectedItem(panel->sizeP, x);
				goto found_valid_resize_display;
			}
		}
		wwarning(_("bad value \"%s\" for option %s, using default \"%s\""),
		         str, "ResizeDisplay", resize_display[0].db_value);
	}
	WMSetPopUpButtonSelectedItem(panel->sizeP, 0);
 found_valid_resize_display:

	str = GetStringForKey("MoveDisplay");
	if (str != NULL) {
		for (x = 0; x < wlengthof(move_display); x++) {
			if (strcasecmp(str, move_display[x].db_value) == 0) {
				WMSetPopUpButtonSelectedItem(panel->posiP, x);
				goto found_valid_move_display;
			}
		}
		wwarning(_("bad value \"%s\" for option %s, using default \"%s\""),
		         str, "MoveDisplay", move_display[0].db_value);
	}
	WMSetPopUpButtonSelectedItem(panel->posiP, 0);
 found_valid_move_display:

	x = GetIntegerForKey("WorkspaceBorderSize");
	x = x < 0 ? 0 : x;
	x = x > 5 ? 5 : x;
	WMSetSliderValue(panel->borderS, x);
	borderCallback(NULL, panel);

	str = GetStringForKey("WorkspaceBorder");
	if (!str)
		str = "none";
	if (strcasecmp(str, "LeftRight") == 0) {
		WMSetButtonSelected(panel->lrB, True);
	} else if (strcasecmp(str, "TopBottom") == 0) {
		WMSetButtonSelected(panel->tbB, True);
	} else if (strcasecmp(str, "AllDirections") == 0) {
		WMSetButtonSelected(panel->tbB, True);
		WMSetButtonSelected(panel->lrB, True);
	}

	for (x = 0; x < wlengthof(appicon_bouncing); x++) {
		if (GetStringForKey(appicon_bouncing[x].db_key))
			WMSetButtonSelected(panel->bounceB[x], GetBoolForKey(appicon_bouncing[x].db_key));
	}

	for (x = 0; x < wlengthof(balloon_choices); x++)
		WMSetButtonSelected(panel->ballB[x], GetBoolForKey(balloon_choices[x].db_key));
}

void WPrefsStoreMiscPreferences(WPrefsMiscPreferences *panel)
{
	char *str;
	Bool lr, tb;
	int i;

	i = WMGetPopUpButtonSelectedItem(panel->sizeP);
	if (i < 0)
		return;
	SetStringForKey(resize_display[i].db_value, "ResizeDisplay");

	i = WMGetPopUpButtonSelectedItem(panel->posiP);
	if (i < 0)
		return;
	SetStringForKey(move_display[i].db_value, "MoveDisplay");

	lr = WMGetButtonSelected(panel->lrB);
	tb = WMGetButtonSelected(panel->tbB);
	if (lr && tb)
		str = "AllDirections";
	else if (lr)
		str = "LeftRight";
	else if (tb)
		str = "TopBottom";
	else
		str = "None";
	SetStringForKey(str, "WorkspaceBorder");
	SetIntegerForKey(WMGetSliderValue(panel->borderS), "WorkspaceBorderSize");

	for (i = 0; i < wlengthof(appicon_bouncing); i++)
		SetBoolForKey(WMGetButtonSelected(panel->bounceB[i]), appicon_bouncing[i].db_key);

	for (i = 0; i < wlengthof(balloon_choices); i++)
		SetBoolForKey(WMGetButtonSelected(panel->ballB[i]), balloon_choices[i].db_key);
}

WPrefsMiscPreferences *WPrefsCreateMiscPreferences(WMBox *left, WMBox *right, WMFont *font)
{
	WPrefsMiscPreferences *panel = wmalloc(sizeof(*panel));
	WMBox *row, *balloonColumns[2], *resizeRow, *moveRow;
	WMLabel *resizeLabel, *moveLabel;
	WPrefsGroup geometry, balloons, bouncing, border;
	WMSize labelSize = wmksize(0, 0), geometryLabelSize, current;
	int i;

	bouncing = WPrefsCreateGroup(left, _("Application Icon Bouncing"));
	for (i = 0; i < wlengthof(appicon_bouncing); i++) {
		panel->bounceB[i] = WMCreateSwitchButton(bouncing.content);
		WMSetButtonText(panel->bounceB[i], _(appicon_bouncing[i].label));
		if (appicon_bouncing[i].default_value)
			WMSetButtonSelected(panel->bounceB[i], True);
		if (appicon_bouncing[i].balloon_msg)
			WMSetBalloonTextForView(_(appicon_bouncing[i].balloon_msg),
			                        WMWidgetView(panel->bounceB[i]));
		WPrefsPackButton(bouncing.content, panel->bounceB[i], i + 1 == wlengthof(appicon_bouncing) ? 0 : 4);
	}
	WPrefsPackGroup(left, &bouncing, False, 0);

	balloons = WPrefsCreateGroup(right, _("Show balloons for"));
	row = WMCreateBox(balloons.content);
	WMSetBoxHorizontal(row, True);
	balloonColumns[0] = WMCreateBox(row);
	balloonColumns[1] = WMCreateBox(row);
	for (i = 0; i < wlengthof(balloon_choices); i++) {
		WMBox *column = balloonColumns[i % 2];

		panel->ballB[i] = WMCreateSwitchButton(column);
		WMSetButtonText(panel->ballB[i], _(balloon_choices[i].label));
		WMSetBalloonTextForView(_(balloon_choices[i].balloon_msg), WMWidgetView(panel->ballB[i]));
		WPrefsPackButton(column, panel->ballB[i], i + 2 < wlengthof(balloon_choices) ? 4 : 0);
	}
	for (i = 0; i < 2; i++) {
		WMPackBoxSubview(row, balloonColumns[i], WMGetBoxMinimumSize(balloonColumns[i]), False, i ? 0 : 8);
		WMMapSubwidgets(balloonColumns[i]);
	}
	WMPackBoxSubview(balloons.content, row, WMGetBoxMinimumSize(row), False, 0);
	WMMapSubwidgets(row);
	WPrefsPackGroup(right, &balloons, False, 8);

	geometry = WPrefsCreateGroup(right, _("Window Geometry Display"));
	resizeRow = WMCreateBox(geometry.content);
	moveRow = WMCreateBox(geometry.content);
	WMSetBoxHorizontal(resizeRow, True);
	WMSetBoxHorizontal(moveRow, True);
	resizeLabel = WMCreateLabel(resizeRow);
	moveLabel = WMCreateLabel(moveRow);
	WMSetLabelText(resizeLabel, _("Resize:"));
	WMSetLabelText(moveLabel, _("Move:"));
	geometryLabelSize = WMGetLabelPreferredSize(resizeLabel);
	current = WMGetLabelPreferredSize(moveLabel);
	geometryLabelSize.width = WMAX(geometryLabelSize.width, current.width);
	geometryLabelSize.height = WMAX(geometryLabelSize.height, current.height);
	WMPackBoxSubview(resizeRow, resizeLabel, geometryLabelSize, False, 8);
	WMSetBalloonTextForView(_("The position or style of the window size\n"
				  "display that's shown when a window is resized."), WMWidgetView(resizeLabel));

	panel->sizeP = WMCreatePopUpButton(resizeRow);
	for (i = 0; i < wlengthof(resize_display); i++)
		WMAddPopUpButtonItem(panel->sizeP, _(resize_display[i].label));
	WMSetBalloonTextForView(_("The position or style of the window size\n"
				  "display that's shown when a window is resized."), WMWidgetView(panel->sizeP));
	WMPackBoxSubview(resizeRow, panel->sizeP, WMGetPopUpButtonPreferredSize(panel->sizeP), True, 0);
	WMPackBoxSubview(geometry.content, resizeRow, WMGetBoxMinimumSize(resizeRow), False, 4);
	WMMapSubwidgets(resizeRow);

	WMPackBoxSubview(moveRow, moveLabel, geometryLabelSize, False, 8);
	WMSetBalloonTextForView(_("The position or style of the window position\n"
				  "display that's shown when a window is moved."), WMWidgetView(moveLabel));

	panel->posiP = WMCreatePopUpButton(moveRow);
	for (i = 0; i < wlengthof(move_display); i++)
		WMAddPopUpButtonItem(panel->posiP, _(move_display[i].label));
	WMSetBalloonTextForView(_("The position or style of the window position\n"
				  "display that's shown when a window is moved."), WMWidgetView(panel->posiP));
	WMPackBoxSubview(moveRow, panel->posiP, WMGetPopUpButtonPreferredSize(panel->posiP), True, 0);
	WMPackBoxSubview(geometry.content, moveRow, WMGetBoxMinimumSize(moveRow), False, 0);
	WMMapSubwidgets(moveRow);
	WPrefsPackGroup(right, &geometry, False, 8);

	border = WPrefsCreateGroup(right, _("Workspace border"));
	WMSetBalloonTextForView(_("Reserve space at the selected screen edges for window placement and maximization."),
				WMWidgetView(border.frame));
	row = WMCreateBox(border.content);
	WMSetBoxHorizontal(row, True);
	panel->borderS = WMCreateSlider(row);
	WMSetBalloonTextForView(_("Set the space reserved at the selected screen edges for windows."),
				WMWidgetView(panel->borderS));
	WMSetSliderFont(panel->borderS, font);
	WMSetSliderMinValue(panel->borderS, 0);
	WMSetSliderMaxValue(panel->borderS, 5);
	WMSetSliderAction(panel->borderS, borderCallback, panel);
	WMPackBoxSubview(row, panel->borderS, WMGetSliderPreferredSize(panel->borderS), True, 12);

	panel->borderL = WMCreateLabel(row);
	for (i = 0; i <= 5; i++) {
		WMSetSliderValue(panel->borderS, i);
		borderCallback(NULL, panel);
		current = WMGetLabelPreferredSize(panel->borderL);
		labelSize.width = WMAX(labelSize.width, current.width);
		labelSize.height = WMAX(labelSize.height, current.height);
	}
	WMPackBoxSubview(row, panel->borderL, labelSize, False, 0);
	WMPackBoxSubview(border.content, row, WMGetBoxMinimumSize(row), False, 8);
	WMMapSubwidgets(row);
	row = WMCreateBox(border.content);
	WMSetBoxHorizontal(row, True);
	panel->lrB = WMCreateSwitchButton(row);
	WMSetButtonText(panel->lrB, _("Left/Right"));
	WMSetBalloonTextForView(_("Reserve space at the left and right screen edges."),
				WMWidgetView(panel->lrB));
	WPrefsPackButton(row, panel->lrB, 12);
	panel->tbB = WMCreateSwitchButton(row);
	WMSetButtonText(panel->tbB, _("Top/Bottom"));
	WMSetBalloonTextForView(_("Reserve space at the top and bottom screen edges."),
				WMWidgetView(panel->tbB));
	WPrefsPackButton(row, panel->tbB, 0);
	WMPackBoxSubview(border.content, row, WMGetBoxMinimumSize(row), False, 0);
	WMMapSubwidgets(row);
	WPrefsPackGroup(right, &border, False, 0);
	return panel;
}
