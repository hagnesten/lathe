#include "models/swatches/swatches.h"
#include "models/mtlx/picturing/picturing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const models::swatch_word models::swatch_words [ SWATCHES_WORDS ] = {
	{ "basecolor", swatch_role::COLOR }, { "base_color", swatch_role::COLOR }, { "albedo", swatch_role::COLOR }, { "diffuse", swatch_role::COLOR }, { "diff", swatch_role::COLOR }, { "color", swatch_role::COLOR }, { "colour", swatch_role::COLOR }, { "col", swatch_role::COLOR }, { "bc", swatch_role::COLOR },
	{ "normalgl", swatch_role::BUMPS }, { "normal_gl", swatch_role::BUMPS }, { "nor_gl", swatch_role::BUMPS }, { "normal_opengl", swatch_role::BUMPS }, { "normal", swatch_role::BUMPS }, { "normals", swatch_role::BUMPS }, { "nrm", swatch_role::BUMPS }, { "nor", swatch_role::BUMPS },
	{ "normaldx", swatch_role::BUMPS_DOWN }, { "normal_dx", swatch_role::BUMPS_DOWN }, { "nor_dx", swatch_role::BUMPS_DOWN }, { "normal_directx", swatch_role::BUMPS_DOWN },
	{ "roughness", swatch_role::ROUGH }, { "rough", swatch_role::ROUGH }, { "rgh", swatch_role::ROUGH },
	{ "glossiness", swatch_role::GLOSS }, { "gloss", swatch_role::GLOSS }, { "smoothness", swatch_role::GLOSS },
	{ "metallic", swatch_role::METAL }, { "metalness", swatch_role::METAL }, { "metal", swatch_role::METAL },
	{ "ambientocclusion", swatch_role::SHADE }, { "ambient_occlusion", swatch_role::SHADE }, { "occlusion", swatch_role::SHADE }, { "ao", swatch_role::SHADE },
	{ "occlusionroughnessmetallic", swatch_role::PACKED }, { "orm", swatch_role::PACKED }, { "arm", swatch_role::PACKED },
	{ "emissive", swatch_role::GLOW }, { "emission", swatch_role::GLOW }, { "emit", swatch_role::GLOW },
	{ "opacity", swatch_role::OPACITY }, { "alpha", swatch_role::OPACITY }, { "mask", swatch_role::OPACITY },
	{ "displacement", swatch_role::HEIGHT }, { "disp", swatch_role::HEIGHT }, { "height", swatch_role::HEIGHT }, { "bump", swatch_role::HEIGHT }
};

constinit const char* const models::swatch_role_names [ static_cast < int32_t > ( swatch_role::COUNT ) ] = { "", "color", "bumps", "bumps with green down", "roughness", "gloss", "metal", "shade", "shade, roughness and metal", "glow", "opacity", "height" };

bool models::swatches_break ( char letter ) {

	return letter == '_' || letter == '-' || letter == ' ' || letter == '.';

}

bool models::swatches_size ( const stock::text& word ) {

	int32_t digits = 0;

	while ( digits < word.size ( ) && word [ digits ] >= '0' && word [ digits ] <= '9' )
		digits++;

	return digits > 0 && ( digits == word.size ( ) ? digits >= 3 : digits + 1 == word.size ( ) && ( word [ digits ] == 'k' || word [ digits ] == 'K' ) );

}

models::swatch_role models::swatches_role ( const stock::text& word ) {

	stock::writer plain;

	for ( int32_t i = 0; i < word.size ( ); i++ )
		plain.letter ( swatches_break ( word [ i ] ) ? '_' : stock::lower ( word [ i ] ) );

	stock::text wanted = plain.take ( );

	for ( const swatch_word& one : swatch_words )
		if ( wanted == one.word )
			return one.role;

	return swatch_role::NONE;

}

models::swatch_name models::swatches_name ( const stock::text& path ) {

	stock::text name = stock::path_stem ( path );
	stock::text sized;
	swatch_name made;
	int32_t end = name.size ( );

	made.stem = name;

	for ( int32_t at = end - 1; at > 0; at-- ) {

		if ( !swatches_break ( name [ at ] ) || !swatches_size ( name.part ( at + 1, end - at - 1 ) ) )
			continue;

		sized = name.part ( at, end - at );
		end = at;

		break;

	}

	for ( int32_t at = 1; at < end; at++ ) {

		if ( !swatches_break ( name [ at ] ) )
			continue;

		made.role = swatches_role ( name.part ( at + 1, end - at - 1 ) );

		if ( made.role == swatch_role::NONE )
			continue;

		made.stem = stock::writer ( ).add ( name.part ( 0, at ) ).add ( sized ).take ( );

		return made;

	}

	return made;

}

void models::swatches_gather ( const stock::list < stock::text >& paths, stock::list < swatch_set >& out ) {

	out.clear ( );

	for ( const stock::text& path : paths ) {

		swatch_name name = swatches_name ( path );
		swatch_set* into = nullptr;

		if ( name.role == swatch_role::NONE )
			continue;

		for ( swatch_set& one : out )
			if ( stock::equal_folded ( one.stem.get ( ), name.stem.get ( ) ) )
				into = &one;

		if ( !into ) {

			into = &out.emplace ( );
			into->stem = name.stem;

		}

		stock::text& file = into->files [ static_cast < int32_t > ( name.role ) ];

		if ( file.empty ( ) || path < file )
			file = path;

	}

}

stock::text models::swatches_said ( const swatch_set& of ) {

	stock::writer said;

	for ( int32_t i = 1; i < static_cast < int32_t > ( swatch_role::COUNT ); i++ )
		if ( !of.files [ i ].empty ( ) )
			said.add ( said.size ( ) > 0 ? ", " : "" ).add ( swatch_role_names [ i ] );

	return said.take ( );

}

bool models::swatches_whole ( const swatch_set& of ) {

	return !of.files [ static_cast < int32_t > ( swatch_role::COLOR ) ].empty ( ) || !of.files [ static_cast < int32_t > ( swatch_role::BUMPS ) ].empty ( ) || !of.files [ static_cast < int32_t > ( swatch_role::BUMPS_DOWN ) ].empty ( );

}

void models::swatches_make ( const swatch_set& from, mtlx_look& out ) {

	mtlx_document none;
	mtlx_weave weave;
	mtlx_finish finish = mtlx_plain_finish ( );
	mtlx_value values [ static_cast < int32_t > ( swatch_role::COUNT ) ];
	bool there [ static_cast < int32_t > ( swatch_role::COUNT ) ] = { };

	out = mtlx_look ( );
	out.name = from.stem;
	mtlx_begin ( none, weave );

	for ( int32_t i = 1; i < static_cast < int32_t > ( swatch_role::COUNT ); i++ ) {

		swatch_role role = static_cast < swatch_role > ( i );
		bool colored = role == swatch_role::COLOR || role == swatch_role::GLOW;
		bool wide = colored || role == swatch_role::BUMPS || role == swatch_role::BUMPS_DOWN;

		if ( from.files [ i ].empty ( ) || role == swatch_role::HEIGHT || role == swatch_role::PACKED )
			continue;

		there [ i ] = true;
		values [ i ] = mtlx_picture_value ( weave, from.files [ i ], mtlx_uv ( ), colored, wide ? 3 : 1 );

	}

	if ( there [ static_cast < int32_t > ( swatch_role::COLOR ) ] )
		finish.color = values [ static_cast < int32_t > ( swatch_role::COLOR ) ];

	if ( there [ static_cast < int32_t > ( swatch_role::GLOW ) ] )
		finish.glow = values [ static_cast < int32_t > ( swatch_role::GLOW ) ];

	if ( there [ static_cast < int32_t > ( swatch_role::ROUGH ) ] )
		finish.rough = values [ static_cast < int32_t > ( swatch_role::ROUGH ) ];
	else if ( there [ static_cast < int32_t > ( swatch_role::GLOSS ) ] )
		finish.rough = mtlx_do ( weave, mtlx_math::TAKE, mtlx_number ( 1.0f ), values [ static_cast < int32_t > ( swatch_role::GLOSS ) ] );

	if ( there [ static_cast < int32_t > ( swatch_role::METAL ) ] )
		finish.metal = values [ static_cast < int32_t > ( swatch_role::METAL ) ];

	if ( there [ static_cast < int32_t > ( swatch_role::OPACITY ) ] ) {

		finish.opacity = values [ static_cast < int32_t > ( swatch_role::OPACITY ) ];
		finish.cutout = 0.5f;

	}

	if ( there [ static_cast < int32_t > ( swatch_role::BUMPS ) ] ) {

		finish.bump = mtlx_bumped ( weave, values [ static_cast < int32_t > ( swatch_role::BUMPS ) ], mtlx_number ( 1.0f ) );

	} else if ( there [ static_cast < int32_t > ( swatch_role::BUMPS_DOWN ) ] ) {

		mtlx_value parts [ 3 ];

		for ( int32_t i = 0; i < 3; i++ )
			parts [ i ] = mtlx_part ( weave, values [ static_cast < int32_t > ( swatch_role::BUMPS_DOWN ) ], i );

		parts [ 1 ] = mtlx_do ( weave, mtlx_math::TAKE, mtlx_number ( 1.0f ), parts [ 1 ] );
		finish.bump = mtlx_bumped ( weave, mtlx_join ( weave, parts, 3 ), mtlx_number ( 1.0f ) );

	}

	const stock::text& packed = from.files [ static_cast < int32_t > ( swatch_role::PACKED ) ];
	const stock::text& shade = from.files [ static_cast < int32_t > ( swatch_role::SHADE ) ];

	if ( !packed.empty ( ) ) {

		mtlx_picture_field ( out.made, "finish", packed );

		if ( !there [ static_cast < int32_t > ( swatch_role::ROUGH ) ] && !there [ static_cast < int32_t > ( swatch_role::GLOSS ) ] )
			finish.rough = mtlx_number ( 1.0f );

		if ( !there [ static_cast < int32_t > ( swatch_role::METAL ) ] )
			finish.metal = mtlx_number ( 1.0f );

	}

	if ( !packed.empty ( ) || !shade.empty ( ) )
		mtlx_picture_field ( out.made, "shade", shade.empty ( ) ? packed : shade );

	mtlx_finish_write ( weave, finish, out );
	out.why = weave.why;

}