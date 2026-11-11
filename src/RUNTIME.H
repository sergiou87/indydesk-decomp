#ifndef RUNTIME_H
#define RUNTIME_H

#include "ENTITYVW.H"
#include "BMPLIFE.H"
#include "WINGAPI.H"

// Shared MCI/WaveMix state is defined by the view module in DESKVIEW.CPP.
extern const char *MusicDeviceAliases[MCI_DEVICE_COUNT];
extern WORD MusicDeviceOpen[MCI_DEVICE_COUNT];
extern LPMIXWAVE LoadedWaves[WAVE_SLOT_COUNT];

#endif
