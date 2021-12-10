#include "pch.h"
#include "EnvironmentalAudioManager.h"
#include "Graphics.h"

void EnvironmentalAudioManager::updateObstruction(std::shared_ptr<SoundData> data)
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

float EnvironmentalAudioManager::getAngle(float3 vec1, float3 vec2)
{
	return acosf( vec1.Dot(vec2) / (vec1.Length() * vec2.Length()) );
}

void EnvironmentalAudioManager::createSampelingSphere(unsigned int horizontalLines, unsigned int verticalLines)
{
	/*m_samplingVectors.push_back(float3(1.0f, 0.0f, 0.0f));
	m_samplingVectors.push_back(float3(0.0f, 1.0f, 0.0f));
	m_samplingVectors.push_back(float3(0.0f, 0.0f, 1.0f));
	m_samplingVectors.push_back(float3(-1.0f, 0.0f, 0.0f));
	m_samplingVectors.push_back(float3(0.0f, -1.0f, 0.0f));
	m_samplingVectors.push_back(float3(0.0f, 0.0f, -1.0f));*/

	float3 position;
	
	horizontalLines++;
	for (unsigned int i = 0; i < horizontalLines +1; i++)
	{
		for (unsigned int j = 0; j < verticalLines; j++)
		{
			position.x = sinf(DirectX::XM_PI * i / horizontalLines) * cosf(DirectX::XM_2PI * j / verticalLines);
			position.y = cosf(DirectX::XM_PI * i / horizontalLines);
			position.z = sinf(DirectX::XM_PI * i / horizontalLines) * sinf(DirectX::XM_2PI * j / verticalLines);

			m_samplingVectors.push_back(position);
		}
	}
}

void EnvironmentalAudioManager::updateReverb()
{
	float3 listenerPos = AudioController::getInstance()->getListenerPosition();
	m_lastPlayerPos = listenerPos;

	float3 intersectionPos, intersectionNormal;
	float distance1 = 30/*, distance2 = 30*/;

	//std::vector<float> distances;
	m_distances.clear();
	std::vector<float3> intersectionPositions, intersectionNormals;
	std::vector<float> angles;

	//for (unsigned int i = 0; i < samplingVectors.size(); i += 2)
	//{
	//	m_mc->raycast(listenerPos, samplingVectors[i], distance1, intersectionPos, intersectionNormal);
	//	intersectionNormals.push_back(intersectionNormal);
	//	intersectionPositions.push_back(intersectionPos);

	//	m_mc->raycast(listenerPos, samplingVectors[i+1], distance2, intersectionPos, intersectionNormal);
	//	intersectionNormals.push_back(intersectionNormal);
	//	intersectionPositions.push_back(intersectionPos);

	//	//dis[i] = distance1;
	//	//dis[i+1] = distance2;
	//	distances.push_back(distance1 + distance2);
	//	distance1 = 30;
	//	distance2 = 30;
	//}
	
	for (unsigned int i = 0; i < m_samplingVectors.size(); i++)
	{
		m_mc->raycast(listenerPos, m_samplingVectors[i], distance1, intersectionPos, intersectionNormal);
		intersectionNormals.push_back(intersectionNormal);
		intersectionPositions.push_back(intersectionPos);

		angles.push_back(getAngle(m_samplingVectors[i], intersectionNormal));
		m_distances.push_back(distance1);
		distance1 = 30;
	}

	float avgDistance = 0;
	for (unsigned int i = 0; i < m_distances.size(); i++)
		avgDistance += m_distances[i];
	avgDistance /= m_distances.size();

	float avgAngle = 0;
	for (unsigned int i = 0; i < angles.size(); i++)
		avgAngle += angles[i];
	avgAngle /= angles.size();

	/*float avg = 0;
	for (int i = 0; i < 6; i++)
		avg += dis[i];
	avg /= 6;*/
	
	std::cout << avgDistance << " " << avgAngle << /*" " << avg <<*/ "      " << listenerPos.x << " " << listenerPos.y << " " << listenerPos.z << std::endl;
	m_intersecPos = intersectionPositions;

	float decayTime = Map(avgDistance, 0.0f, 30.0f, 0.1f, 20.0f);
	setReverbVariable(decayTime);
}

EnvironmentalAudioManager::EnvironmentalAudioManager()
{
	AudioController::getInstance()->setEffectMixer(this);

	createSampelingSphere(4, 8);
}

EnvironmentalAudioManager::~EnvironmentalAudioManager()
{
	AudioController::getInstance()->setEffectMixer(nullptr);
}

void EnvironmentalAudioManager::update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist)
{
	if (m_mc == nullptr)
		return;

	time += dt;
	if (time > 0.25)
	{
		updateReverb();
		time -= 0.25;
	}

	for (unsigned int i = 0; i < m_drawIntersecPos.size(); i++)
	{
		Graphics::getInstance()->debugDraw_line(m_playerDrawPos, m_drawIntersecPos[i], float3(0.0f, 1.0f, 0.0f));
	}

	ALenum state;
	for (unsigned int i = 0; i < playlist.size(); i++)
	{
		alGetSourcei(playlist[i]->source, AL_SOURCE_STATE, &state);

		if (playlist[i]->effectsEnabled && (state == AL_PLAYING || playlist[i]->startPlaying))
		{
			updateObstruction(playlist[i]);
			setSoundOutput(playlist[i]->source, 0, 0);
		}
	}
}

void EnvironmentalAudioManager::setTerrain(std::shared_ptr<MarchingCubeHandler> mc)
{
	m_mc = mc;
}

void EnvironmentalAudioManager::imgui_properties()
{
	//ImGui::Text("%f %f %f %f %f %f", dis[0], dis[1], dis[2], dis[3], dis[4], dis[5]);

	//ImGui::Text("X: %f %f", m_distances[0], m_distances[1]);
	//ImGui::Text("Y: %f %f", m_distances[2], m_distances[3]);
	//ImGui::Text("Z: %f %f", m_distances[4], m_distances[5]);

	if (ImGui::Button("Draw lines"))
	{
		m_playerDrawPos = m_lastPlayerPos;
		m_drawIntersecPos = m_intersecPos;
	}
}
