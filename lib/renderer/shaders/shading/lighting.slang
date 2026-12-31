module lighting;

import packed_data;

public interface ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection );
};
