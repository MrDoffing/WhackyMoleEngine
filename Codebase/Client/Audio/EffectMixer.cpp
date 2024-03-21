#include "pch.h"
#include "EffectMixer.h"
#include "ErrorLogger.h"
#include "AudioDebug.h"

EffectMixer::EffectMixer()
{
	// Load in OpenALs extention functions
	alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alGenAuxiliaryEffectSlots");
	alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alDeleteAuxiliaryEffectSlots");
	alIsAuxiliaryEffectSlot = (LPALISAUXILIARYEFFECTSLOT)alCallReturn(alGetProcAddress, "alIsAuxiliaryEffectSlot");
	alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alCallReturn(alGetProcAddress, "alAuxiliaryEffectSloti");

	alGenEffects = (LPALGENEFFECTS)alCallReturn(alGetProcAddress, "alGenEffects");
	alDeleteEffects = (LPALDELETEEFFECTS)alCallReturn(alGetProcAddress, "alDeleteEffects");
	alIsEffect = (LPALISEFFECT)alCallReturn(alGetProcAddress, "alIsEffect");
	alEffecti = (LPALEFFECTI)alCallReturn(alGetProcAddress, "alEffecti");
	alEffectf = (LPALEFFECTF)alCallReturn(alGetProcAddress, "alEffectf");

	alGenFilters = (LPALGENFILTERS)alCallReturn(alGetProcAddress, "alGenFilters");
	alDeleteFilters = (LPALDELETEFILTERS)alCallReturn(alGetProcAddress, "alGenFilters");
	alIsFilter = (LPALISFILTER)alCallReturn(alGetProcAddress, "alIsFilter");
	alFilteri = (LPALFILTERI)alCallReturn(alGetProcAddress, "alFilteri");
	alFilterf = (LPALFILTERF)alCallReturn(alGetProcAddress, "alFilterf");
}

EffectMixer::~EffectMixer()
{
}

void EffectMixer::init(ALCdevice* audioDevice, ALuint effectSlot, ALuint effect)
{
	ALCboolean result = alcCallReturn(audioDevice, alcIsExtensionPresent, audioDevice, "ALC_EXT_EFX");
	if (result == AL_FALSE)
		ErrorLogger::logError("(EffectMixer) Audio device does not suport EFX audio, special audio effects disabled");
	else
	{
		m_effectsEnabled = true;

		m_effectSlot = effectSlot;
		m_effect = effect;

		if (alCall(alEffecti, m_effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB))
			ErrorLogger::logError("(EffectMixer) Reverb Effect not supported");

		alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
	}
}

void EffectMixer::setSoundOutput(ALuint source, unsigned int soundOutput, unsigned int effectInput)
{
	if (m_effectsEnabled)
		alCall(alSource3i, source, AL_AUXILIARY_SEND_FILTER, m_effectSlot, 0, AL_FILTER_NULL);
}

void EffectMixer::setReverbVariable(float value, int variableIndex)
{
	value = Clamp<float>(value, m_ranges[variableIndex - 1][0], m_ranges[variableIndex - 1][1]);
	alCall(alEffectf, m_effect, variableIndex, value);
}

void EffectMixer::updateReverbEffect()
{
	alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
}

void EffectMixer::setReverbProperties()
{
	alCall(alEffectf, m_effect, AL_REVERB_DENSITY, m_values[0]);
	alCall(alEffectf, m_effect, AL_REVERB_DIFFUSION, m_values[1]);
	alCall(alEffectf, m_effect, AL_REVERB_GAIN, m_values[2]);
	alCall(alEffectf, m_effect, AL_REVERB_GAINHF, m_values[3]);
	alCall(alEffectf, m_effect, AL_REVERB_DECAY_TIME, m_values[4]);
	alCall(alEffectf, m_effect, AL_REVERB_DECAY_HFRATIO, m_values[5]);
	alCall(alEffectf, m_effect, AL_REVERB_REFLECTIONS_GAIN, m_values[6]);
	alCall(alEffectf, m_effect, AL_REVERB_REFLECTIONS_DELAY, m_values[7]);
	alCall(alEffectf, m_effect, AL_REVERB_LATE_REVERB_GAIN, m_values[8]);
	alCall(alEffectf, m_effect, AL_REVERB_LATE_REVERB_DELAY, m_values[9]);
	alCall(alEffectf, m_effect, AL_REVERB_AIR_ABSORPTION_GAINHF, m_values[10]);
	alCall(alEffectf, m_effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, m_values[11]);
	alCall(alEffecti, m_effect, AL_REVERB_DECAY_HFLIMIT, m_DecayHFLimit);

	alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
}



void EffectMixer::update(double dt)
{
}

void EffectMixer::updateEnviormentData(SoundInstance& instance)
{
}