#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class EnvironmentalAudioManager : public EffectMixer
{
private:
	
	Scene* m_scene = nullptr;

	void updateObstruction(SoundInstance& instance);
	float getMean(const std::vector<float>& data);
	void omitSamplers(std::vector<float>& distances, std::vector<float3>& lines, std::vector<float3>& omittedLines, float mean);
	void createSampelingSphere(unsigned int nrOfSamplers);
	void updateReverb();

	unsigned int m_nrOfSamplers = 25;
	double m_reverbUpdateTimer = 0.0, m_reverbUpdateTime = 0.25;
	double m_occlusionUpdateTime = 0.5;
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

	void update(double dt) override;
	void updateEnviormentData(SoundInstance& instance) override;
	void setScene(Scene* scene);

	void imgui_properties();
};

