#include "pch.h"
#include "EnvironmentalAudioManager.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Scene.h"
#include "ImpenetrableBox.h"

void EnvironmentalAudioManager::updateObstruction(std::shared_ptr<SoundData> data)
{
	float3 listenerPos, soundPos;
	listenerPos = AudioController::getInstance()->getListenerPosition();
	//alGetSource3f(data->source, AL_POSITION, &soundPos.x, &soundPos.y, &soundPos.z);
	alCall(alGetSource3f, data->source, AL_POSITION, &soundPos.x, &soundPos.y, &soundPos.z);
	soundPos.z = -soundPos.z;

	ALint relative = 0;
	//alGetSourcei(data->source, AL_SOURCE_RELATIVE, &relative);
	alCall(alGetSourcei, data->source, AL_SOURCE_RELATIVE, &relative);

	if (relative)
		soundPos += listenerPos;

	float obstruction = m_scene->m_mc->measureWallThickness(listenerPos, soundPos);
	data->obstruction = obstruction;
}

float EnvironmentalAudioManager::getMean(const std::vector<float>& data)
{
	float mean = 0;
	for (unsigned int i = 0; i < data.size(); i++)
		mean += data[i];
	mean /= data.size();

	return mean;
}

void EnvironmentalAudioManager::omitSamplers(std::vector<float>& distances, std::vector<float3>& lines, std::vector<float3>& omittedLines, float mean)
{
	for (unsigned int i = 0; i < lines.size(); i++)
	{
		if (distances[i] > 3 * mean)
		{
			omittedLines.push_back(lines[i]);
			lines.erase(lines.begin() + i);
			distances.erase(distances.begin() + i);
			i--;
		}
	}
}

void EnvironmentalAudioManager::createSampelingSphere(unsigned int nrOfSamplers)
{
	/*
	*  This function uses Golden Section Spiral to place point evenly 
	*  distributed on a sphere around the player.
	*/

	m_samplingVectors.clear();

	std::vector<float> phi, theta;
	float index = 0.0f, constVal = DirectX::XM_PI * (1 + sqrtf(5.0f));

	for (unsigned int i = 0; i < nrOfSamplers; i++)
	{
		index = i + 0.5f;
		phi.push_back(acosf(1 - 2 * index / nrOfSamplers));
		theta.push_back(constVal * index);
	}

	float3 sampler;

	for (unsigned int i = 0; i < nrOfSamplers; i++)
	{
		sampler.x = cosf(theta[i]) * sinf(phi[i]);
		sampler.y = sinf(theta[i]) * sinf(phi[i]);
		sampler.z = cosf(phi[i]);

		m_samplingVectors.push_back(sampler);
	}
}

void EnvironmentalAudioManager::updateReverb()
{
	float3 listenerPos = AudioController::getInstance()->getListenerPosition();

	float3 intersectionPos, intersectionNormal;
	float distance = 30;

	std::vector<float> distances;
	std::vector<float3> lines, omittedLines;

	const std::vector<std::shared_ptr<ImpenetrableBox>>& boxes = *m_scene->getGameObjects<ImpenetrableBox>();

	// Raycast to get information from the enviorment
	for (size_t i = 0; i < m_samplingVectors.size(); i++)
	{
		if (!m_scene->m_mc->raycast(listenerPos, m_samplingVectors[i], distance, intersectionPos, intersectionNormal))
		{
			// Ray did not hit the terrain check if it will hit the bedrock
			for (unsigned int j = 0u; j < boxes.size(); j++)
				if (boxes[j]->raycast(listenerPos, m_samplingVectors[i], distance, intersectionPos, intersectionNormal))
					break;
		}

		lines.push_back(intersectionPos);
		distances.push_back(distance);
		distance = 30;
	}

	float meanDistance = getMean(distances);

	// Remove bad samples
	omitSamplers(distances, lines, omittedLines, meanDistance);

	if (omittedLines.size() > 0)
	{
		m_oldMeanDistance = meanDistance;

		// Recalculate the means since some sampeling vectors where removed
		meanDistance = getMean(distances);
	}
	else
		m_oldMeanDistance = 0.0f;

	// Set reverb variables
	float decayTime = Map(meanDistance, 0.0f, 30.0f, 0.1f, 20.0f);
	setReverbVariable(decayTime, AL_REVERB_DECAY_TIME);
	updateReverbEffect();

	// Capture data for ImGui and Debugging
	if (m_captureValues)
	{
		m_listenerPos = listenerPos;
		m_lines = lines;
		m_omittedLines = omittedLines;
		m_captureValues = false;
	}

	m_meanDistance = meanDistance;
}

EnvironmentalAudioManager::EnvironmentalAudioManager()
{
	AudioController::getInstance()->setEffectMixer(this);

	createSampelingSphere(m_nrOfSamplers);
}

EnvironmentalAudioManager::~EnvironmentalAudioManager()
{
	AudioController::getInstance()->setEffectMixer(nullptr);
}

void EnvironmentalAudioManager::update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist)
{
	if (m_scene == nullptr)
		return;

	Profiler::start("Update dynamic reverb");
	m_reverbUpdateTimer += dt;
	if (m_reverbUpdateTimer > m_updateTime)
	{
		updateReverb();
		m_reverbUpdateTimer -= m_updateTime;
	}
	Profiler::stop();

	for (unsigned int i = 0; i < m_lines.size(); i++)
		Graphics::getInstance()->debugDraw_line(m_listenerPos, m_lines[i], float3(0.0f, 1.0f, 0.0f));
	for (unsigned int i = 0; i < m_omittedLines.size(); i++)
		Graphics::getInstance()->debugDraw_line(m_listenerPos, m_omittedLines[i], float3(1.0f, 0.0f, 0.0f));

	Profiler::start("Update Obstruction");
	ALenum state;
	for (unsigned int i = 0; i < playlist.size(); i++)
	{
		//alGetSourcei(playlist[i]->source, AL_SOURCE_STATE, &state);
		alCall(alGetSourcei, playlist[i]->source, AL_SOURCE_STATE, &state);

		if (playlist[i]->effectsEnabled && (state == AL_PLAYING || playlist[i]->startPlaying))
		{
			updateObstruction(playlist[i]);
			setSoundOutput(playlist[i]->source, 0, 0);
		}
	}
	Profiler::stop();
}

void EnvironmentalAudioManager::setScene(Scene* scene)
{
	m_scene = scene;
}

void EnvironmentalAudioManager::imgui_properties()
{
	static int nrOfSamplers = m_nrOfSamplers;
	static double inputUpdateTime = m_updateTime;

	ImGui::Text("Mean Distance: %f, old Mean Distance: %f", m_meanDistance, m_oldMeanDistance);

	if (ImGui::InputDouble("Reverb update timer", &inputUpdateTime, 0.01, 0.1))
		m_updateTime = Clamp<double>(inputUpdateTime, 0.0, 5.0);

	if (ImGui::InputInt("Number of samples", &nrOfSamplers, 1, 10))
		m_nrOfSamplers = Clamp<int>(nrOfSamplers, 0, 100);

	if (ImGui::Button("Set sampeling size"))
		createSampelingSphere(m_nrOfSamplers);

	if (ImGui::Button("Draw sampeling lines"))
		m_captureValues = true;
}
