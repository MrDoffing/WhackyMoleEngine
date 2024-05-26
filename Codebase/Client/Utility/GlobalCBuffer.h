#pragma once
#include <SimpleDirectX.h>
// purpose of the buffer is to have global variables is shaders. 
// for now I can only think of time, but though this might be usefull going forward

struct GlobalCBufferData
{
	float time = 0;
	float mapHeight = 0;
	float2 padding;
};

class GlobalCBuffer
{
private:
	ConstantBuffer<GlobalCBufferData> m_cb;

	void updateBuffer();
public:
	GlobalCBuffer();
	void setTime(float time);
	void update(float dt);
	void setMapHeight(float MapHeight);
};

