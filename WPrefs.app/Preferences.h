#ifndef WPREFS_PREFERENCES_H
#define WPREFS_PREFERENCES_H

typedef struct WPrefsMiscPreferences WPrefsMiscPreferences;

WPrefsMiscPreferences *WPrefsCreateMiscPreferences(WMBox *left, WMBox *right, WMFont *font);
void WPrefsLoadMiscPreferences(WPrefsMiscPreferences *preferences);
void WPrefsStoreMiscPreferences(WPrefsMiscPreferences *preferences);

#endif
