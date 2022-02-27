#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class EnvironmentalAudioManager : public EffectMixer
{
private:
	std::shared_ptr<MarchingCubeHandler> m_mc;

	void updateObstruction(std::shared_ptr<SoundData> data);
	float getMean(const std::vector<float>& data);
	void omitSamplers(std::vector<float>& distances, std::vector<float3>& lines, std::vector<float3>& omittedLines, float mean);
	void createSampelingSphere(unsigned int horizontalLines, unsigned int verticalLines);
	void updateReverb();

	bool m_lowMad = false;
	unsigned int m_horizontalLines = 4, m_verticalLines = 4;
	double m_reverbUpdateTimer = 0.0, m_updateTime = 0.25;
	std::vector<float3> m_samplingVectors;

	// Debug draw and ImGui
	float m_oldMeanDistance = 0.0f;
	float m_meanDistance = 0.0f;
	bool m_captureValues = false;
	float3 m_listenerPos;
	std::vector<float3> m_lines;
	std::vector<float3> m_omittedLines;

public:
	EnvironmentalAudioManager();
	~EnvironmentalAudioManager();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;

	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
	void imgui_properties();
};

