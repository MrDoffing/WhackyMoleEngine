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
}

SoundOcclusion::SoundOcclusion()
{
	AudioController::getInstance()->setSoundOcclusion(this);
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
