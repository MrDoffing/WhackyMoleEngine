#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class SoundOcclusion : public SoundOcclusionBase
{
private:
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

	std::shared_ptr<MarchingCubeHandler> m_mc;

	ALuint effectSlot = 0;
	ALuint effect = 0;

	const char* varNames[13] = {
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

	float ranges[12][2] = {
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
		// True false
	};

	float values[12] = {
		1.0f,
		1.0f,
		0.32f,
		0.89f,
		1.49f,
		0.83f,
		0.05f,
		0.007f,
		1.26f,
		0.011f,
		0.994f,
		0.0f
	};

	bool DecayHFLimit = true;


	void updateObstruction(std::shared_ptr<SoundData> data);
public:
	SoundOcclusion();
	~SoundOcclusion();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;
	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);

	void imgui_properties();
};

