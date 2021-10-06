struct DeferredViews {
	float4 albedo : SV_TARGET0;
	float4 normal : SV_TARGET1;
	float4 specular : SV_TARGET2;
	float4 wposition : SV_TARGET3;
	float4 refraction : SV_TARGET4;
};

DeferredViews main(float4 hpos : SV_POSITION)
{
	DeferredViews views;
	views.albedo = float4(1, 0, 0, 1);
	views.normal = float4(0, 1, 0, 1);
	views.specular = float4(0.5f, 0.5f, 0.5f, 1);
	views.wposition = float4(0, 0, 0, 1);
	views.refraction = float4(1, 1, 1, 1);

	if (hpos.x  < 720)
		clip(-1); // dont write to depth or stencil

	return views;
}