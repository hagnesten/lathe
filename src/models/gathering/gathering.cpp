#include "models/gathering/gathering.h"
#include "models/facets/facets.h"
#include "content/packs/mounting/mounting.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::gather_file ( const stock::text& path, stock::list < uint8_t >& out ) {

	int64_t size = 0;

	out.clear ( );

	return content::mounting_size ( path, size ) == os::file_error::NONE && size >= 0 && size <= GATHER_FILE_MOST && content::mounting_load ( path, out ) == os::file_error::NONE;

}

int32_t models::gather_look ( gathering& state, const stock::text& name ) {

	for ( int32_t i = 0; i < state.looks.count ( ); i++ )
		if ( state.looks [ i ].name == name )
			return i;

	if ( state.looks.count ( ) >= GATHER_LOOKS_MOST )
		return 0;

	gathered_look made;

	made.name = name;
	state.looks.push ( made );
	state.groups.push ( stock::list < gathered_corner > ( ) );

	return state.looks.count ( ) - 1;

}

void models::gather_flat ( gathering& state ) {

	bool missing = false;

	for ( const gathered_corner& one : state.face )
		missing = missing || one.normal < 0;

	if ( !missing )
		return;

	if ( state.smooth ) {

		state.smoothed = true;

		return;

	}

	float facing [ 3 ] = { 0.0f, 0.0f, 0.0f };

	polygon_facing ( state.outline.data ( ), state.face.count ( ), facing );

	float length = stock::sqrt ( facing [ 0 ] * facing [ 0 ] + facing [ 1 ] * facing [ 1 ] + facing [ 2 ] * facing [ 2 ] );

	if ( length > MODEL_FLAT_NORMAL ) {

		for ( int32_t k = 0; k < 3; k++ )
			facing [ k ] /= length;

	} else {

		facing [ 0 ] = 0.0f;
		facing [ 1 ] = 1.0f;
		facing [ 2 ] = 0.0f;

	}

	int32_t flat = state.flats.count ( ) / 3;

	state.flats.add ( facing, 3 );

	for ( gathered_corner& one : state.face )
		if ( one.normal < 0 )
			one.flat = flat;

}

void models::gather_face ( gathering& state ) {

	stock::list < gathered_corner >& group = state.groups [ state.look ];

	state.outline.clear ( );

	for ( const gathered_corner& one : state.face )
		state.outline.add ( state.positions.data ( ) + one.position * 3, 3 );

	gather_flat ( state );
	polygon_triangulate ( state.outline.data ( ), state.face.count ( ), state.cut );

	for ( int32_t corner : state.cut.triangles )
		group.push ( state.face [ corner ] );

	while ( state.faces.count ( ) <= state.look )
		state.faces.push ( stock::list < int32_t > ( ) );

	if ( !state.cut.triangles.empty ( ) )
		state.faces [ state.look ].push ( state.cut.triangles.count ( ) / 3 );

}

void models::gather_smooth ( model& made, int32_t base, int32_t first_index, const stock::list < bool >& smoothed ) {

	for ( int32_t v = base; v < made.vertices.count ( ); v++ )
		if ( smoothed [ v - base ] )
			for ( int32_t k = 0; k < 3; k++ )
				made.vertices [ v ].normal [ k ] = 0.0f;

	for ( int32_t i = first_index; i + 2 < made.indices.count ( ); i += 3 ) {

		int32_t corner [ 3 ] = { static_cast < int32_t > ( made.indices [ i ] ), static_cast < int32_t > ( made.indices [ i + 1 ] ), static_cast < int32_t > ( made.indices [ i + 2 ] ) };

		if ( !smoothed [ corner [ 0 ] - base ] && !smoothed [ corner [ 1 ] - base ] && !smoothed [ corner [ 2 ] - base ] )
			continue;

		const float* a = made.vertices [ corner [ 0 ] ].position;
		const float* b = made.vertices [ corner [ 1 ] ].position;
		const float* c = made.vertices [ corner [ 2 ] ].position;
		float one [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float two [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float facing [ 3 ] = { one [ 1 ] * two [ 2 ] - one [ 2 ] * two [ 1 ], one [ 2 ] * two [ 0 ] - one [ 0 ] * two [ 2 ], one [ 0 ] * two [ 1 ] - one [ 1 ] * two [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ )
			if ( smoothed [ corner [ k ] - base ] )
				for ( int32_t axis = 0; axis < 3; axis++ )
					made.vertices [ corner [ k ] ].normal [ axis ] += facing [ axis ];

	}

	for ( int32_t v = base; v < made.vertices.count ( ); v++ ) {

		if ( !smoothed [ v - base ] )
			continue;

		float* normal = made.vertices [ v ].normal;
		float length = stock::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		if ( length > MODEL_FLAT_NORMAL ) {

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] /= length;

		} else {

			normal [ 0 ] = 0.0f;
			normal [ 1 ] = 1.0f;
			normal [ 2 ] = 0.0f;

		}

	}

}

stock::text models::gather_name ( const stock::text& file ) {

	stock::writer out;

	for ( int32_t i = 0; i < file.size ( ); i++ )
		out.letter ( file [ i ] == '\\' ? '/' : file [ i ] );

	return out.take ( );

}

bool models::gather_place ( const stock::text& folder, const stock::text& file, stock::text& name, stock::text& path ) {

	name = gather_name ( file );
	path = stock::path_is_absolute ( name ) ? name : stock::path_join ( folder, name );

	if ( name.empty ( ) || content::mounting_exists ( path ) )
		return !name.empty ( );

	stock::text near = stock::path_name ( name );
	stock::text beside = stock::path_join ( folder, near );

	if ( near.empty ( ) || !content::mounting_exists ( beside ) )
		return false;

	name = near;
	path = beside;

	return true;

}

int32_t models::gather_image ( const stock::text& folder, const stock::text& file, model& made ) {

	model_image one;
	stock::text path;
	stock::text named = gather_name ( file );

	for ( int32_t i = 0; i < made.images.count ( ) && !named.empty ( ); i++ )
		if ( made.images [ i ].name == named )
			return i;

	if ( file.empty ( ) || !gather_place ( folder, file, one.name, path ) )
		return -1;

	for ( int32_t i = 0; i < made.images.count ( ); i++ )
		if ( made.images [ i ].name == one.name )
			return i;

	if ( !gather_file ( path, one.bytes ) || one.bytes.empty ( ) )
		return -1;

	one.source = made.images.count ( );
	made.images.push ( stock::move ( one ) );

	return made.images.count ( ) - 1;

}

void models::gather_weave ( const gathered_look& look, const stock::text& folder, model& made, model_part& part ) {

	if ( part.finish < 0 ) {

		weave_thread rough { gather_image ( folder, look.rough_image.file, made ), look.rough_image.part, look.rough_image.over };
		weave_thread metal { gather_image ( folder, look.metal_image.file, made ), look.metal_image.part, look.metal_image.over };

		part.finish = weaving_finish ( made, rough, metal );

		if ( part.finish >= 0 && rough.image >= 0 )
			part.rough = 1.0f;

		if ( part.finish >= 0 && metal.image >= 0 )
			part.metal = 1.0f;

	}

	weave_thread clear { gather_image ( folder, look.clear_image.file, made ), look.clear_image.part, look.clear_image.over };
	bool cuts = false;

	if ( clear.image < 0 )
		return;

	part.image = weaving_cover ( made, part.image, clear, cuts );

	if ( cuts && part.cutout <= 0.0f )
		part.cutout = WEAVE_CUT;

}

void models::gather_sides ( const gathering& state, const stock::text& folder, stock::list < stock::text >& out ) {

	for ( const gathered_look& one : state.looks ) {

		const stock::text* maps [ ] = { &one.image, &one.bumps, &one.glow_image, &one.finish, &one.shade_image, &one.rough_image.file, &one.metal_image.file, &one.clear_image.file };

		for ( const stock::text* map : maps ) {

			stock::text name;
			stock::text path;

			gather_place ( folder, *map, name, path );

			if ( !name.empty ( ) && !stock::path_is_absolute ( name ) && out.find ( name ) < 0 )
				out.push ( name );

		}

	}

}

void models::gather_tint ( const gathering& state, const gathered_corner& corner, uint16_t* out ) {

	const stock::vector4 tint = corner.tint >= 0 && corner.tint < state.tints.count ( ) ? state.tints [ corner.tint ] : stock::vector4 { 1.0f, 1.0f, 1.0f, 1.0f };

	out [ 0 ] = model_tint ( tint.x );
	out [ 1 ] = model_tint ( tint.y );
	out [ 2 ] = model_tint ( tint.z );
	out [ 3 ] = model_tint ( tint.w );

}

bool models::gather_build ( gathering& state, const stock::text& folder, int32_t node, int32_t skin, model& out, stock::text& why ) {

	int32_t points = state.positions.count ( ) / 3;
	int32_t places = state.uvs.count ( ) / 2;
	int32_t normals = state.normals.count ( ) / 3;
	int32_t flats = state.flats.count ( ) / 3;
	int32_t limit = ( 1 << GATHER_INDEX_BITS ) - 2;
	bool shared = points < limit && places < limit && normals + flats < limit;
	stock::lookup seen;
	stock::list < bool > smoothed;
	stock::list < int32_t > before;
	int32_t base = out.vertices.count ( );
	int32_t first_index = out.indices.count ( );

	state.point_of.clear ( );

	for ( int32_t g = 0; g < state.groups.count ( ); g++ ) {

		const stock::list < gathered_corner >& group = state.groups [ g ];

		if ( group.empty ( ) )
			continue;

		const gathered_look& look = state.looks [ g ];
		model_part part;

		part.first_index = out.indices.count ( );

		if ( out.indices.count ( ) > GATHER_INDICES_MOST - group.count ( ) ) {

			why = stock::text ( "the model has too many triangles" );

			return false;

		}

		for ( const gathered_corner& one : group ) {

			int32_t facing = one.normal >= 0 ? one.normal + 1 : one.flat >= 0 ? normals + one.flat + 1 : 0;
			uint64_t key = static_cast < uint64_t > ( one.position + 1 ) | ( static_cast < uint64_t > ( one.uv + 1 ) << GATHER_INDEX_BITS ) | ( static_cast < uint64_t > ( facing ) << ( GATHER_INDEX_BITS * 2 ) );
			int32_t first = shared ? stock::lookup_find ( seen, key ) : -1;
			int32_t known = first;
			model_vertex made;

			gather_tint ( state, one, made.tint );

			for ( int32_t tried = 0; known >= 0 && !stock::bytes_equal ( out.vertices [ known ].tint, made.tint, sizeof ( made.tint ) ); tried++ )
				known = tried < GATHER_TINTS_TRIED ? before [ known - base ] : -1;

			if ( known >= 0 ) {

				out.indices.push ( static_cast < uint32_t > ( known ) );

				continue;

			}

			if ( out.vertices.count ( ) >= MODEL_VERTICES_MOST ) {

				why = stock::text ( "the model has too many points" );

				return false;

			}

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = state.positions [ one.position * 3 + k ];

			if ( one.uv >= 0 ) {

				made.uv [ 0 ] = state.uvs [ one.uv * 2 ];
				made.uv [ 1 ] = 1.0f - state.uvs [ one.uv * 2 + 1 ];

			}

			if ( one.normal >= 0 )
				for ( int32_t k = 0; k < 3; k++ )
					made.normal [ k ] = state.normals [ one.normal * 3 + k ];
			else if ( one.flat >= 0 )
				for ( int32_t k = 0; k < 3; k++ )
					made.normal [ k ] = state.flats [ one.flat * 3 + k ];

			if ( shared )
				stock::lookup_set ( seen, key, out.vertices.count ( ) );

			out.indices.push ( static_cast < uint32_t > ( out.vertices.count ( ) ) );
			out.vertices.push ( made );
			before.push ( first );
			state.point_of.push ( one.position );
			smoothed.push ( one.normal < 0 && one.flat < 0 );

		}

		part.index_count = out.indices.count ( ) - part.first_index;

		if ( g < state.faces.count ( ) )
			part.faces = stock::move ( state.faces [ g ] );

		facets_settle ( part );
		part.material = look.name;
		part.node = node;
		part.skin = skin;
		part.metal = look.metal;
		part.rough = look.rough;
		part.bump_scale = look.bump_scale;

		for ( int32_t k = 0; k < 4; k++ )
			part.color [ k ] = look.color [ k ];

		for ( int32_t k = 0; k < 3; k++ )
			part.glow [ k ] = look.glow [ k ];

		part.image = gather_image ( folder, look.image, out );
		part.bumps = gather_image ( folder, look.bumps, out );
		part.glow_image = gather_image ( folder, look.glow_image, out );
		part.finish = gather_image ( folder, look.finish, out );
		part.shade_image = gather_image ( folder, look.shade_image, out );
		part.shade_strength = look.shade_strength;
		part.cutout = look.cutout;
		gather_weave ( look, folder, out, part );
		out.parts.push ( part );

	}

	state.faces.clear ( );

	if ( state.smoothed )
		gather_smooth ( out, base, first_index, smoothed );

	model_tangents ( out, base, first_index );

	return true;

}

void models::gather_turn_over ( model& out, int32_t first_index ) {

	for ( int32_t i = first_index; i + 2 < out.indices.count ( ); i += 3 )
		stock::swap ( out.indices [ i + 1 ], out.indices [ i + 2 ] );

}

bool models::gather_finish ( model& out, stock::text& why ) {

	bool faces = !out.indices.empty ( );

	if ( !faces )
		why = stock::text ( "the file has no faces" );

	if ( !faces || !model_valid ( out, why ) ) {

		out = model ( );

		return false;

	}

	if ( !out.binds.empty ( ) ) {

		while ( out.binds.count ( ) < out.vertices.count ( ) )
			out.binds.push ( model_bind ( ) );

		model_skin_rest ( out );

	}

	weaving_prune ( out );
	model_bounds ( out );

	return true;

}