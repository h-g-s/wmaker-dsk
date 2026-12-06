/* Focus.c- input and colormap focus stuff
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
#include "FontControls.h"
#include "Focus.h"

static const int raiseDelays[] = { 0, 10, 100, 350, 800 };

_Static_assert(wlengthof_nocheck(raiseDelays) == wlengthof_nocheck(((WPrefsFocus *)0)->raisB),
	       "raise delay count mismatch");

void WPrefsLoadFocus(WPrefsFocus *panel)
{
	char *str;
	int i;
	char buffer[32];

	str = GetStringForKey("FocusMode");
	if (!str)
		str = "manual";
	if (strcasecmp(str, "manual") == 0 || strcasecmp(str, "clicktofocus") == 0)
		WMSetButtonSelected(panel->kfocB[0], 1);
	else if (strcasecmp(str, "auto") == 0 || strcasecmp(str, "semiauto") == 0
		 || strcasecmp(str, "sloppy") == 0)
		WMSetButtonSelected(panel->kfocB[1], 1);
	else {
		wwarning(_("bad option value %s for option FocusMode. Using default Manual"), str);
		WMSetButtonSelected(panel->kfocB[0], 1);
	}

	 /**/ str = GetStringForKey("ColormapMode");
	if (!str)
		str = "auto";
	if (strcasecmp(str, "manual") == 0 || strcasecmp(str, "clicktofocus") == 0) {
		WMPerformButtonClick(panel->manB);
	} else if (strcasecmp(str, "auto") == 0 || strcasecmp(str, "focusfollowsmouse") == 0) {
		WMPerformButtonClick(panel->autB);
	} else {
		wwarning(_("bad option value %s for option ColormapMode. Using default Auto"), str);
		WMPerformButtonClick(panel->manB);
	}

	 /**/ i = GetIntegerForKey("RaiseDelay");
	sprintf(buffer, "%i", i);
	WMSetTextFieldText(panel->raisT, buffer);
	for (int j = 0; j < wlengthof(raiseDelays); j++)
		WMSetButtonSelected(panel->raisB[j], False);
	panel->raiseDelaySelected = 0;
	for (int j = 0; j < wlengthof(raiseDelays); j++) {
		if (i == raiseDelays[j]) {
			WMPerformButtonClick(panel->raisB[j]);
			break;
		}
	}

	 /**/ WMSetButtonSelected(panel->ignB, GetBoolForKey("IgnoreFocusClick"));

	WMSetButtonSelected(panel->newB, GetBoolForKey("AutoFocus"));
	WMSetButtonSelected(panel->craisB, GetBoolForKey("CirculateRaise"));
}

void WPrefsStoreFocus(WPrefsFocus *panel)
{
	char *str;
	int i;

	if (WMGetButtonSelected(panel->kfocB[1]))
		str = "sloppy";
	else
		str = "manual";

	SetStringForKey(str, "FocusMode");

	if (WMGetButtonSelected(panel->manB)) {
		SetStringForKey("manual", "ColormapMode");
	} else {
		SetStringForKey("auto", "ColormapMode");
	}

	str = WMGetTextFieldText(panel->raisT);
	if (sscanf(str, "%i", &i) != 1)
		i = 0;
	SetIntegerForKey(i, "RaiseDelay");
	free(str);

	SetBoolForKey(WMGetButtonSelected(panel->ignB), "IgnoreFocusClick");
	SetBoolForKey(WMGetButtonSelected(panel->newB), "AutoFocus");
	SetBoolForKey(WMGetButtonSelected(panel->craisB), "CirculateRaise");
}

static void pushDelayButton(WMWidget * w, void *data)
{
	WPrefsFocus *panel = data;
	char buffer[32];

	for (int i = 0; i < wlengthof(raiseDelays); i++) {
		if (w == panel->raisB[i]) {
			panel->raiseDelaySelected = 1;
			if (raiseDelays[i]) {
				snprintf(buffer, sizeof(buffer), "%d", raiseDelays[i]);
				WMSetTextFieldText(panel->raisT, buffer);
			} else {
				WMSetTextFieldText(panel->raisT, _("OFF"));
			}
			break;
		}
	}
}

static void raiseTextChanged(void *observerData, WMNotification * notification)
{
	WPrefsFocus *panel = observerData;
	int i;

	/* Parameter not used, but tell the compiler that it is ok */
	(void) notification;

	if (panel->raiseDelaySelected) {
		for (i = 0; i < wlengthof(raiseDelays); i++) {
			WMSetButtonSelected(panel->raisB[i], False);
		}
		panel->raiseDelaySelected = 0;
	}
}

void WPrefsCreateFocus(WPrefsFocus *panel, WMBox *column, WMFont *font)
{
	WMScreen *scr = WMWidgetScreen(column);
	WMColor *color = WMDarkGrayColor(scr);
	WPrefsGroup input, colormap, delay, options;
	WMBox *row;
	int choiceWidth = 226 * WMAX(17, WMFontHeight(font)) / 17;
	int i;

	input = WPrefsCreateGroup(column, _("Keyboard Focus"));
	panel->kfocB[0] = WMCreateRadioButton(input.content);
	WMSetButtonText(panel->kfocB[0], _("Click to focus"));
	WMSetBalloonTextForView(_("Click a window to give it keyboard focus."), WMWidgetView(panel->kfocB[0]));
	panel->kfocB[1] = WMCreateRadioButton(input.content);
	WMGroupButtons(panel->kfocB[0], panel->kfocB[1]);
	WMSetButtonText(panel->kfocB[1], _("Focus follows pointer"));
	WMSetBalloonTextForView(_("Give keyboard focus to the window under the pointer."),
				WMWidgetView(panel->kfocB[1]));
	for (i = 0; i < 2; i++)
		WMPackBoxSubview(input.content, panel->kfocB[i],
				 WMGetButtonPreferredSizeForWidth(panel->kfocB[i], choiceWidth), False, i ? 0 : 4);
	WPrefsPackGroup(column, &input, False, 8);

	options = WPrefsCreateGroup(column, _("Focus Behavior"));
	panel->ignB = WMCreateSwitchButton(options.content);
	WMSetButtonText(panel->ignB, _("Ignore focus click"));
	WMSetBalloonTextForView(_("Do not send the click used to focus a window to the application."),
				WMWidgetView(panel->ignB));
	panel->newB = WMCreateSwitchButton(options.content);
	WMSetButtonText(panel->newB, _("Focus new windows"));
	WMSetBalloonTextForView(_("Automatically focus newly opened windows."), WMWidgetView(panel->newB));
	panel->craisB = WMCreateSwitchButton(options.content);
	WMSetButtonText(panel->craisB, _("Raise when cycling windows"));
	WMSetBalloonTextForView(_("Raise windows when switching focus with the keyboard."),
				WMWidgetView(panel->craisB));
	WMPackBoxSubview(options.content, panel->ignB,
			 WMGetButtonPreferredSizeForWidth(panel->ignB, choiceWidth), False, 4);
	WMPackBoxSubview(options.content, panel->newB,
			 WMGetButtonPreferredSizeForWidth(panel->newB, choiceWidth), False, 4);
	WMPackBoxSubview(options.content, panel->craisB,
			 WMGetButtonPreferredSizeForWidth(panel->craisB, choiceWidth), False, 0);
	WPrefsPackGroup(column, &options, False, 8);

	delay = WPrefsCreateGroup(column, _("Automatic Raise Delay"));
	WMSetBalloonTextForView(_("Raise a window after the pointer enters it when focus follows the pointer.\n"
				  "Set the delay in milliseconds, or turn it off."), WMWidgetView(delay.frame));
	row = WMCreateBox(delay.content);
	WMSetBoxHorizontal(row, True);

	for (i = 0; i < wlengthof(raiseDelays); i++) {
		char help[128];

		panel->raisB[i] = WMCreateCustomButton(row, WBBStateChangeMask);
		WPrefsSetClockButtonFont(panel->raisB[i], font, i);
		if (raiseDelays[i])
			snprintf(help, sizeof(help), _("Set the automatic raise delay to %d ms."), raiseDelays[i]);
		else
			snprintf(help, sizeof(help), "%s", _("Disable automatic raising."));
		WMSetBalloonTextForView(help, WMWidgetView(panel->raisB[i]));
		WMSetButtonAction(panel->raisB[i], pushDelayButton, panel);
		if (i > 0)
			WMGroupButtons(panel->raisB[0], panel->raisB[i]);
		WMPackBoxSubview(row, panel->raisB[i], WMGetViewSize(WMWidgetView(panel->raisB[i])),
				 False, i + 1 == wlengthof(raiseDelays) ? 12 : 2);
	}

	panel->raisT = WMCreateTextField(row);
	WMSetBalloonTextForView(_("Automatic raise delay in milliseconds; 0 disables it.\n"
				  "This applies when focus follows the pointer."), WMWidgetView(panel->raisT));
	WMPackBoxSubview(row, panel->raisT, WMGetTextFieldPreferredSize(panel->raisT, 5), False, 8);
	WMAddNotificationObserver(raiseTextChanged, panel, WMTextDidChangeNotification, panel->raisT);

	panel->raisL = WMCreateLabel(row);
	WMSetLabelText(panel->raisL, _("ms"));
	WMSetLabelTextColor(panel->raisL, color);
	WMSetLabelFont(panel->raisL, font);
	WPrefsPackLabel(row, panel->raisL, 0);
	WMPackBoxSubview(delay.content, row, WMGetBoxMinimumSize(row), False, 0);
	WMMapSubwidgets(row);
	WPrefsPackGroup(column, &delay, False, 8);

	colormap = WPrefsCreateGroup(column, _("Colormap Focus"));
	{
		const char *help = _("On indexed-color displays, choose which window supplies the colormap.");

		WMSetBalloonTextForView(help, WMWidgetView(colormap.frame));
		panel->manB = WMCreateRadioButton(colormap.content);
		WMSetButtonText(panel->manB, _("Focused window"));
		WMSetBalloonTextForView(help, WMWidgetView(panel->manB));
		panel->autB = WMCreateRadioButton(colormap.content);
		WMSetButtonText(panel->autB, _("Window under pointer"));
		WMSetBalloonTextForView(help, WMWidgetView(panel->autB));
	}
	WMGroupButtons(panel->manB, panel->autB);
	WMPackBoxSubview(colormap.content, panel->manB,
			 WMGetButtonPreferredSizeForWidth(panel->manB, choiceWidth), False, 4);
	WMPackBoxSubview(colormap.content, panel->autB,
			 WMGetButtonPreferredSizeForWidth(panel->autB, choiceWidth), False, 0);
	WPrefsPackGroup(column, &colormap, False, 0);

	WMReleaseColor(color);
}
