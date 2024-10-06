#pragma once
#include "AttenuationFunctions.h"

#define SOUND_ENTITY_ENDIAN "json"

namespace AttenuationFunc {
	enum Enum {
		Linear,
		Exponential,
		NegativeExponential,
		CustomNegativeExponential,
		LENGTH
	};
	static const std::array<std::string, AttenuationFunc::LENGTH> AttenuationFuncString = {
		"Linear",
		"Exponential",
		"NegativeExponential",
		"CustomNegativeExponential"
	};
	static const std::array<AttenuationFunction, AttenuationFunc::LENGTH> AttenuationFuncMethods = {
		linearAttenuation, exponentialAttenuation, negativeExponentialAttenuation, customNegativeExponentialAttenuation
	};
	inline std::string AsString(Enum e) { return AttenuationFuncString[(int)e]; }
	inline AttenuationFunction AsMethod(Enum e) { return AttenuationFuncMethods[(int)e]; }
	inline Enum AsEnum(std::string str) {
		auto iter = std::find(AttenuationFuncString.begin(), AttenuationFuncString.end(), str); // find iterator
		return (iter == AttenuationFuncString.end() ? AttenuationFunc::NegativeExponential : (AttenuationFunc::Enum)(iter - AttenuationFuncString.begin()));
	}
};

struct SoundEntityDesc {
	bool m_looping = false; // looping will start new sound effect after 

	struct EffectDesc {
		bool m_enabled = false;
		struct AttenuationDesc {
			AttenuationFunc::Enum m_func = AttenuationFunc::NegativeExponential;
			float m_rolloff = 0.f;
			float m_offset = 0.f;
			struct ClampDesc {
				bool m_enabled = false;
				float m_max = 1.f;
				float m_min = 0.f;
				float m_maxEnd = 0.0f;
				float m_minStart = 100.f;
			} m_clamp;
		} m_attenuation;
		struct MuffleDesc {
			float m_minVolume = 0.f;
			float m_minPitch = 1.f;
		} m_muffle;
	} m_effect;
	struct CullingDesc {
		bool m_enabled = true;
		float m_threshold = 0.01f;
	} m_culling;
	float m_timeOffset = 0.f;

	struct Item {
		std::string m_soundPath;
		float2 m_pitchRange = float2(1, 1);
		float m_volume = 1.f;
	};
	std::vector<Item> m_items;

	// Temporary edit variables
	int m_selected_item = -1;

	void read(std::ifstream& file);
	void write(std::ofstream& file);
	bool read(std::string path);
	bool write(std::string path);

	std::string asJsonString() const;

	void imgui_edit();

};