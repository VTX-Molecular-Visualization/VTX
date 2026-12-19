module config;

public struct ShadingConfig
{
	public float4 colorBackground;
	public float4 colorLight;
	public float4 colorFog;
	public float  specularFactor;
	public float  shininess;
	public uint	  toonSteps;
	public float  fogNear;
	public float  fogFar;
	public float  fogDensity;
	public float  ssaoScale;
	public uint	  environmentEnabled;
	public float  skyboxIntensity;
	public float  iblIntensity;
	public float  environmentRotation;
	public float  lightIntensity;
	public float  ambientIntensity;
	public uint	  materialTextureMask;
	public float4 materialEmissive;
	public float  materialMetallic;
	public float  materialRoughness;
	public float  materialOpacity;
	public float  materialTextureScale;
	public uint	  lightingMode;
};

public ConstantBuffer<ShadingConfig> shading;

public float computeFogFactor( const float p_viewDepth )
{
	const float fogFar = max( shading.fogFar, shading.fogNear + 0.0001f );
	return smoothstep( shading.fogNear, fogFar, p_viewDepth ) * shading.fogDensity;
}
