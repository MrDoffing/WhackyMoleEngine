#include "pch.h"
#include "EffectMixer.h"
#include "ErrorLogger.h"
#include "AudioErrorLogger.h"

EffectMixer::EffectMixer()
{
	// Load in OpenALs extention functions
	//alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
	alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alGenAuxiliaryEffectSlots");
	//alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alDeleteAuxiliaryEffectSlots");
	//alIsAuxiliaryEffectSlot = (LPALISAUXILIARYEFFECTSLOT)alGetProcAddress("alIsAuxiliaryEffectSlot");
	alIsAuxiliaryEffectSlot = (LPALISAUXILIARYEFFECTSLOT)alCallReturn(alGetProcAddress, "alIsAuxiliaryEffectSlot");
	//alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");
	alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alCallReturn(alGetProcAddress, "alAuxiliaryEffectSloti");

	//alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
	alGenEffects = (LPALGENEFFECTS)alCallReturn(alGetProcAddress, "alGenEffects");
	//alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
	alDeleteEffects = (LPALDELETEEFFECTS)alCallReturn(alGetProcAddress, "alDeleteEffects");
	//alIsEffect = (LPALISEFFECT)alGetProcAddress("alIsEffect");
	alIsEffect = (LPALISEFFECT)alCallReturn(alGetProcAddress, "alIsEffect");
	//alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
	alEffecti = (LPALEFFECTI)alCallReturn(alGetProcAddress, "alEffecti");
	//alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");
	alEffectf = (LPALEFFECTF)alCallReturn(alGetProcAddress, "alEffectf");

	//alGenFilters = (LPALGENFILTERS)alGetProcAddress("alGenFilters");
	alGenFilters = (LPALGENFILTERS)alCallReturn(alGetProcAddress, "alGenFilters");
	//alDeleteFilters = (LPALDELETEFILTERS)alGetProcAddress("alGenFilters");
	alDeleteFilters = (LPALDELETEFILTERS)alCallReturn(alGetProcAddress, "alGenFilters");
	//alIsFilter = (LPALISFILTER)alGetProcAddress("alIsFilter");
	alIsFilter = (LPALISFILTER)alCallReturn(alGetProcAddress, "alIsFilter");
	//alFilteri = (LPALFILTERI)alGetProcAddress("alFilteri");
	alFilteri = (LPALFILTERI)alCallReturn(alGetProcAddress, "alFilteri");
	//alFilterf = (LPALFILTERF)alGetProcAddress("alFilterf");
	alFilterf = (LPALFILTERF)alCallReturn(alGetProcAddress, "alFilterf");
}

EffectMixer::~EffectMixer()
{
}

void EffectMixer::init(ALCdevice* audioDevice, ALuint effectSlot, ALuint effect)
{
	ALCboolean result = alcCallReturn(audioDevice, alcIsExtensionPresent, audioDevice, "ALC_EXT_EFX");
	//if (alcIsExtensionPresent(audioDevice, "ALC_EXT_EFX") == AL_FALSE)
	if (result == AL_FALSE)
		ErrorLogger::logError("(EffectMixer) Audio device does not suport EFX audio, special audio effects disabled");
	else
	{
		m_effectsEnabled = true;

		m_effectSlot = effectSlot;
		m_effect = effect;

		//alEffecti(m_effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
		//if (alGetError() != AL_NO_ERROR)
		if (alCall(alEffecti, m_effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB))
			ErrorLogger::logError("(EffectMixer) Reverb Effect not supported");

		//alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
		//alGetError();
		alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
	}
}

void EffectMixer::setSoundOutput(ALuint source, unsigned int soundOutput, unsigned int effectInput)
{
	if (m_effectsEnabled)
		//alSource3i(source, AL_AUXILIARY_SEND_FILTER, m_effectSlot, 0, AL_FILTER_NULL);
		alCall(alSource3i, source, AL_AUXILIARY_SEND_FILTER, m_effectSlot, 0, AL_FILTER_NULL);
}

void EffectMixer::setReverbVariable(float value, int variableIndex)
{
	value = Clamp<float>(value, m_ranges[variableIndex - 1][0], m_ranges[variableIndex - 1][1]);
	//alEffectf(m_effect, variableIndex, value);
	alCall(alEffectf, m_effect, variableIndex, value);
}

void EffectMixer::updateReverbEffect()
{
	//alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
	alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
}

void EffectMixer::setReverbProperties()
{
	//alEffectf(m_effect, AL_REVERB_DENSITY, m_values[0]);
	alCall(alEffectf, m_effect, AL_REVERB_DENSITY, m_values[0]);
	//alEffectf(m_effect, AL_REVERB_DIFFUSION, m_values[1]);
	alCall(alEffectf, m_effect, AL_REVERB_DIFFUSION, m_values[1]);
	//alEffectf(m_effect, AL_REVERB_GAIN, m_values[2]);
	alCall(alEffectf, m_effect, AL_REVERB_GAIN, m_values[2]);
	//alEffectf(m_effect, AL_REVERB_GAINHF, m_values[3]);
	alCall(alEffectf, m_effect, AL_REVERB_GAINHF, m_values[3]);
	//alEffectf(m_effect, AL_REVERB_DECAY_TIME, m_values[4]);
	alCall(alEffectf, m_effect, AL_REVERB_DECAY_TIME, m_values[4]);
	//alEffectf(m_effect, AL_REVERB_DECAY_HFRATIO, m_values[5]);
	alCall(alEffectf, m_effect, AL_REVERB_DECAY_HFRATIO, m_values[5]);
	//alEffectf(m_effect, AL_REVERB_REFLECTIONS_GAIN, m_values[6]);
	alCall(alEffectf, m_effect, AL_REVERB_REFLECTIONS_GAIN, m_values[6]);
	//alEffectf(m_effect, AL_REVERB_REFLECTIONS_DELAY, m_values[7]);
	alCall(alEffectf, m_effect, AL_REVERB_REFLECTIONS_DELAY, m_values[7]);
	//alEffectf(m_effect, AL_REVERB_LATE_REVERB_GAIN, m_values[8]);
	alCall(alEffectf, m_effect, AL_REVERB_LATE_REVERB_GAIN, m_values[8]);
	//alEffectf(m_effect, AL_REVERB_LATE_REVERB_DELAY, m_values[9]);
	alCall(alEffectf, m_effect, AL_REVERB_LATE_REVERB_DELAY, m_values[9]);
	//alEffectf(m_effect, AL_REVERB_AIR_ABSORPTION_GAINHF, m_values[10]);
	alCall(alEffectf, m_effect, AL_REVERB_AIR_ABSORPTION_GAINHF, m_values[10]);
	//alEffectf(m_effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, m_values[11]);
	alCall(alEffectf, m_effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, m_values[11]);
	//alEffecti(m_effect, AL_REVERB_DECAY_HFLIMIT, m_DecayHFLimit);
	alCall(alEffecti, m_effect, AL_REVERB_DECAY_HFLIMIT, m_DecayHFLimit);

	//alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
	alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
}