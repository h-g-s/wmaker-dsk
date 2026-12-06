#ifndef WPREFS_WORKSPACE_H
#define WPREFS_WORKSPACE_H

typedef struct {
	WMButton *linkB;
	WMButton *cycleB;
	WMButton *newB;
	WMPopUpButton *positionP;
} WPrefsWorkspace;

void WPrefsCreateWorkspace(WPrefsWorkspace *workspace, WMBox *column);
void WPrefsLoadWorkspace(WPrefsWorkspace *workspace);
void WPrefsStoreWorkspace(WPrefsWorkspace *workspace);

#endif
