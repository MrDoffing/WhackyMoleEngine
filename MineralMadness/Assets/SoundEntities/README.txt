
Latest Update: 24 july 2024

########################
 ---    Overview    ---
########################

Sound Entity Description (SED) is a property container
which describes how and which sound will be played. 
It exists to enable runtime modification of sound behaviour.

Features:
* Set volume (per sound item)
* Set pitch (per sound item)
* Set random pitch at each play call (value between min and max)
* Set attenuation function
* Set culling threshold (when to ignore audio)
* Play varying sounds at each play call
* Enable/disable looping behaviour

The SED are stored as JSON files and the format of these files will
be described in the next section.

########################
 ---     Format     ---
########################

Types:
<float> : A floating point value.
<string> : Arbitrary text.
<array> { ... } : json array of object. '...' describes content of elements.
<attenuationFunc> : <String> as either ["Linear", "Exponential", "NegativeExponential", "CustomNegativeExponetial"]

### JSON FORMAT BEGIN ###

isLooping : <float>

effect : 
	null
	OR
	{
		attenuation : {
			func : <attenuationFunc>
			rolloff : <float>
			offset : <offset>
		}
		clamp : 
			null
			OR
			{
				max : <float>
				min : <float>
				maxEnd : <float>
				minStart : <float>
			}
		muffle : {
			minVolume : <float>
			minPitch : <float>
		}
	}

culling :
	null
	OR
	{
		threshold : <float>
	}

timeOffset : <float>

items : 
	null
	OR
	<array> {
		sound : <string>
		volume : <float>
		pitch : 
			<float>
			OR
			{
				min : <float>,
				max : <float>
			}
	}

### JSON FORMAT END ###