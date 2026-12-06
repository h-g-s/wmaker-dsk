#ifndef WPREFS_FOCUS_H
#define WPREFS_FOCUS_H

typedef struct {
	WMButton *kfocB[2];
	WMButton *autB;
	WMButton *manB;
	WMButton *raisB[5];
	WMTextField *raisT;
	WMLabel *raisL;
	WMButton *ignB;
	WMButton *newB;
	WMButton *craisB;
	char raiseDelaySelected;
} WPrefsFocus;

void WPrefsCreateFocus(WPrefsFocus *focus, WMBox *column, WMFont *font);
void WPrefsLoadFocus(WPrefsFocus *focus);
void WPrefsStoreFocus(WPrefsFocus *focus);

#endif
