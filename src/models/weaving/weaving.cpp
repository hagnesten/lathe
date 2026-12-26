#include "models/weaving/weaving.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "image/resize/resize.h"
#include "image/transfer/transfer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::weaving_open ( const model& made, int32_t image, image::picture& out ) {

	stock::text why;

	out.reset ( );

	if ( image < 0 || image >= made.images.count ( ) || made.images [ image ].bytes.empty ( ) )
		return false;

	const model_image& from = made.images [ image ];

	return image::decoding_read ( from.bytes.data ( ), from.bytes.count ( ), "", out, why ) && !out.empty ( ) && image::convert_for_file ( image::picture ( out ), image::layout::RGBA8, out );

}

bool models::weaving_level ( image::picture& changed, int32_t width, int32_t height ) {

	image::picture made;

	if ( changed.width == width && changed.height == height )
		return true;

	if ( !image::resize ( changed, width, height, image::filter::BILINEAR, made ) )
		return false;

	changed = stock::move ( made );

	return true;

}

uint8_t models::weaving_value ( const uint8_t* pixel, const weave_thread& from ) {

	int32_t value = from.part == weave_part::GRAY ? ( pixel [ 0 ] + pixel [ 1 ] + pixel [ 2 ] + 1 ) / 3 : pixel [ static_cast < int32_t > ( from.part ) ];

	return static_cast < uint8_t > ( from.over ? 255 - value : value );

}

stock::text models::weaving_name ( const model& made, const weave_thread& a, const weave_thread& b ) {

	const weave_thread* threads [ 2 ] = { &a, &b };
	stock::writer out;

	for ( const weave_thread* one : threads )
		if ( one->image >= 0 )
			out.add ( out.size ( ) > 0 ? "+" : "" ).add ( stock::path_stem ( made.images [ one->image ].name ) );

	for ( const weave_thread* one : threads )
		out.letter ( ' ' ).number ( one->image + 1 ).letter ( "rgbax" [ static_cast < int32_t > ( one->part ) ] ).add ( one->over ? "o" : "" );

	return out.add ( ".png" ).take ( );

}

int32_t models::weaving_known ( const model& made, const stock::text& name ) {

	for ( int32_t i = 0; i < made.images.count ( ); i++ )
		if ( made.images [ i ].name == name )
			return i;

	return -1;

}

int32_t models::weaving_keep ( model& made, const stock::text& name, const image::picture& from ) {

	model_image one;

	one.name = name;

	if ( !image::png_write ( from, one.bytes ) )
		return -1;

	made.images.push ( stock::move ( one ) );

	return made.images.count ( ) - 1;

}

int32_t models::weaving_finish ( model& made, const weave_thread& rough, const weave_thread& metal ) {

	weave_thread a = rough;
	weave_thread b = metal;
	image::picture pictures [ 2 ];
	image::picture out;

	if ( a.image >= 0 && a.image == b.image && a.part == weave_part::GRAY && b.part == weave_part::GRAY ) {

		a.part = weave_part::GREEN;
		b.part = weave_part::BLUE;

	}

	if ( a.image < 0 && b.image < 0 )
		return -1;

	if ( a.image == b.image && a.part == weave_part::GREEN && b.part == weave_part::BLUE && !a.over && !b.over )
		return a.image;

	stock::text name = weaving_name ( made, a, b );
	int32_t known = weaving_known ( made, name );

	if ( known >= 0 )
		return known;

	bool has_rough = weaving_open ( made, a.image, pictures [ 0 ] );
	bool has_metal = weaving_open ( made, b.image, pictures [ 1 ] );

	if ( !has_rough && !has_metal )
		return -1;

	pictures [ 0 ].srgb = false;
	pictures [ 1 ].srgb = false;

	int32_t width = stock::max ( pictures [ 0 ].width, pictures [ 1 ].width );
	int32_t height = stock::max ( pictures [ 0 ].height, pictures [ 1 ].height );

	if ( ( has_rough && !weaving_level ( pictures [ 0 ], width, height ) ) || ( has_metal && !weaving_level ( pictures [ 1 ], width, height ) ) || !out.create ( width, height, image::layout::RGB8 ) )
		return -1;

	out.srgb = false;

	for ( int32_t y = 0; y < height; y++ ) {

		uint8_t* to = out.row ( y );
		const uint8_t* rough_row = has_rough ? pictures [ 0 ].row ( y ) : nullptr;
		const uint8_t* metal_row = has_metal ? pictures [ 1 ].row ( y ) : nullptr;

		for ( int32_t x = 0; x < width; x++ ) {

			to [ x * 3 ] = 255;
			to [ x * 3 + 1 ] = rough_row ? weaving_value ( rough_row + x * 4, a ) : 255;
			to [ x * 3 + 2 ] = metal_row ? weaving_value ( metal_row + x * 4, b ) : 255;

		}

	}

	return weaving_keep ( made, name, out );

}

bool models::weaving_cuts ( const image::picture& from ) {

	for ( int32_t y = 0; y < from.height; y++ )
		for ( int32_t x = 0; x < from.width; x++ )
			if ( from.row ( y ) [ x * 4 + 3 ] < WEAVE_CLEAR )
				return true;

	return false;

}

int32_t models::weaving_cover ( model& made, int32_t color, const weave_thread& clear, bool& cuts ) {

	image::picture base;
	image::picture cover;
	weave_thread from = clear;

	cuts = false;

	if ( !weaving_open ( made, clear.image, cover ) )
		return color;

	bool own = weaving_cuts ( cover );

	if ( clear.image == color && ( own || clear.part == weave_part::ALPHA ) ) {

		cuts = own;

		return color;

	}

	if ( clear.image == color && clear.part == weave_part::GRAY )
		return color;

	if ( from.part == weave_part::GRAY && own && !from.over )
		from.part = weave_part::ALPHA;

	stock::text name = weaving_name ( made, { color, weave_part::RED, false }, from );
	int32_t known = weaving_known ( made, name );

	if ( known >= 0 ) {

		cuts = weaving_open ( made, known, base ) && weaving_cuts ( base );

		return known;

	}

	bool painted = weaving_open ( made, color, base );
	int32_t width = stock::max ( base.width, cover.width );
	int32_t height = stock::max ( base.height, cover.height );

	if ( !painted ) {

		if ( !base.create ( width, height, image::layout::RGBA8 ) )
			return color;

		for ( int32_t y = 0; y < height; y++ )
			stock::bytes_fill ( base.row ( y ), 255, width * 4 );

	}

	image::alpha_fill_opaque ( base );

	if ( !weaving_level ( base, width, height ) || !weaving_level ( cover, width, height ) )
		return color;

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ )
			base.row ( y ) [ x * 4 + 3 ] = weaving_value ( cover.row ( y ) + x * 4, from );

	int32_t kept = weaving_cuts ( base ) ? weaving_keep ( made, name, base ) : -1;

	cuts = kept >= 0;

	return cuts ? kept : color;

}

void models::weaving_metal ( const float* diffuse, const float* specular, float* color, float& metal ) {

	float bright = stock::max ( specular [ 0 ], stock::max ( specular [ 1 ], specular [ 2 ] ) );
	float diffuse_seen = stock::sqrt ( 0.299f * diffuse [ 0 ] * diffuse [ 0 ] + 0.587f * diffuse [ 1 ] * diffuse [ 1 ] + 0.114f * diffuse [ 2 ] * diffuse [ 2 ] );
	float specular_seen = stock::sqrt ( 0.299f * specular [ 0 ] * specular [ 0 ] + 0.587f * specular [ 1 ] * specular [ 1 ] + 0.114f * specular [ 2 ] * specular [ 2 ] );
	float left = 1.0f - stock::min ( bright, 1.0f );

	metal = 0.0f;

	if ( specular_seen >= WEAVE_DIELECTRIC ) {

		float b = diffuse_seen * left / ( 1.0f - WEAVE_DIELECTRIC ) + specular_seen - 2.0f * WEAVE_DIELECTRIC;
		float c = WEAVE_DIELECTRIC - specular_seen;
		float inside = stock::max ( b * b - 4.0f * WEAVE_DIELECTRIC * c, 0.0f );

		metal = stock::clamp ( ( stock::sqrt ( inside ) - b ) / ( 2.0f * WEAVE_DIELECTRIC ), 0.0f, 1.0f );

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		float matte = diffuse [ k ] * left / ( 1.0f - WEAVE_DIELECTRIC ) / stock::max ( 1.0f - metal, WEAVE_LEAST );
		float shiny = ( specular [ k ] - WEAVE_DIELECTRIC * ( 1.0f - metal ) ) / stock::max ( metal, WEAVE_LEAST );

		color [ k ] = stock::clamp ( stock::clamp ( matte, 0.0f, 1.0f ) * ( 1.0f - metal * metal ) + stock::clamp ( shiny, 0.0f, 1.0f ) * metal * metal, 0.0f, 1.0f );

	}

}

void models::weaving_gloss ( model& made, const weave_gloss& from, const stock::text& name, model_part& part ) {

	stock::text color_name = stock::writer ( ).add ( name ).add ( " color.png" ).take ( );
	stock::text finish_name = stock::writer ( ).add ( name ).add ( " finish.png" ).take ( );
	int32_t known = weaving_known ( made, color_name );

	if ( known >= 0 && weaving_known ( made, finish_name ) >= 0 ) {

		part.image = known;
		part.finish = weaving_known ( made, finish_name );
		part.color [ 0 ] = part.color [ 1 ] = part.color [ 2 ] = part.rough = part.metal = 1.0f;
		part.color [ 3 ] = from.diffuse [ 3 ];

		return;

	}

	image::picture diffuse;
	image::picture gloss;
	image::picture base;
	image::picture finish;
	bool painted = weaving_open ( made, from.diffuse_image, diffuse );
	bool glossy = weaving_open ( made, from.gloss_image, gloss );
	float brightest = stock::max ( from.specular [ 0 ], stock::max ( from.specular [ 1 ], from.specular [ 2 ] ) );

	part.rough = stock::clamp ( 1.0f - from.gloss, 0.0f, 1.0f );
	part.color [ 3 ] = from.diffuse [ 3 ];

	if ( !glossy && ( !painted || brightest <= WEAVE_DIELECTRIC ) ) {

		weaving_metal ( from.diffuse, from.specular, part.color, part.metal );
		part.image = painted ? from.diffuse_image : -1;

		return;

	}

	int32_t width = stock::max ( diffuse.width, gloss.width );
	int32_t height = stock::max ( diffuse.height, gloss.height );

	if ( ( painted && !weaving_level ( diffuse, width, height ) ) || ( glossy && !weaving_level ( gloss, width, height ) ) || !base.create ( width, height, image::layout::RGBA8 ) || !finish.create ( width, height, image::layout::RGB8 ) )
		return;

	finish.srgb = false;

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			const uint8_t* under = painted ? diffuse.row ( y ) + x * 4 : nullptr;
			const uint8_t* over = glossy ? gloss.row ( y ) + x * 4 : nullptr;
			uint8_t* color = base.row ( y ) + x * 4;
			uint8_t* packed = finish.row ( y ) + x * 3;
			float matte [ 3 ];
			float shiny [ 3 ];
			float solved [ 3 ];
			float metal = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				matte [ k ] = from.diffuse [ k ] * ( under ? image::transfer_now.linear [ under [ k ] ] : 1.0f );
				shiny [ k ] = from.specular [ k ] * ( over ? image::transfer_now.linear [ over [ k ] ] : 1.0f );

			}

			weaving_metal ( matte, shiny, solved, metal );

			for ( int32_t k = 0; k < 3; k++ )
				color [ k ] = image::srgb8_from_linear ( solved [ k ] );

			color [ 3 ] = under ? under [ 3 ] : 255;
			packed [ 0 ] = 255;
			packed [ 1 ] = image::unit_to_8 ( stock::clamp ( 1.0f - from.gloss * ( over ? static_cast < float > ( over [ 3 ] ) / 255.0f : 1.0f ), 0.0f, 1.0f ) );
			packed [ 2 ] = image::unit_to_8 ( metal );

		}

	}

	part.image = weaving_keep ( made, color_name, base );
	part.finish = weaving_keep ( made, finish_name, finish );
	part.color [ 0 ] = part.color [ 1 ] = part.color [ 2 ] = 1.0f;
	part.rough = 1.0f;
	part.metal = 1.0f;

}

void models::weaving_prune ( model& made ) {

	stock::list < int32_t > places;
	stock::list < model_image > kept;

	for ( int32_t i = 0; i < made.images.count ( ); i++ )
		places.push ( made.images [ i ].bytes.empty ( ) ? 0 : -1 );

	for ( const model_part& part : made.parts ) {

		const int32_t uses [ ] = { part.image, part.bumps, part.finish, part.glow_image, part.shade_image };

		for ( int32_t use : uses )
			if ( use >= 0 && use < places.count ( ) )
				places [ use ] = 0;

	}

	for ( int32_t i = 0; i < places.count ( ); i++ ) {

		if ( places [ i ] < 0 )
			continue;

		places [ i ] = kept.count ( );
		kept.push ( stock::move ( made.images [ i ] ) );

	}

	for ( model_part& part : made.parts ) {

		int32_t* uses [ ] = { &part.image, &part.bumps, &part.finish, &part.glow_image, &part.shade_image };

		for ( int32_t* use : uses )
			if ( *use >= 0 && *use < places.count ( ) )
				*use = places [ *use ];

	}

	made.images = stock::move ( kept );

}