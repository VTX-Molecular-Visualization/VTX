import camera;
import packed_data;
import shading.common;
import shading.config;
import shading.pbr_lighting;

[shader( "vertex" )]
ShadingVertex vertexMain( const uint p_vertexId : SV_VertexID ) { return shadingVertex( p_vertexId ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0
{
	const int2 texCoord = int2( p_input.position.xy );

	const UnpackedData data = unpackData( packedData, texCoord );

	// Return if background.
	float4 background;
	if ( shadeBackground( data, p_input.worldDirection, background ) )
	{
		return background;
	}

	// Use camera as light.
	const float3 lightDirection
		= camera.isPerspective == 1 ? normalize( -data.viewPosition ) : float3( 0.f, 0.f, 1.f );

	// Albedo from previous pass.
	const float3 baseAlbedo = color.Load( int3( texCoord, 0 ) ).rgb;

	const float		  ao	   = sampleAmbientOcclusion( texCoord, data.viewPosition.z );
	const PBRLighting lighting = computePBRLighting( data, baseAlbedo, lightDirection, ao );

	// Fog.
	const float fogFactor = computeFogFactor( -data.viewPosition.z );

	// Apply fog.
	const float3 sceneColor = lerp( lighting.base + lighting.reflection, shading.colorFog.rgb, fogFactor );

	return float4( sceneColor, 1.0f );
}
