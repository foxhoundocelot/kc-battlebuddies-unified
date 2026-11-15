// ========================================================================================
// FEATURE :: features/boombox_state.h     (variables only — logic is features/boombox.h)
// MP3 / radio-screensaver state. Always declared so the OLED face module compiles for
// every creature; it only DOES anything when FEATURE_BOOMBOX is 1.
// ========================================================================================
#pragma once

int displayOverrideMode = 0;     // 0 auto | 1 face | 2 tape | 3 LED meters | 4 spectrum | 5 VU needles
bool inMP3Mode = false;
bool isAudioPaused = false;
String trackList[50];
int totalTracks = 0;
int currentTrackIndex = 0;
String currentTrackName = "";
bool isHiding = false;           // hiding in radio mode until the mic hears a tap
uint32_t ambientMicLevel = 0;
