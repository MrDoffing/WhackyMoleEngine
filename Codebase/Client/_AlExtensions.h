#pragma once
#include <AL/alext.h>
#include <AL/efx.h>
#include <AL/efx-presets.h>

LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
LPALISAUXILIARYEFFECTSLOT alIsAuxiliaryEffectSlot = (LPALISAUXILIARYEFFECTSLOT)alGetProcAddress("alIsAuxiliaryEffectSlot");
LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");

LPALGENEFFECTS alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
LPALDELETEEFFECTS alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
LPALISEFFECT alIsEffect = (LPALISEFFECT)alGetProcAddress("alIsEffect");
LPALEFFECTI alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
LPALEFFECTF alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");

LPALGENFILTERS alGenFilters = (LPALGENFILTERS)alGetProcAddress("alGenFilters");
LPALDELETEFILTERS alDeleteFilters = (LPALDELETEFILTERS)alGetProcAddress("alGenFilters");
LPALISFILTER alIsFilter = (LPALISFILTER)alGetProcAddress("alIsFilter");
LPALFILTERI alFilteri = (LPALFILTERI)alGetProcAddress("alFilteri");
LPALFILTERF alFilterf = (LPALFILTERF)alGetProcAddress("alFilterf");