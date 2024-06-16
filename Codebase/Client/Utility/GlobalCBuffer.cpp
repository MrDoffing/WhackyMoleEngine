#include "pch.h"
#include "GlobalCBuffer.h"

void GlobalCBuffer::updateBuffer()
{
	m_cb.updateBuffer();
}

GlobalCBuffer::GlobalCBuffer()
{
	m_cb.init();

	m_cb.time = 0.f;

	m_cb.bindVS(13); // bind to last cbuffer slot
	m_cb.bindGS(13); // bind to last cbuffer slot
	m_cb.bindPS(13); // bind to last cbuffer slot
}

void GlobalCBuffer::setTime(float time)
{
	m_cb.time = time;	
}

void GlobalCBuffer::update(double dt)
{
	m_cb.time += (float)dt;
	updateBuffer();
}

void GlobalCBuffer::setMapHeight(float mapHeight)
{
	m_cb.mapHeight = mapHeight;
}

float4& GlobalCBuffer::getTest()
{
	return m_cb.test;
}
