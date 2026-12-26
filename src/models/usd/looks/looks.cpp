#include "models/usd/looks/looks.h"
#include "models/fixtures/fixtures.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

models::looks_input models::looks_split ( const stock::text& path ) {

	looks_input made;
	int32_t dot = path.find ( "." );

	made.prim = path.part ( 0, dot < 0 ? path.size ( ) : dot );
	made.name = dot < 0 ? stock::text ( ) : path.part ( dot + 1, path.size ( ) - dot - 1 );

	return made;

}

bool models::looks_follow ( const usd_scene& in, looks_input& at ) {

	stock::list < stock::text > targets;
	int32_t prim = stage_prim_at ( in.from, at.prim );

	if ( prim < 0 )
		return false;

	stage_targets ( in.from, in.from.prims [ prim ], at.name, true, targets );

	if ( targets.empty ( ) )
		return false;

	at = looks_split ( targets [ 0 ] );

	return true;

}

bool models::looks_number ( const usd_scene& in, const stage_prim& shader, const char* const* names, usd_value& out ) {

	for ( int32_t i = 0; i < LOOKS_NAMES && names [ i ]; i++ ) {

		looks_input at = { shader.path, stock::text ( names [ i ] ) };

		for ( int32_t step = 0; step < LOOKS_FOLLOW_MOST; step++ ) {

			int32_t prim = stage_prim_at ( in.from, at.prim );

			if ( prim >= 0 && at.name.starts ( "inputs:" ) && stage_rest ( in.from, in.from.prims [ prim ], at.name, out ) && !out.numbers.empty ( ) )
				return true;

			if ( !looks_follow ( in, at ) )
				break;

		}

	}

	return false;

}

int32_t models::looks_reader ( const usd_scene& in, const looks_input& from, int32_t depth ) {

	looks_input at = from;
	stock::list < stock::text > names;

	if ( depth >= LOOKS_FOLLOW_MOST || !looks_follow ( in, at ) )
		return -1;

	int32_t prim = stage_prim_at ( in.from, at.prim );

	if ( prim < 0 )
		return -1;

	const stage_prim& held = in.from.prims [ prim ];

	if ( !stage_file ( in.from, held, stock::text ( "inputs:file" ) ).empty ( ) )
		return prim;

	if ( held.type != "Shader" )
		return looks_reader ( in, at, depth + 1 );

	stage_properties ( in.from, held, names );

	for ( int32_t i = 0; i < names.count ( ) && i < LOOKS_FOLLOW_MOST; i++ ) {

		int32_t found = names [ i ].starts ( "inputs:" ) ? looks_reader ( in, { held.path, names [ i ] }, depth + 1 ) : -1;

		if ( found >= 0 )
			return found;

	}

	return -1;

}

stock::text models::looks_picture ( const usd_scene& in, const stage_prim& shader, const char* const* names, int32_t& reader ) {

	reader = -1;

	for ( int32_t i = 0; i < LOOKS_NAMES && names [ i ] && reader < 0; i++ )
		reader = looks_reader ( in, { shader.path, stock::text ( names [ i ] ) }, 0 );

	if ( reader < 0 )
		return stock::text ( );

	stock::text file = stage_file ( in.from, in.from.prims [ reader ], stock::text ( "inputs:file" ) );
	int32_t tile = file.find ( "<UDIM>" );

	return tile < 0 ? file : stock::writer ( ).add ( file.part ( 0, tile ) ).add ( "1001" ).add ( file.part ( tile + 6, file.size ( ) - tile - 6 ) ).take ( );

}

bool models::looks_output ( const usd_scene& in, const stage_prim& shader, const char* const* names, const char* output ) {

	for ( int32_t i = 0; i < LOOKS_NAMES && names [ i ]; i++ ) {

		looks_input at = { shader.path, stock::text ( names [ i ] ) };

		if ( looks_follow ( in, at ) )
			return at.name == output;

	}

	return false;

}

models::weave_part models::looks_part ( const usd_scene& in, const stage_prim& shader, const char* const* names ) {

	const char* const outputs [ 4 ] = { "outputs:r", "outputs:g", "outputs:b", "outputs:a" };

	for ( int32_t k = 0; k < 4; k++ )
		if ( looks_output ( in, shader, names, outputs [ k ] ) )
			return static_cast < weave_part > ( k );

	return weave_part::GRAY;

}

void models::looks_finish ( const usd_scene& in, const stage_prim& shader, gathered_look& out ) {

	const char* const metals [ LOOKS_NAMES ] = { "inputs:metallic", "inputs:metalness", "inputs:base_metalness", nullptr };
	const char* const roughs [ LOOKS_NAMES ] = { "inputs:roughness", "inputs:specular_roughness", nullptr, nullptr };
	const char* const clears [ LOOKS_NAMES ] = { "inputs:opacity", "inputs:geometry_opacity", nullptr, nullptr };
	const char* const shades [ LOOKS_NAMES ] = { "inputs:occlusion", nullptr, nullptr, nullptr };
	const char* const cuts [ LOOKS_NAMES ] = { "inputs:opacityThreshold", nullptr, nullptr, nullptr };
	int32_t metal = -1;
	int32_t rough = -1;
	int32_t shade = -1;
	int32_t clear = -1;
	usd_value value;
	stock::text metal_file = looks_picture ( in, shader, metals, metal );
	stock::text rough_file = looks_picture ( in, shader, roughs, rough );
	stock::text clear_file = looks_picture ( in, shader, clears, clear );
	stock::text shade_file = looks_picture ( in, shader, shades, shade );

	if ( looks_number ( in, shader, cuts, value ) && value.numbers.count ( ) == 1 )
		out.cutout = stock::clamp ( fixture_real ( value.numbers [ 0 ], 0.0f ), 0.0f, 1.0f );

	if ( !rough_file.empty ( ) && rough_file == metal_file && looks_output ( in, shader, roughs, "outputs:g" ) && looks_output ( in, shader, metals, "outputs:b" ) ) {

		out.finish = rough_file;
		out.rough = 1.0f;
		out.metal = 1.0f;

		if ( stage_rest ( in.from, in.from.prims [ rough ], stock::text ( "inputs:scale" ), value ) && value.numbers.count ( ) == 4 )
			out.rough = stock::clamp ( fixture_real ( value.numbers [ 1 ], 1.0f ), 0.0f, 1.0f );

		if ( stage_rest ( in.from, in.from.prims [ metal ], stock::text ( "inputs:scale" ), value ) && value.numbers.count ( ) == 4 )
			out.metal = stock::clamp ( fixture_real ( value.numbers [ 2 ], 1.0f ), 0.0f, 1.0f );

	} else {

		out.rough_image = { rough_file, looks_part ( in, shader, roughs ), false };
		out.metal_image = { metal_file, looks_part ( in, shader, metals ), false };

	}

	out.clear_image = { clear_file, looks_part ( in, shader, clears ), false };

	if ( shade_file.empty ( ) || !looks_output ( in, shader, shades, "outputs:r" ) )
		return;

	out.shade_image = shade_file;

	if ( stage_rest ( in.from, in.from.prims [ shade ], stock::text ( "inputs:scale" ), value ) && value.numbers.count ( ) == 4 )
		out.shade_strength = stock::clamp ( fixture_real ( value.numbers [ 0 ], 1.0f ), 0.0f, 1.0f );

}

stock::text models::looks_uv ( const usd_scene& in, const stage_prim& reader ) {

	looks_input at = { reader.path, stock::text ( "inputs:st" ) };

	for ( int32_t step = 0; step < LOOKS_FOLLOW_MOST && looks_follow ( in, at ); step++ ) {

		int32_t prim = stage_prim_at ( in.from, at.prim );
		stock::text name = prim >= 0 ? stage_word ( in.from, in.from.prims [ prim ], stock::text ( "inputs:varname" ) ) : stock::text ( );
		looks_input next = { at.prim, stock::text ( "inputs:varname" ) };

		if ( name.empty ( ) && prim >= 0 && looks_follow ( in, next ) && stage_prim_at ( in.from, next.prim ) >= 0 )
			name = stage_word ( in.from, in.from.prims [ stage_prim_at ( in.from, next.prim ) ], next.name );

		if ( !name.empty ( ) )
			return name;

		if ( prim >= 0 && in.from.prims [ prim ].type == "Shader" )
			at.name = stock::text ( "inputs:in" );

	}

	return stock::text ( );

}

stock::text models::looks_material ( const usd_scene& in, int32_t prim ) {

	const char* const names [ 3 ] = { "material:binding:preview", "material:binding", "material:binding:full" };
	stock::list < stock::text > targets;

	for ( int32_t at = prim; at >= 0; at = in.from.prims [ at ].parent ) {

		for ( const char* name : names ) {

			stage_targets ( in.from, in.from.prims [ at ], stock::text ( name ), false, targets );

			if ( !targets.empty ( ) )
				return targets [ 0 ];

		}

	}

	return stock::text ( );

}

void models::looks_read ( const usd_scene& in, int32_t material, gathered_look& out, stock::text& uv ) {

	const char* const surfaces [ 3 ] = { "outputs:surface", "outputs:glslfx:surface", "outputs:mtlx:surface" };
	const char* const colors [ LOOKS_NAMES ] = { "inputs:diffuseColor", "inputs:base_color", "inputs:baseColor", nullptr };
	const char* const metals [ LOOKS_NAMES ] = { "inputs:metallic", "inputs:metalness", "inputs:base_metalness", nullptr };
	const char* const roughs [ LOOKS_NAMES ] = { "inputs:roughness", "inputs:specular_roughness", nullptr, nullptr };
	const char* const glows [ LOOKS_NAMES ] = { "inputs:emissiveColor", "inputs:emission_color", "inputs:emissive", nullptr };
	const char* const clears [ LOOKS_NAMES ] = { "inputs:opacity", "inputs:geometry_opacity", nullptr, nullptr };
	const char* const bumps [ LOOKS_NAMES ] = { "inputs:normal", "inputs:geometry_normal", nullptr, nullptr };
	const stage_prim& from = in.from.prims [ material ];
	usd_value value;
	int32_t shader = -1;
	int32_t reader = -1;

	out.name = scene_name ( in, from );

	for ( const char* name : surfaces ) {

		looks_input at = { from.path, stock::text ( name ) };

		for ( int32_t step = 0; shader < 0 && step < LOOKS_FOLLOW_MOST && looks_follow ( in, at ); step++ ) {

			int32_t prim = stage_prim_at ( in.from, at.prim );

			if ( prim >= 0 && in.from.prims [ prim ].type == "Shader" )
				shader = prim;

		}

	}

	if ( shader < 0 )
		return;

	const stage_prim& held = in.from.prims [ shader ];

	out.image = looks_picture ( in, held, colors, reader );

	if ( !out.image.empty ( ) ) {

		uv = looks_uv ( in, in.from.prims [ reader ] );

		if ( stage_rest ( in.from, in.from.prims [ reader ], stock::text ( "inputs:scale" ), value ) && value.numbers.count ( ) == 4 )
			for ( int32_t k = 0; k < 3; k++ )
				out.color [ k ] = stock::clamp ( fixture_real ( value.numbers [ k ], 1.0f ), 0.0f, 1.0f );

	} else {

		for ( int32_t k = 0; k < 3; k++ )
			out.color [ k ] = held.type == "Shader" && stage_word ( in.from, held, stock::text ( "info:id" ) ) == "UsdPreviewSurface" ? 0.18f : 0.8f;

		if ( looks_number ( in, held, colors, value ) && value.numbers.count ( ) == 3 )
			for ( int32_t k = 0; k < 3; k++ )
				out.color [ k ] = stock::clamp ( fixture_real ( value.numbers [ k ], 1.0f ), 0.0f, 1.0f );

	}

	out.bumps = looks_picture ( in, held, bumps, reader );

	if ( !out.bumps.empty ( ) && stage_rest ( in.from, in.from.prims [ reader ], stock::text ( "inputs:scale" ), value ) && value.numbers.count ( ) == 4 )
		out.bump_scale = stock::clamp ( fixture_real ( value.numbers [ 0 ] * 0.5, 1.0f ), 0.0f, 8.0f );

	out.glow_image = looks_picture ( in, held, glows, reader );

	if ( looks_number ( in, held, metals, value ) && value.numbers.count ( ) == 1 )
		out.metal = stock::clamp ( fixture_real ( value.numbers [ 0 ], 0.0f ), 0.0f, 1.0f );

	if ( looks_number ( in, held, roughs, value ) && value.numbers.count ( ) == 1 )
		out.rough = stock::clamp ( fixture_real ( value.numbers [ 0 ], 0.5f ), 0.0f, 1.0f );

	if ( looks_number ( in, held, clears, value ) && value.numbers.count ( ) == 1 )
		out.color [ 3 ] = stock::clamp ( fixture_real ( value.numbers [ 0 ], 1.0f ), 0.0f, 1.0f );

	looks_finish ( in, held, out );

	bool lit = looks_number ( in, held, glows, value ) && value.numbers.count ( ) == 3;

	for ( int32_t k = 0; k < 3; k++ )
		out.glow [ k ] = !out.glow_image.empty ( ) ? 1.0f : lit ? stock::clamp ( fixture_real ( value.numbers [ k ], 0.0f ), 0.0f, 1000.0f ) : 0.0f;

	if ( out.glow_image.empty ( ) || !stage_rest ( in.from, in.from.prims [ reader ], stock::text ( "inputs:scale" ), value ) || value.numbers.count ( ) != 4 )
		return;

	for ( int32_t k = 0; k < 3; k++ )
		out.glow [ k ] = stock::clamp ( fixture_real ( value.numbers [ k ], 1.0f ), 0.0f, 1000.0f );

}

void models::looks_paint ( const usd_scene& in, int32_t prim, gathered_look& out ) {

	usd_value value;

	if ( !stage_rest ( in.from, in.from.prims [ prim ], stock::text ( "primvars:displayColor" ), value ) || value.numbers.count ( ) < 3 )
		return;

	stock::text over = stage_meta_word ( in.from, in.from.prims [ prim ], stock::text ( "primvars:displayColor" ), "interpolation" );

	out.name = stock::writer ( ).add ( in.from.prims [ prim ].name ).add ( " color" ).take ( );

	if ( in.from.prims [ prim ].type == "Mesh" && ( over == "faceVarying" || over == "uniform" || over == "vertex" || over == "varying" ) )
		return;

	for ( int32_t k = 0; k < 3; k++ )
		out.color [ k ] = stock::clamp ( fixture_real ( value.numbers [ k ], 1.0f ), 0.0f, 1.0f );

}

void models::looks_image ( const usd_scene& in, const stock::text& place, model& out ) {

	model_image made;

	if ( !in.from.boxed || place.empty ( ) || !package_file ( in.from.packed, place, made.bytes ) || made.bytes.empty ( ) )
		return;

	for ( const model_image& one : out.images )
		if ( one.name == place )
			return;

	made.name = place;
	made.source = out.images.count ( );
	out.images.push ( stock::move ( made ) );

}

int32_t models::looks_of ( usd_scene& in, int32_t prim, int32_t mesh, model& out ) {

	stock::text bound = looks_material ( in, prim );
	int32_t material = bound.empty ( ) ? -1 : stage_prim_at ( in.from, bound );
	int32_t key = material >= 0 ? material : -2 - mesh;
	gathered_look made;
	scene_look held;

	for ( int32_t i = 0; i < in.looks.count ( ); i++ )
		if ( in.looks [ i ].material == key )
			return i;

	if ( in.looks.count ( ) >= GATHER_LOOKS_MOST )
		return 0;

	if ( material >= 0 )
		looks_read ( in, material, made, held.uv );
	else
		looks_paint ( in, mesh, made );

	if ( made.name.empty ( ) )
		return 0;

	looks_image ( in, made.image, out );
	looks_image ( in, made.bumps, out );
	looks_image ( in, made.glow_image, out );
	looks_image ( in, made.finish, out );
	looks_image ( in, made.shade_image, out );
	looks_image ( in, made.rough_image.file, out );
	looks_image ( in, made.metal_image.file, out );
	looks_image ( in, made.clear_image.file, out );
	held.material = key;
	in.looks.push ( held );
	in.shape.looks.push ( stock::move ( made ) );
	in.shape.groups.push ( stock::list < gathered_corner > ( ) );

	return in.looks.count ( ) - 1;

}