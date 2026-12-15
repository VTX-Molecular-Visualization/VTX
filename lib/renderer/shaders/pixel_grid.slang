module pixel_grid;

public int2 snapToPixelGrid( const int2 p_texCoord, const int p_size )
{
	return p_texCoord - ( p_texCoord % p_size ) + int2( p_size / 2 );
}
