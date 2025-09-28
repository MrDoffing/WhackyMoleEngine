#pragma once
#include <bitset>

class StateMachineGroup {
private:
	static constexpr int c_maxNrOfBits{ 64 };
	using Bits = std::bitset<c_maxNrOfBits>;

	Bits m_bits;
	Bits copy() const { return m_bits; }
public:
	StateMachineGroup() : m_bits(0) {}
	StateMachineGroup(UINT64 bits) : m_bits(bits) {}
	StateMachineGroup(Bits bits) : m_bits(bits) {}
	StateMachineGroup operator+(UINT64 bit) const { return { copy().set(bit) }; }
	StateMachineGroup operator+(StateMachineGroup group) const { return { m_bits | group.m_bits }; }
	StateMachineGroup operator-(UINT64 bit) const { return { copy().reset(bit) }; }
	StateMachineGroup operator-(StateMachineGroup group) const { return { m_bits & ~group.m_bits }; }
	StateMachineGroup& operator+=(UINT64 bit) { m_bits.set(bit); return *this; }
	StateMachineGroup& operator+=(StateMachineGroup group) { m_bits |= group.m_bits; return *this; }
	StateMachineGroup& operator-=(UINT64 bit) { m_bits.reset(bit); return *this; }
	StateMachineGroup& operator-=(StateMachineGroup group) { m_bits &= ~group.m_bits; return *this; }
	bool operator[](UINT64 bit) const { return m_bits[bit]; }

	void for_each_true(std::function<void(UINT64 bit)> func) const {
		for (int i = 0; i < m_bits.size(); ++i)
		{
			if (m_bits[i])
				func(i);
		}
	}
};

typedef UINT64 StateMachineModeId;
typedef UINT64 StateMachineEvent;

template<typename ModeData>
class StateMachine {
private:
	struct StateMachineTransition {
		StateMachineEvent m_event;
		StateMachineModeId m_target;
	};
	template<typename ModeData>
	struct StateMachineMode {
		ModeData m_data;
		std::vector<StateMachineTransition> m_transitions;
		StateMachineMode() {}
		StateMachineMode(const ModeData& data) : m_data(data) {}
	};
	std::vector<StateMachineMode<ModeData>> m_modes;
	StateMachineModeId m_activeModeId = 0;

public:
	void addTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent stateEvent);
	void addTransition(StateMachineGroup fromGroup, StateMachineModeId to, StateMachineEvent stateEvent);
	void triggerEvent(StateMachineEvent stateEvent);
	void setMode(StateMachineModeId to);

	void addMode(const ModeData& data);
	const ModeData& getModeData(StateMachineModeId modeId) const;

	virtual void onStateMachineTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent event) = 0;

};

template<typename ModeData>
inline void StateMachine<ModeData>::addTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent stateEvent)
{
	StateMachineMode<ModeData>& mode = m_modes[from];
	mode.m_transitions.push_back({ stateEvent, to });
}

template<typename ModeData>
inline void StateMachine<ModeData>::addTransition(StateMachineGroup fromGroup, StateMachineModeId to, StateMachineEvent stateEvent)
{
	fromGroup.for_each_true([this, to, stateEvent](StateMachineModeId id) {
		this->addTransition(id, to, stateEvent);
		});
}

template<typename ModeData>
inline void StateMachine<ModeData>::triggerEvent(StateMachineEvent stateEvent)
{
	const StateMachineMode<ModeData>& activeMode = m_modes[m_activeModeId];
	auto transitionIter = std::find_if(activeMode.m_transitions.begin(), activeMode.m_transitions.end(), [=](const StateMachineTransition& t) { return t.m_event == stateEvent; });
	if (transitionIter != activeMode.m_transitions.end()) {
		const StateMachineModeId preModeId = m_activeModeId;
		m_activeModeId = transitionIter->m_target;
		onStateMachineTransition(preModeId, transitionIter->m_target, stateEvent);
	}
}

template<typename ModeData>
inline void StateMachine<ModeData>::setMode(StateMachineModeId to)
{
	m_activeModeId = to;
}

template<typename ModeData>
inline void StateMachine<ModeData>::addMode(const ModeData& data)
{
	m_modes.push_back(StateMachineMode<ModeData>(data));
}

template<typename ModeData>
inline const ModeData& StateMachine<ModeData>::getModeData(StateMachineModeId modeId) const
{
	return m_modes[modeId].m_data;
}
