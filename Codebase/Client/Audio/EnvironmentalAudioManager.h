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

	unsigned int m_horizontalLines = 3, m_verticalLines = 3;
	double m_reverbUpdateTimer = 0.0;
	std::vector<float3> m_samplingVectors;

	// Debug ImGui and draw
	float m_meanDistance = 0.0f, m_meanReflectAngle = 0.0f, m_mad = 0.0f;
	bool m_captureValues = false;
	float3 m_listenerPos;
	std::vector<float3> m_intersecPositions;

public:
	EnvironmentalAudioManager();
	~EnvironmentalAudioManager();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;

	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
	void imgui_properties();
};

