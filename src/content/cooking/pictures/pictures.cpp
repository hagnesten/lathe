#include "content/cooking/pictures/pictures.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/ktx/ktx.h"
#include "image/pressed/pressed.h"
#include "image/resize/resize.h"
#include "image/webp/reading/reading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"

bool content::pictures_fit ( const uint8_t* bytes, int64_t size ) {

	image::decoding_kind kind = image::decoding_sniff ( bytes, size );

	return kind != image::decoding_kind::ASEPRITE && kind != image::decoding_kind::GIF && kind != image::decoding_kind::PSD && kind != image::decoding_kind::SVG && !image::webp_moves ( bytes, size ) && !image::ktx_moves ( bytes, size );

}

bool content::pictures_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, stock::list < uint8_t >& out, stock::text& why ) {

	image::picture made;

	if ( !image::decoding_plain ( bytes, size, made, why ) )
		return false;

	for ( const settled_setting& one : settled ) {

		stock::text name ( one.rule->name );

		if ( name == "color" && one.value != "file" )
			made.srgb = one.value == "srgb";

		if ( name == "mips" )
			made.mips = one.value == "sharp" ? image::mip_way::SHARP : one.value == "none" ? image::mip_way::NONE : image::mip_way::EVEN;

		if ( name == "filter" )
			made.whole = one.value == "pixels";

		if ( name == "group" )
			made.group = one.value == "character" ? image::picture_group::CHARACTER : one.value == "weapon" ? image::picture_group::WEAPON : one.value == "effect" ? image::picture_group::EFFECT : image::picture_group::WORLD;

	}

	image::mip_way mips = made.mips;
	image::picture_group group = made.group;
	bool whole = made.whole;

	why = stock::text ( "the picture is too large for its settings" );

	for ( const settled_setting& one : settled ) {

		stock::text name ( one.rule->name );
		int32_t largest = 0;
		int32_t tall = 0;

		if ( name == "largest" && stock::scan_number ( one.value.get ( ), one.value.size ( ), largest ).fine && !pictures_shrink ( made, largest ) )
			return false;

		if ( name == "edges" && one.value == "yes" && !pictures_fill_clear ( made ) )
			return false;

		if ( name == "heights" && stock::scan_number ( one.value.get ( ), one.value.size ( ), tall ).fine && !pictures_from_heights ( made, static_cast < float > ( tall ) ) )
			return false;

		if ( name == "green" && one.value == "yes" )
			pictures_turn_green ( made );

	}

	if ( made.bytes ( ) > COOKED_BYTES_MOST )
		return false;

	made.mips = mips;
	made.group = group;
	made.whole = whole;
	why = stock::text ( );
	image::pressed_write ( made, out );

	return true;

}

bool content::pictures_shrink ( image::picture& changed, int32_t largest ) {

	int32_t side = stock::max ( changed.width, changed.height );
	image::picture smaller;

	if ( side <= largest )
		return true;

	int32_t width = stock::max ( 1, static_cast < int32_t > ( ( static_cast < int64_t > ( changed.width ) * largest + side / 2 ) / side ) );
	int32_t height = stock::max ( 1, static_cast < int32_t > ( ( static_cast < int64_t > ( changed.height ) * largest + side / 2 ) / side ) );

	if ( !image::resize ( changed, width, height, image::filter::BOX, smaller ) )
		return false;

	changed = stock::move ( smaller );

	return true;

}

bool content::pictures_fill_clear ( image::picture& changed ) {

	if ( !image::layout_has_alpha ( changed.form ) )
		return true;

	if ( ( changed.premultiplied && !image::unpremultiply ( changed ) ) || !image::convert_in_place ( changed, image::layout::RGBA8 ) )
		return false;

	stock::list < int32_t > waiting;
	stock::list < uint8_t > colored;
	int32_t count = changed.width * changed.height;

	colored.resize ( count );
	waiting.reserve ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		colored [ i ] = changed.pixels [ static_cast < int64_t > ( i ) * 4 + 3 ] != 0;

		if ( colored [ i ] )
			waiting.push ( i );

	}

	for ( int32_t next = 0; next < waiting.count ( ); next++ ) {

		int32_t at = waiting [ next ];
		int32_t x = at % changed.width;
		int32_t beside [ 4 ] = { x > 0 ? at - 1 : -1, x + 1 < changed.width ? at + 1 : -1, at - changed.width, at + changed.width };

		for ( int32_t one : beside ) {

			if ( one < 0 || one >= count || colored [ one ] )
				continue;

			stock::bytes_copy ( changed.pixels + static_cast < int64_t > ( one ) * 4, changed.pixels + static_cast < int64_t > ( at ) * 4, 3 );
			colored [ one ] = 1;
			waiting.push ( one );

		}

	}

	return true;

}

bool content::pictures_from_heights ( image::picture& changed, float tall ) {

	image::picture made;

	if ( ( changed.premultiplied && !image::unpremultiply ( changed ) ) || !made.create ( changed.width, changed.height, image::layout::RGBA8 ) )
		return false;

	made.srgb = false;

	for ( int32_t y = 0; y < changed.height; y++ ) {

		for ( int32_t x = 0; x < changed.width; x++ ) {

			float around [ 9 ];
			float color [ 4 ];
			float middle = pictures_height ( changed, x, y, 0.0f );

			changed.read ( x, y, color );

			for ( int32_t i = 0; i < 9; i++ )
				around [ i ] = pictures_height ( changed, x + i % 3 - 1, y + i / 3 - 1, middle );

			float right = ( around [ 2 ] + 2.0f * around [ 5 ] + around [ 8 ] - around [ 0 ] - 2.0f * around [ 3 ] - around [ 6 ] ) * tall / 8.0f;
			float up = ( around [ 0 ] + 2.0f * around [ 1 ] + around [ 2 ] - around [ 6 ] - 2.0f * around [ 7 ] - around [ 8 ] ) * tall / 8.0f;
			float length = stock::sqrt ( right * right + up * up + 1.0f );

			color [ 0 ] = 0.5f - 0.5f * right / length;
			color [ 1 ] = 0.5f - 0.5f * up / length;
			color [ 2 ] = 0.5f + 0.5f / length;
			made.write ( x, y, color );

		}

	}

	changed = stock::move ( made );

	return true;

}

float content::pictures_height ( const image::picture& from, int32_t x, int32_t y, float instead ) {

	float color [ 4 ];

	from.read ( stock::clamp ( x, 0, from.width - 1 ), stock::clamp ( y, 0, from.height - 1 ), color );

	float height = color [ 0 ] * 0.2126f + color [ 1 ] * 0.7152f + color [ 2 ] * 0.0722f;

	return color [ 3 ] < 0.5f || !stock::is_finite ( height ) ? instead : stock::clamp ( height, -65536.0f, 65536.0f );

}

void content::pictures_turn_green ( image::picture& changed ) {

	if ( changed.channels ( ) < 3 )
		return;

	for ( int32_t y = 0; y < changed.height; y++ )
		for ( int32_t x = 0; x < changed.width; x++ ) {

			float color [ 4 ];

			changed.read ( x, y, color );
			color [ 1 ] = 1.0f - color [ 1 ];
			changed.write ( x, y, color );

		}

}