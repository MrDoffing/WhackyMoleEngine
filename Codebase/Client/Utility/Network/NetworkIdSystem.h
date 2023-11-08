#pragma once

class NetworkIdSystem {
public:
	static const UINT64 MaxUInt64 = 0xffffffffffffffff; // 8-bytes max
	static const UINT64 MaxSamples = 100000;
	static const UINT64 SampleRange = MaxUInt64 / MaxSamples;

private:
	// RangeId Storage
	UINT64 m_rangeIdCounter = 0;
	bool m_counterFull = false; // true if counter cant reserve more ids.
	std::queue<UINT64> m_freeRangeIds;
public:
	UINT64 allocRangeId();
	void freeRangeId(UINT64 rangeId);
};

class NetworkIdGenerator {
private:
	bool m_initialized = false;
	UINT64 m_networkRangeId = 0;
	UINT64 m_idMax = 0; // maximum id (hopefully never reaches this id)
	UINT64 m_idMin = 0; // minimum id
	UINT64 m_idCounter = 0;
	bool m_counterFull = false; // true if counter cant reserve more ids.
	std::queue<UINT64> m_freeIds;

	void assertInit() const;

public:
	UINT64 getNetworkRangeId() const;
	UINT64 allocId();
	void freeId(UINT64 id);

	void initialize(UINT64 networkRangeId);
	bool isInitialized() const;

	NetworkIdGenerator();
};
