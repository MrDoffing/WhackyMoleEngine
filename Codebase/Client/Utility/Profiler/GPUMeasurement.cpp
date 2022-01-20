#include "pch.h"
#include "GPUMeasurement.h"
#include "Graphics.h"

bool GPUMeasurement::createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType)
{
	ID3D11Device* device = Graphics::getDevice();

	D3D11_QUERY_DESC desc;
	desc.MiscFlags = 0;
	desc.Query = queryType;// D3D11_QUERY_TIMESTAMP / D3D11_QUERY_TIMESTAMP_DISJOINT

	HRESULT res = device->CreateQuery(&desc, queryBuffer);
	if (res != S_OK)
		return false;
	return true;
}

std::string GPUMeasurement::getIdentifier() const
{
	return m_identifier;
}

size_t GPUMeasurement::getFrameCount() const
{
	return m_frameCount;
}

double GPUMeasurement::getAverageMeasurement() const
{
	return m_frameAccumulation / m_frameCount;
}

double GPUMeasurement::getHighMeasurement() const
{
	return m_highFrame;
}

double GPUMeasurement::getLowMeasurement() const
{
	return m_lowFrame;
}

size_t GPUMeasurement::getQueryQueueSize() const
{
	return m_queries.size();
}

void GPUMeasurement::update(double dt)
{
	while (!m_queries.empty() && m_queries.front().ready)
	{
		TimeMeasurement& measurement = m_queries.front();
		if (measurement.disjointQuery.Get())
		{
			HRESULT hr = Graphics3D::GetData(measurement.disjointQuery.Get(), &measurement.disjointData, sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);
			if (hr == S_OK)
				measurement.disjointQuery.Reset();
		}
		if (measurement.beforeQuery.Get())
		{
			HRESULT hr = Graphics3D::GetData(measurement.beforeQuery.Get(), &measurement.beforeData, sizeof(UINT64), 0);
			if (hr == S_OK)
				measurement.beforeQuery.Reset();
		}
		if (measurement.afterQuery.Get())
		{
			HRESULT hr = Graphics3D::GetData(measurement.afterQuery.Get(), &measurement.afterData, sizeof(UINT64), 0);
			if (hr == S_OK)
				measurement.afterQuery.Reset();
		}

		if (measurement.disjointQuery.Get() == nullptr &&
			measurement.beforeQuery.Get() == nullptr &&
			measurement.afterQuery.Get() == nullptr)
		{
			// calc time
			if (!measurement.disjointData.Disjoint) // if valid
			{
				double time = (double)(measurement.afterData - measurement.beforeData) / measurement.disjointData.Frequency; // microseconds

				if (m_frameCount == 0)
					m_highFrame = time, m_lowFrame = time;
				else
					m_highFrame = max(m_highFrame, time), m_lowFrame = min(m_lowFrame, time);
				m_frameAccumulation += time;
				m_frameCount++;
			}
			// remove
			m_queries.pop();
		}
		else
			break; // stop checking queries
	}
}

void GPUMeasurement::begin()
{
	// create queries
	m_queries.push(TimeMeasurement());
	m_queries.back().create();

	// begin measure
	m_queries.back().begin();
}

void GPUMeasurement::end()
{
	if (!m_queries.empty())
	{
		m_queries.back().end();
		m_framesQueried++;
	}
}

void GPUMeasurement::flushPreviousMeasurements()
{
	m_frameAccumulation = 0;
	m_frameCount = 0;
	m_highFrame = 0;
	m_lowFrame = 0;
}

void GPUMeasurement::clear()
{
	m_frameAccumulation = 0;
	m_frameCount = 0;
	m_highFrame = 0;
	m_lowFrame = 0;

	while (!m_queries.empty())
		m_queries.pop();
}

GPUMeasurement::GPUMeasurement(std::string _name)
{
	m_identifier = _name;
}

void GPUMeasurement::TimeMeasurement::begin()
{
	Graphics3D::Begin(disjointQuery.Get());
	Graphics3D::End(beforeQuery.Get());
}

void GPUMeasurement::TimeMeasurement::end()
{
	Graphics3D::End(afterQuery.Get());
	Graphics3D::End(disjointQuery.Get());
	ready = true;
}

void GPUMeasurement::TimeMeasurement::create()
{
	createTimestampQuery(disjointQuery.ReleaseAndGetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
	createTimestampQuery(beforeQuery.ReleaseAndGetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
	createTimestampQuery(afterQuery.ReleaseAndGetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
}
