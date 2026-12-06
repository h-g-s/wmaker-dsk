/* Workspace.c - workspace options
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
#include "Workspace.h"

static const char *workspaceNamePositions[] = {
	"none", "center", "top", "bottom", "topleft", "topright", "bottomleft", "bottomright"
};

void WPrefsLoadWorkspace(WPrefsWorkspace *workspace)
{
	char *position = GetStringForKey("WorkspaceNameDisplayPosition");
	int index = 1;

	WMSetButtonSelected(workspace->linkB, !GetBoolForKey("DontLinkWorkspaces"));
	WMSetButtonSelected(workspace->cycleB, GetBoolForKey("CycleWorkspaces"));
	WMSetButtonSelected(workspace->newB, GetBoolForKey("AdvanceToNewWorkspace"));
	if (position) {
		for (int i = 0; i < wlengthof(workspaceNamePositions); i++) {
			if (strcasecmp(workspaceNamePositions[i], position) == 0) {
				index = i;
				break;
			}
		}
	}
	WMSetPopUpButtonSelectedItem(workspace->positionP, index);
}

void WPrefsStoreWorkspace(WPrefsWorkspace *workspace)
{
	int index = WMGetPopUpButtonSelectedItem(workspace->positionP);

	if (index < 0 || index >= wlengthof(workspaceNamePositions)) {
		wwarning(_("invalid workspace name display position"));
		return;
	}
	SetBoolForKey(!WMGetButtonSelected(workspace->linkB), "DontLinkWorkspaces");
	SetBoolForKey(WMGetButtonSelected(workspace->cycleB), "CycleWorkspaces");
	SetBoolForKey(WMGetButtonSelected(workspace->newB), "AdvanceToNewWorkspace");
	SetStringForKey(workspaceNamePositions[index], "WorkspaceNameDisplayPosition");
}

void WPrefsCreateWorkspace(WPrefsWorkspace *workspace, WMBox *column)
{
	WPrefsGroup navigation = WPrefsCreateGroup(column, _("Workspace Navigation"));
	WPrefsGroup names;
	WMLabel *label;
	const char *positions[] = {
		_("Disable"), _("Center"), _("Top"), _("Bottom"), _("Top/Left"),
		_("Top/Right"), _("Bottom/Left"), _("Bottom/Right")
	};

	_Static_assert(wlengthof_nocheck(positions) == wlengthof_nocheck(workspaceNamePositions),
		       "workspace name position count mismatch");

	workspace->cycleB = WMCreateSwitchButton(navigation.content);
	WMSetButtonText(workspace->cycleB, _("Wrap between first and last"));
	WMSetBalloonTextForView(_("Switch between the first and last workspaces when moving past either end."),
				WMWidgetView(workspace->cycleB));
	workspace->linkB = WMCreateSwitchButton(navigation.content);
	WMSetButtonText(workspace->linkB, _("Switch while dragging windows"));
	WMSetBalloonTextForView(_("Drag a window against a screen edge to move it to another workspace."),
				WMWidgetView(workspace->linkB));
	workspace->newB = WMCreateSwitchButton(navigation.content);
	WMSetButtonText(workspace->newB, _("Create workspaces automatically"));
	WMSetBalloonTextForView(_("Create a workspace when advancing beyond the last one."),
				WMWidgetView(workspace->newB));
	WPrefsPackButton(navigation.content, workspace->cycleB, 4);
	WPrefsPackButton(navigation.content, workspace->linkB, 4);
	WPrefsPackButton(navigation.content, workspace->newB, 0);
	WPrefsPackGroup(column, &navigation, False, 8);

	names = WPrefsCreateGroup(column, _("Workspace Name"));
	label = WMCreateLabel(names.content);
	WMSetLabelText(label, _("Display position:"));
	WPrefsPackLabel(names.content, label, 4);
	workspace->positionP = WMCreatePopUpButton(names.content);
	WMSetBalloonTextForView(_("Choose where the workspace name appears when switching workspaces."),
				WMWidgetView(workspace->positionP));
	for (int i = 0; i < wlengthof(positions); i++)
		WMAddPopUpButtonItem(workspace->positionP, positions[i]);
	WMPackBoxSubview(names.content, workspace->positionP,
			 WMGetPopUpButtonPreferredSize(workspace->positionP), False, 0);
	WPrefsPackGroup(column, &names, False, 8);
}
