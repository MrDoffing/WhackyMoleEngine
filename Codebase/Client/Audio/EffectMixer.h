#pragma once
#include "SoundData.h"
#include "SoundInstance.h"

// This class abstract OpenAL extension effect code
// and to prevent circular dependencies between
// AudioController and EnvironmentalAudioManager.
class EffectMixer
{
private:
	bool m_effectsEnabled = false;

	ALuint m_effectSlot = 0;
	ALuint m_effect = 0;

	const char* m_varNames[13] = {
	"Density",
	"Diffusion",
	"Gain",
	"GainHF",
	"Decay Time",
	"Decay HFRatio",
	"Reflections Gain",
	"Reflections Delay",
	"Late Reverb Gain",
	"Late Reverb Delay",
	"Air Absortion GainHF",
	"Room Rolloff Factor",
	"Decay HFLimit"
	};

	float m_ranges[12][2] = {
		{0.0f, 1.0f},
		{0.0f, 1.0f},
		{0.0f, 1.0f},
		{0.0f, 1.0f},
		{0.1f, 20.0f},
		{0.1f, 2.0f},
		{0.0f, 3.16f},
		{0.0f, 0.3f},
		{0.0f, 10.0f},
		{0.0f, 0.1f},
		{0.892f, 1.0f},
		{0.0f, 10.0f}
	};

	float m_values[12] = {
		1.0f,
		1.0f,
		0.32f,
		0.89f,
		2.0f,
		0.83f,
		0.05f,
		0.007f,
		1.26f,
		0.011f,
		0.994f,
		0.0f
	};

	bool m_DecayHFLimit = true;

protected:
	LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots;
	LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots;
	LPALISAUXILIARYEFFECTSLOT alIsAuxiliaryEffectSlot;
	LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti;

	LPALGENEFFECTS alGenEffects;
	LPALDELETEEFFECTS alDeleteEffects;
	LPALISEFFECT alIsEffect;
	LPALEFFECTI alEffecti;
	LPALEFFECTF alEffectf;

	LPALGENFILTERS alGenFilters;
	LPALDELETEFILTERS alDeleteFilters;
	LPALISFILTER alIsFilter;
	LPALFILTERI alFilteri;
	LPALFILTERF alFilterf;

	void setReverbProperties();
public:
	EffectMixer();
	~EffectMixer();
	void init(ALCdevice* audioDevice, ALuint effectSlot, ALuint effect);
	// Set a sound source to feed its output into an effect
	void setSoundOutput(ALuint source, unsigned int soundOutput, unsigned int effectInput);
	void setReverbVariable(float value, int variableIndex);
	void updateReverbEffect();

	virtual void update(double dt) = 0;
	virtual void updateEnviormentData(SoundInstance& instance) = 0;
};

