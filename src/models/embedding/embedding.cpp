#include "models/embedding/embedding.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "stock/memory/bytes/bytes.h"

bool models::embedding_picture ( const model_image& from, stock::list < uint8_t >& out, bool& jpeg ) {

	const uint8_t* bytes = from.bytes.data ( );
	int32_t count = from.bytes.count ( );
	const uint8_t png [ 4 ] = { 0x89, 'P', 'N', 'G' };

	out.clear ( );
	jpeg = count > 3 && bytes [ 0 ] == 0xFF && bytes [ 1 ] == 0xD8 && bytes [ 2 ] == 0xFF;

	if ( jpeg || ( count >= 4 && stock::bytes_equal ( bytes, png, 4 ) ) ) {

		out.add ( bytes, count );

		return true;

	}

	image::picture read;
	stock::text why;

	return count > 0 && image::decoding_read ( bytes, count, "", read, why ) && image::png_write ( read, out );

}

bool models::embedding_same_look ( const model_part& a, const model_part& b ) {

	bool same = a.material == b.material && a.metal == b.metal && a.rough == b.rough && a.image == b.image && a.bumps == b.bumps && a.finish == b.finish && a.bump_scale == b.bump_scale && a.glow_image == b.glow_image && a.shade_image == b.shade_image && a.shade_strength == b.shade_strength && a.cutout == b.cutout && a.thin == b.thin;

	return same && stock::bytes_equal ( a.color, b.color, sizeof ( a.color ) ) && stock::bytes_equal ( a.glow, b.glow, sizeof ( a.glow ) );

}