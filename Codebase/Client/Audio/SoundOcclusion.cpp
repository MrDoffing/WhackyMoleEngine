#include "pch.h"
#include "SoundOcclusion.h"

void SoundOcclusion::updateObstruction(std::shared_ptr<SoundData> data)
{
	float3 listenerPos, soundPos;
	listenerPos = AudioController::getInstance()->getListenerPosition();
	alGetSource3f(data->source, AL_POSITION, &soundPos.x, &soundPos.y, &soundPos.z);
	soundPos.z = -soundPos.z;

	ALint relative = 0;
	alGetSourcei(data->source, AL_SOURCE_RELATIVE, &relative);

	if (relative)
		soundPos += listenerPos;

	float obstruction = m_mc->measureWallThickness(listenerPos, soundPos);
	data->obstruction = obstruction;

	alSource3i(data->source, AL_AUXILIARY_SEND_FILTER, effectSlot, 0, AL_FILTER_NULL);
}

SoundOcclusion::SoundOcclusion()
{
	alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
	alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	alIsAuxiliaryEffectSlot = (LPALISAUXILIARYEFFECTSLOT)alGetProcAddress("alIsAuxiliaryEffectSlot");
	alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");

	alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
	alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
	alIsEffect = (LPALISEFFECT)alGetProcAddress("alIsEffect");
	alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
	alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");

	alGenFilters = (LPALGENFILTERS)alGetProcAddress("alGenFilters");
	alDeleteFilters = (LPALDELETEFILTERS)alGetProcAddress("alGenFilters");
	alIsFilter = (LPALISFILTER)alGetProcAddress("alIsFilter");
	alFilteri = (LPALFILTERI)alGetProcAddress("alFilteri");
	alFilterf = (LPALFILTERF)alGetProcAddress("alFilterf");

	AudioController::getInstance()->setSoundOcclusion(this);

	alGenAuxiliaryEffectSlots(1, &effectSlot);
	alGenEffects(1, &effect);

	alGetError();
	alEffecti(effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
	if (alGetError() != AL_NO_ERROR)
		std::cout << "Reverb Effect not supported" << std::endl;
	else
	{
		std::cout << "Reverb Effect supported, setting params" << std::endl;
		alEffectf(effect, AL_REVERB_DECAY_TIME, 5.0f);
	}

	alAuxiliaryEffectSloti(effectSlot, AL_EFFECTSLOT_EFFECT, effect);
}

SoundOcclusion::~SoundOcclusion()
{
	AudioController::getInstance()->setSoundOcclusion(nullptr);
}

void SoundOcclusion::update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist)
{
	if (m_mc == nullptr)
		return;

	ALenum state;
	for (unsigned int i = 0; i < playlist.size(); i++)
	{
		alGetSourcei(playlist[i]->source, AL_SOURCE_STATE, &state);

		if (playlist[i]->occluionActive && (state == AL_PLAYING || playlist[i]->startPlaying))
			updateObstruction(playlist[i]);
	}
}

void SoundOcclusion::setTerrain(std::shared_ptr<MarchingCubeHandler> mc)
{
	m_mc = mc;
}

void SoundOcclusion::imgui_properties()
{
}
