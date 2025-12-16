#ifndef __MATH_HLSLI__
#define __MATH_HLSLI__

#define E 2.71828182846
#define PI 3.14159265359f
#define HalfPI 1.570796327f

float3 normalMapping(float3 normal, float3 mappedNormal)
{
	// create change of basis matrix to transform the normal
    float3 tangent = normalize(mappedNormal - normal * dot(mappedNormal, normal));
    float3 bitangent = cross(normal, tangent);
    float3x3 tbn = float3x3(tangent, bitangent, normal);
    return mul(mappedNormal, tbn);
}

float map(float x, float min, float max, float newMin, float newMax)
{
    float norm = (x - min) / (max - min);
    return newMin + norm * (newMax - newMin);
}

float gaussian(float x, float dev)
{
    float f1 = 1.f / (dev * sqrt(2 * PI));
    float f2 = -0.5f * pow(x / dev, 2);
    return f1 * pow(E, f2);
}

float pointInSphere(float3 p, float3 sphereCenter, float sphereRadius)
{
    // Calculate the distance from the point to the center of the sphere
    float distanceToCenter = length(p - sphereCenter);

    // Check if the point is within the sphere
    if (distanceToCenter > sphereRadius)
    {
        // Point is outside the sphere
        return 1.0;
    }

    // Compute the normalized distance to the border
    float normalizedDistance = distanceToCenter / sphereRadius;

    return normalizedDistance;
}

float stepify(float value, int steps)
{
    value = steps * value;
    value = round(value);
    value /= steps;
    return value;
}
    
// usage ex: clip(dither(screenPos, alpha));
float dither(int2 screenPosition, float alpha)
{
    // Bayer 4x4 matrix values normalized to range [0, 1]
    static const float4x4 bayerMatrix = float4x4(
        0.0 / 16.0, 8.0 / 16.0, 2.0 / 16.0, 10.0 / 16.0,
       12.0 / 16.0, 4.0 / 16.0, 14.0 / 16.0, 6.0 / 16.0,
        3.0 / 16.0, 11.0 / 16.0, 1.0 / 16.0, 9.0 / 16.0,
       15.0 / 16.0, 7.0 / 16.0, 13.0 / 16.0, 5.0 / 16.0
    );

    // Modulate the position to fit the Bayer matrix
    // Convert to uint2 first to avoid slow integer modulus (negatives wrap correctly)
    uint2 modPos = (uint2)screenPosition % 4;

    // Get the dither threshold from the Bayer matrix
    float ditherThreshold = bayerMatrix[modPos.y][modPos.x];

    // Return alpha minus threshold, so clip can be applied
    return alpha - ditherThreshold;
}

float2 rotate2D(float2 v, float angle)
{
    float s = sin(angle);
    float c = cos(angle);
    float2x2 rotationMatrix = float2x2(c, -s, s, c);
    return mul(v, rotationMatrix);
}
float4 quat_mult(float4 q1, float4 q2)
{
    return float4(
        q1.w * q2.x + q1.x * q2.w + q1.y * q2.z - q1.z * q2.y,
        q1.w * q2.y - q1.x * q2.z + q1.y * q2.w + q1.z * q2.x,
        q1.w * q2.z + q1.x * q2.y - q1.y * q2.x + q1.z * q2.w,
        q1.w * q2.w - q1.x * q2.x - q1.y * q2.y - q1.z * q2.z
    );
}
float3 rotate3D_withQuat(float3 v, float4 q)
{
    float4 qv = float4(v, 0.0f);
    float4 q_conj = float4(-q.xyz, q.w);
    return quat_mult(quat_mult(q, qv), q_conj).xyz;
}
float3 rotate3D(float3 vec, float3 rotAxis, float angle)
{
    float halfAngle = angle * 0.5f;
    float s = sin(halfAngle);
    float4 q = float4(rotAxis * s, cos(halfAngle)); // (xyz = axis * sin(angle/2), w = cos(angle/2))
    
    return rotate3D_withQuat(vec, q);
}

float noise(float3 p)
{
    return frac(sin(dot(p, float3(12.9898, 78.233, 45.164))) * 43758.5453);
}

float smoothNoise(float3 p)
{
    float3 i = floor(p);
    float3 f = frac(p);

    float n000 = noise(i);
    float n100 = noise(i + float3(1.0, 0.0, 0.0));
    float n010 = noise(i + float3(0.0, 1.0, 0.0));
    float n110 = noise(i + float3(1.0, 1.0, 0.0));
    float n001 = noise(i + float3(0.0, 0.0, 1.0));
    float n101 = noise(i + float3(1.0, 0.0, 1.0));
    float n011 = noise(i + float3(0.0, 1.0, 1.0));
    float n111 = noise(i + float3(1.0, 1.0, 1.0));

    float3 u = f * f * (3.0 - 2.0 * f);

    return lerp(lerp(lerp(n000, n100, u.x), lerp(n010, n110, u.x), u.y),
                lerp(lerp(n001, n101, u.x), lerp(n011, n111, u.x), u.y), u.z);
}

float fbm(float3 p, int levels = 5)
{
    float value = 0.0;
    float amplitude = 0.5;
    float3 shift = float3(100.0, 100.0, 100.0);
    for (int i = 0; i < levels; ++i)
    {
        value += amplitude * smoothNoise(p);
        p = p * 2.0 + shift;
        amplitude *= 0.5;
    }
    return value;
}

// creates a sphere grid of the squared distance to the center
float sphereGrid(float3 uv)
{
    float3 squaregrid = frac(uv) - .5; //rectangular grid with center in the middle
    float spheregrid = dot(squaregrid, squaregrid); //squared distance form scenter
    return spheregrid;
}

int hash(float3 x)
{
    return x.x * 17 + x.y * 37 + x.z;
}

// makes a tiling cell pattern. Returns {voronoi value, (pseudo) cell index}
float cellTiling3D(float3 uvw, float degree, int level)
{
    float c = sphereGrid(uvw); // first grid
    
    // choose a deg/scale and calculate it here desmos.com/calculator/refsu6mvlj
    const float rad = (PI * degree) / 180.; //degree to radians   
    const float cosR = cos(rad);
    const float sinR = sin(rad);
    // This is rotation matrix X * Z, because symtery no 3. rot needed
    float3x3 m = float3x3(cosR, -cosR * sinR, pow(sinR, 2.),
                 sinR, pow(cosR, 2.), -cosR * sinR,
                 0., sinR, cosR);
    
    //If you want two indepented seperate rotations for X,Z use this
    /*mat3 mZ = mat3(cos(rad), -sin(rad), 0.,
                  sin(rad), cos(rad), 0.,
                  0., 0., 1.); // rotation matric Z Axis
    mat3 mX = mat3(1., 0., 0.,
                   0., cos(rad), -sin(rad),
                   0., sin(rad), cos(rad)); // rotation matric X Axis                                      
    mat3 m = mX * mZ * scale; //scale and rotate. */
    
    // precalculate the m*m for perfromance
    float ret = 0.f;
    for (int i = 0; i < level - 1; i++)
    {
        uvw = mul(uvw, m); //each iteration gets rotated and scaled one addional time
        float cn = sphereGrid(uvw);
        if (cn < c)
        {
            c = cn; // blending the voronoi with 
            ret = hash(floor(uvw) - .5);
        }
    }
    
    return ret;
}

// hue is in range [0, 1]
float3 RGBtoHSV(float3 rgb)
{
    float cmax = max(rgb.r, max(rgb.g, rgb.b));
    float cmin = min(rgb.r, min(rgb.g, rgb.b));
    float delta = cmax - cmin;
    
    float h = 0.0;
    if (delta > 0.0)
    {
        if (cmax == rgb.r)
            h = fmod((rgb.g - rgb.b) / delta, 6.0);
        else if (cmax == rgb.g)
            h = (rgb.b - rgb.r) / delta + 2.0;
        else
            h = (rgb.r - rgb.g) / delta + 4.0;
        h /= 6.0;
        if (h < 0.0)
            h += 1.0;
    }

    float s = (cmax == 0.0) ? 0.0 : (delta / cmax);
    float v = cmax;

    return float3(h, s, v);
}

// hue is in range [0, 1]
float3 HSVtoRGB(float3 hsv)
{
    float h = hsv.x * 6.0;
    float s = hsv.y;
    float v = hsv.z;
    
    int i = floor(h);
    float f = h - i;
    float p = v * (1.0 - s);
    float q = v * (1.0 - f * s);
    float t = v * (1.0 - (1.0 - f) * s);

    float3 result;
    if (i == 0)
        result = float3(v, t, p);
    else if (i == 1)
        result = float3(q, v, p);
    else if (i == 2)
        result = float3(p, v, t);
    else if (i == 3)
        result = float3(p, q, v);
    else if (i == 4)
        result = float3(t, p, v);
    else // i == 5 (hue in range 300-360 degrees)
        result = float3(v, p, q);
    
    return result;
}
float3 ComplementaryColor(float3 color, float angle = 0.08)
{
    float3 hsv = RGBtoHSV(color.rgb);
    //hsv.x = fmod( hsv.x + 0.5, 1.); // Add 180 degro the hue
    hsv.x = frac(hsv.x - angle); // Add golden ratio conjugate for a vibrant match. (don't even know what this means but it's something
    
    hsv.y = min(hsv.y + 0.4, 0.8); // Increase saturation for vibrancy
    hsv.z = min(hsv.z + 0.1, 1.0); // Increase value slightly
    
    float3 complementaryRgb = HSVtoRGB(hsv);
    return complementaryRgb;
}

float3 colorLerp(float3 c1, float3 c2, float val)
{
    val = saturate(val);
    float3 hsv1 = RGBtoHSV(c1);
    float3 hsv2 = RGBtoHSV(c2);
    
    float hueDiff = hsv1.r - hsv2.r;
    // if lerping hue 0.8 and 0, it will "travel" 0.8, not 0.2. We want to lerp the closest distance
    // we do this by adding 1 to the lowest hue
    if (abs(hueDiff) > 0.5f)
    {
        if (hsv1.r < hsv2.r)
        {
            hsv1.r = hsv1.r + 1.f;
        }
        else
        {
            hsv2.r = hsv2.r + 1.f;
        }
    }
    
    hsv1 = lerp(hsv1, hsv2, val);    
    hsv1.r = fmod(hsv1.r, 1.f);
    
    return HSVtoRGB(hsv1);
}

// Flexible multi-color ramp with custom stops
float4 ColorRamp(float t, float4 colors[5], float stops[4])
{
    // Normalize t to 0-1 range
    t = saturate(t);
    
    // Find the segment that contains t
    int segment = 0;
    for (segment = 0; segment < 4; segment++)
    {
        if (stops[segment] <= t)
        {
            break;
        }
    }
    
    // Normalize t to the segment range
    float segmentT = (t - stops[segment]) / (stops[segment + 1] - stops[segment]);
    
    // Interpolate between the two colors in the segment
    return lerp(colors[segment], colors[segment + 1], segmentT);
}

// Flexible multi-color ramp with custom stops. (non lerp)
float4 ColorRampConstantValue(float t, float4 colors[5], float stops[4])
{
    // Normalize t to 0-1 range
    t = saturate(t);
    
    // Find the segment that contains t
    int segment = 0;
    for (segment = 0; segment < 4; segment++)
    {
        if (stops[segment] <= t)
        {
            break;
        }
    }
    
    return colors[segment];
}

//****************************************************************************
// COMMON NOISE TEXTURES
//****************************************************************************

//Support function
float rand2dTo1d(float2 value, float2 dotDir = float2(12.9898, 78.233))
{
    float2 smallValue = sin(value);
    float random = dot(smallValue, dotDir);
    random = frac(sin(random) * 143758.5453);
    return random;
}

//Support function
float2 rand2dTo2d(float2 value)
{
    return float2(
		rand2dTo1d(value, float2(12.989, 78.233)),
		rand2dTo1d(value, float2(39.346, 11.135))
	);
}

float rand3dTo1d(float3 value, float3 dotDir = float3(12.9898, 78.233, 37.719))
{
	//make value smaller to avoid artefacts
    float3 smallValue = sin(value);
	//get scalar value from 3d vector
    float random = dot(smallValue, dotDir);
	//make value more random by making it bigger and then taking the factional part
    random = frac(sin(random) * 143758.5453);
    return random;
}

float3 rand3dTo3d(float3 value)
{
    return float3(
		rand3dTo1d(value, float3(12.989, 78.233, 37.719)),
		rand3dTo1d(value, float3(39.346, 11.135, 83.155)),
		rand3dTo1d(value, float3(73.156, 52.235, 09.151))
	);
}

float voronoiNoise(float2 value)
{
    float2 baseCell = floor(value);

    float minDistToCell = 10;
    [unroll]
    for (int x = -1; x <= 1; x++)
    {
        [unroll]
        for (int y = -1; y <= 1; y++)
        {
            float2 cell = baseCell + float2(x, y);
            float2 cellPosition = cell + rand2dTo2d(cell);
            float2 toCell = cellPosition - value;
            float distToCell = length(toCell);
            if (distToCell < minDistToCell)
            {
                minDistToCell = distToCell;
            }
        }
    }
    return minDistToCell;
}


float3 voronoiNoise(float3 value)
{
    float3 baseCell = floor(value);

    //first pass to find the closest cell
    float minDistToCell = 10;
    float3 toClosestCell = float3(0, 0, 0);
    float3 closestCell = float3(0, 0, 0);
    [unroll]
    for (int x1 = -1; x1 <= 1; x1++)
    {
        [unroll]
        for (int y1 = -1; y1 <= 1; y1++)
        {
            [unroll]
            for (int z1 = -1; z1 <= 1; z1++)
            {
                float3 cell = baseCell + float3(x1, y1, z1);
                float3 cellPosition = cell + rand3dTo3d(cell);
                float3 toCell = cellPosition - value;
                float distToCell = length(toCell);
                if (distToCell < minDistToCell)
                {
                    minDistToCell = distToCell;
                    closestCell = cell;
                    toClosestCell = toCell;
                }
            }
        }
    }

    //second pass to find the distance to the closest edge
    float minEdgeDistance = 10;
    [unroll]
    for (int x2 = -1; x2 <= 1; x2++)
    {
        [unroll]
        for (int y2 = -1; y2 <= 1; y2++)
        {
            [unroll]
            for (int z2 = -1; z2 <= 1; z2++)
            {
                float3 cell = baseCell + float3(x2, y2, z2);
                float3 cellPosition = cell + rand3dTo3d(cell);
                float3 toCell = cellPosition - value;

                float3 diffToClosestCell = abs(closestCell - cell);
                bool isClosestCell = diffToClosestCell.x + diffToClosestCell.y + diffToClosestCell.z < 0.1;
                if (!isClosestCell)
                {
                    float3 toCenter = (toClosestCell + toCell) * 0.5;
                    float3 cellDifference = normalize(toCell - toClosestCell);
                    float edgeDistance = dot(toCenter, cellDifference);
                    minEdgeDistance = min(minEdgeDistance, edgeDistance);
                }
            }
        }
    }

    float random = rand3dTo1d(closestCell);
    return float3(minDistToCell, random, minEdgeDistance);
}


//****************************************************************************
// COMMON COLOR BLEND MODES (like in blender and photoshop)
//****************************************************************************

//Selects the blend color, ignoring the base.
float3 BlendModeNormal(float3 base, float3 blend)
{
    return base + blend;
}

//Selects whichever color is darker.
float3 BlendModeDarken(float3 base, float3 blend)
{
    return min(base, blend);
}
//performs a linear interpolation between x and y using a to weight between them, factor goes from [0-1] for color bias
float3 BlendModeMix(float3 base, float3 blend, float factor = 0.5f)
{
    return lerp(base, blend, factor);
    //return pow(base, pow(base, 1.0f - factor)) + (pow(blend, base) * factor);
}

//Multiplies the base with the blend color.
float3 BlendModeMultiply(float3 base, float3 blend)
{
    return base * blend;
}

//darkens the base color to reflect the blend color by increasing the contrast between the two.
float BlendModeColorBurn(float base, float blend)
{
    if (base >= 1.0)
        return 1.0;
    else if (blend <= 0.0)
        return 0.0;
    else
        return 1.0 - min(1.0, (1.0 - base) / blend);
}

float3 BlendModeColorBurn(float3 base, float3 blend)
{
    return float3(
    BlendModeColorBurn(base.r, blend.r),
	BlendModeColorBurn(base.g, blend.g),
	BlendModeColorBurn(base.b, blend.b)
    );
}

//darkens the base color to reflect the blend color by decreasing the brightness.
float BlendModeLinearBurn(float base, float blend)
{
    return max(0, base + blend - 1);
}

float3 BlendModeLinearBurn(float3 base, float3 blend)
{
    return float3(
    BlendModeLinearBurn(base.r, blend.r),
	BlendModeLinearBurn(base.g, blend.g),
	BlendModeLinearBurn(base.b, blend.b)
    );
}

//elects the base or blend color�whichever is lighter�as the result color.
float3 BlendModeLighten(float3 base, float3 blend)
{
    return max(base, blend);
}

//multiplies the inverse of the blend and base colors.
float3 BlendModeScreen(float3 base, float3 blend)
{
    return base + blend - base * blend;
}

//brightens the base color to reflect the blend color by decreasing contrast between the two.
float BlendModeColorDodge(float base, float blend)
{
    float result = 0.0;
    if (base <= 0.0)
        result = 0.0;
    else if (blend >= 1.0)
        result = 1.0;
    else
        result = min(1.0, base / (1.0 - blend));
    return result;
}

float3 BlendModeColorDodge(float3 base, float3 blend)
{
    return float3(BlendModeColorDodge(base.r, blend.r),
					BlendModeColorDodge(base.g, blend.g),
					BlendModeColorDodge(base.b, blend.b));
}

//brightens the base color to reflect the blend color by decreasing contrast between the two.
float BlendModeLinearDodge(float base, float blend)
{
    return min(1, base + blend);
}

float3 BlendModeLinearDodge(float3 base, float3 blend)
{
    return float3(BlendModeLinearDodge(base.r, blend.r),
					BlendModeLinearDodge(base.g, blend.g),
					BlendModeLinearDodge(base.b, blend.b));
}

//Multiplies or screens the colors, depending on the base color.
float BlendModeOverlay(float base, float blend)
{
    return (base <= 0.5) ? 2 * base * blend : 1 - 2 * (1 - base) * (1 - blend);
}

float3 BlendModeOverlay(float3 base, float3 blend)
{
    return float3(BlendModeOverlay(base.r, blend.r),
					BlendModeOverlay(base.g, blend.g),
					BlendModeOverlay(base.b, blend.b));
}

//Darkens or lightens the colors, depending on the blend color. 
float BlendModeSoftLight(float base, float blend)
{
    if (blend <= 0.5)
    {
        return base - (1 - 2 * blend) * base * (1 - base);
    }
    else
    {
        float d = (base <= 0.25) ? ((16 * base - 12) * base + 4) * base : sqrt(base);
        return base + (2 * blend - 1) * (d - base);
    }
}

float3 BlendModeSoftLight(float3 base, float3 blend)
{
    return float3(BlendModeSoftLight(base.r, blend.r),
					BlendModeSoftLight(base.g, blend.g),
					BlendModeSoftLight(base.b, blend.b));
}

//Multiplies or screens the colors, depending on the blend color.
float BlendModeHardLight(float base, float blend)
{
    return (blend <= 0.5) ? 2 * base * blend : 1 - 2 * (1 - base) * (1 - blend);
}

float3 BlendModeHardLight(float3 base, float3 blend)
{
    return float3(BlendModeHardLight(base.r, blend.r),
					BlendModeHardLight(base.g, blend.g),
					BlendModeHardLight(base.b, blend.b));
}

//Burns or dodges the colors by increasing or decreasing the contrast depending on the blend color.
float BlendModeVividLight(float base, float blend)
{
    return (blend <= 0.5) ? BlendModeColorBurn(base, 2 * blend) : BlendModeColorDodge(base, 2 * (blend - 0.5));
}

float3 BlendModeVividLight(float3 base, float3 blend)
{
    return float3(BlendModeVividLight(base.r, blend.r),
					BlendModeVividLight(base.g, blend.g),
					BlendModeVividLight(base.b, blend.b));
}

//Burns or dodges the colors by decreasing or increasing the brightness depending on the blend color.
float BlendModeLinearLight(float base, float blend)
{
    return (blend <= 0.5) ? BlendModeLinearBurn(base, 2 * blend) : BlendModeLinearDodge(base, 2 * (blend - 0.5));
}

float3 BlendModeLinearLight(float3 base, float3 blend)
{
    return float3(BlendModeLinearLight(base.r, blend.r),
					BlendModeLinearLight(base.g, blend.g),
					BlendModeLinearLight(base.b, blend.b));
}

//Replaces the colors, depending on the blend color.
float BlendModePinLight(float base, float blend)
{
    return (blend <= 0.5) ? min(base, 2 * blend) : max(base, 2 * (blend - 0.5));
}

float3 BlendModePinLight(float3 base, float3 blend)
{
    return float3(BlendModePinLight(base.r, blend.r),
					BlendModePinLight(base.g, blend.g),
					BlendModePinLight(base.b, blend.b));
}

//Adds the red, green and blue channel values of the blend color to the RGB values of the base color.
float BlendModeHardMix(float base, float blend)
{
    return (base + blend >= 1.0) ? 1.0 : 0.0;
}

float3 BlendModeHardMix(float3 base, float3 blend)
{
    return float3(BlendModeHardMix(base.r, blend.r),
					BlendModeHardMix(base.g, blend.g),
					BlendModeHardMix(base.b, blend.b));
}

//subtracts either the blend color from the base color or the base color from the blend color, depending on which has the greater brightness value. 
float3 BlendModeDifference(float3 base, float3 blend)
{
    return abs(base - blend);
}


//Creates an effect similar to but lower in contrast than the Difference mode.
float3 BlendModeExclusion(float3 base, float3 blend)
{
    return base + blend - 2 * base * blend;
}

//subtracts the blend color from the base color.
float3 BlendModeSubtract(float3 base, float3 blend)
{
    return max(0, base - blend);
}

//divides the blend color from the base color.
float BlendModeDivide(float base, float blend)
{
    return blend > 0 ? min(1, base / blend) : 1;
}

float3 BlendModeDivide(float3 base, float3 blend)
{
    return float3(BlendModeDivide(base.r, blend.r),
					BlendModeDivide(base.g, blend.g),
					BlendModeDivide(base.b, blend.b));
}





#endif // __MATH_HLSLI__