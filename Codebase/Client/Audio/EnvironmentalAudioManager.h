#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class EnvironmentalAudioManager : public EffectMixer
{
private:
	/*struct line
	{
		float3 startPoint;
		float3 endPoint;
	};*/

	std::shared_ptr<MarchingCubeHandler> m_mc;

	void updateObstruction(std::shared_ptr<SoundData> data);
	float getAngle(float3 vec1, float3 vec2);
	float getMeanAbsoluteDeviation(const std::vector<float>& data, float mean);
	float getMean(const std::vector<float>& data);
	void createSampelingSphere(unsigned int horizontalLines, unsigned int verticalLines);
	void updateReverb();

	unsigned int m_horizontalLines = 4, m_verticalLines = 4;
	double m_reverbUpdateTimer = 0.0;
	std::vector<float3> m_samplingVectors;
	std::vector<float3> m_intersecPos;
	float3 m_lastPlayerPos;

	// Debug draw
	float3 m_playerDrawPos;
	std::vector<float3> m_drawIntersecPos;

public:
	EnvironmentalAudioManager();
	~EnvironmentalAudioManager();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;

	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
	void imgui_properties();
};

