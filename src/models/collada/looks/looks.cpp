#include "models/collada/looks/looks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

stock::text models::collada_place ( const stock::text& written ) {

	stock::writer out;
	int32_t at = 0;

	if ( written.starts ( "file://" ) ) {

		at = 7;

		if ( written.size ( ) > at + 2 && written [ at ] == '/' && written [ at + 2 ] == ':' )
			at++;

	}

	for ( ; at < written.size ( ); at++ ) {

		int32_t high = written [ at ] == '%' && at + 2 < written.size ( ) ? stock::scan_hex_digit ( written [ at + 1 ] ) : -1;
		int32_t low = high >= 0 ? stock::scan_hex_digit ( written [ at + 2 ] ) : -1;

		if ( low >= 0 && high * 16 + low > 0 ) {

			out.letter ( static_cast < char > ( high * 16 + low ) );
			at += 2;

		} else {

			out.letter ( written [ at ] );

		}

	}

	return out.take ( );

}

int32_t models::collada_param ( const collada_file& file, int32_t profile, const stock::text& name ) {

	int32_t holders [ 2 ] = { profile, file.document.nodes [ profile ].parent };

	for ( int32_t holder : holders )
		for ( int32_t at = collada_child ( file, holder, "newparam" ); at >= 0 && !name.empty ( ); at = collada_next ( file, at ) )
			if ( collada_word ( file, at, "sid" ) == name )
				return at;

	return XML_NO_NODE;

}

stock::text models::collada_image ( const collada_file& file, int32_t profile, const stock::text& sampler ) {

	int32_t reader = collada_child ( file, collada_param ( file, profile, sampler ), "sampler2D" );
	int32_t image = collada_named ( file, collada_child ( file, reader, "instance_image" ), "url" );

	if ( image < 0 && reader >= 0 ) {

		int32_t surface = collada_child ( file, collada_param ( file, profile, collada_words ( file, collada_child ( file, reader, "source" ) ) ), "surface" );

		image = collada_find ( file, collada_words ( file, collada_child ( file, surface, "init_from" ) ) );

	}

	if ( image < 0 )
		image = collada_find ( file, sampler );

	if ( !collada_is ( file, image, "image" ) )
		return stock::text ( );

	int32_t from = collada_child ( file, image, "init_from" );
	int32_t named = collada_child ( file, from, "ref" );

	return collada_place ( collada_words ( file, named >= 0 ? named : from ) );

}

void models::collada_paint_read ( const collada_file& file, int32_t profile, int32_t shading, const char* name, collada_paint& out ) {

	int32_t holder = collada_child ( file, shading, name );
	int32_t color = collada_child ( file, holder, "color" );
	int32_t param = collada_child ( file, holder, "param" );
	int32_t texture = collada_child ( file, holder, "texture" );
	stock::list < float > numbers;

	if ( color < 0 && param >= 0 ) {

		int32_t held = collada_param ( file, profile, collada_word ( file, param, "ref" ) );

		color = collada_child ( file, held, "float4" );
		color = color >= 0 ? color : collada_child ( file, held, "float3" );

	}

	if ( texture >= 0 )
		out.image = collada_image ( file, profile, collada_word ( file, texture, "texture" ) );

	collada_reals ( file, color, numbers );
	out.given = numbers.count ( ) >= 3 || !out.image.empty ( );

	for ( int32_t k = 0; k < 4 && numbers.count ( ) >= 3 && k < numbers.count ( ); k++ )
		out.color [ k ] = stock::max ( numbers [ k ], 0.0f );

}

float models::collada_clear ( const collada_file& file, int32_t shading, const collada_paint& paint ) {

	int32_t holder = collada_child ( file, shading, "transparent" );
	float amount = collada_real ( file, collada_child ( file, collada_child ( file, shading, "transparency" ), "float" ), 1.0f );
	stock::text mode = collada_word ( file, holder, "opaque" );
	float light = paint.color [ 0 ] * 0.212671f + paint.color [ 1 ] * 0.715160f + paint.color [ 2 ] * 0.072169f;
	float solid = 1.0f;

	if ( !paint.image.empty ( ) )
		return 1.0f;

	if ( mode == "RGB_ZERO" )
		solid = paint.given ? 1.0f - light * amount : 1.0f;
	else if ( mode == "RGB_ONE" )
		solid = paint.given ? light * amount : amount;
	else if ( mode == "A_ZERO" )
		solid = paint.given ? 1.0f - paint.color [ 3 ] * amount : 1.0f;
	else
		solid = ( paint.given ? paint.color [ 3 ] : 1.0f ) * amount;

	return solid > 0.0f && solid < 1.0f ? solid : 1.0f;

}

void models::collada_look ( const collada_file& file, int32_t material, gathered_look& out ) {

	int32_t effect = collada_named ( file, collada_child ( file, material, "instance_effect" ), "url" );
	int32_t profile = collada_child ( file, effect, "profile_COMMON" );
	int32_t technique = collada_child ( file, profile, "technique" );
	const char* kinds [ 4 ] = { "phong", "blinn", "lambert", "constant" };
	int32_t shading = XML_NO_NODE;
	collada_paint paint;
	collada_paint glow;
	collada_paint clear;

	if ( technique < 0 )
		return;

	for ( const char* kind : kinds )
		shading = shading >= 0 ? shading : collada_child ( file, technique, kind );

	collada_paint_read ( file, profile, shading, "diffuse", paint );
	collada_paint_read ( file, profile, shading, "emission", glow );
	collada_paint_read ( file, profile, shading, "transparent", clear );

	float shine = collada_real ( file, collada_child ( file, collada_child ( file, shading, "shininess" ), "float" ), 0.0f );

	out.image = paint.image;
	out.glow_image = glow.image;
	out.color [ 3 ] = collada_clear ( file, shading, clear );

	if ( shine > 0.0f )
		out.rough = stock::clamp ( stock::sqrt ( 2.0f / ( ( shine <= 1.0f ? shine * 128.0f : shine ) + 2.0f ) ), 0.02f, 1.0f );

	for ( int32_t k = 0; k < 3; k++ ) {

		out.color [ k ] = paint.image.empty ( ) && paint.given ? stock::min ( paint.color [ k ], 1.0f ) : 1.0f;
		out.glow [ k ] = !glow.image.empty ( ) ? 1.0f : glow.given ? glow.color [ k ] : 0.0f;

	}

	int32_t holders [ 2 ] = { technique, effect };

	for ( int32_t holder : holders ) {

		for ( int32_t more = collada_child ( file, holder, "extra" ); more >= 0 && out.bumps.empty ( ); more = collada_next ( file, more ) ) {

			int32_t bump = collada_child ( file, collada_child ( file, collada_child ( file, more, "technique" ), "bump" ), "texture" );

			if ( bump >= 0 )
				out.bumps = collada_image ( file, profile, collada_word ( file, bump, "texture" ) );

		}

	}

}