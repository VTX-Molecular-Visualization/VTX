module texture_size;

public int2 textureSize( Sampler2D p_texture )
{
	uint width, height;
	p_texture.GetDimensions( width, height );
	return int2( width, height );
}
