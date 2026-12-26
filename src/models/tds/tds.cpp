#include "models/tds/tds.h"
#include "models/tds_moves/tds_moves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::tds_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return tds_read ( bytes.data ( ), bytes.count ( ), stock::path_parent ( path ), out, why );

}

bool models::tds_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	tds_reading state;

	out = model ( );
	state.bytes = bytes;
	state.folder = folder;

	if ( tds_parse ( state, size, why ) && tds_build ( state, out, why ) )
		return gather_finish ( out, why );

	out = model ( );

	return false;

}

bool models::tds_next ( const tds_reading& state, int64_t& at, int64_t end, tds_chunk& out ) {

	if ( at + TDS_HEAD > end )
		return false;

	int64_t size = stock::read_le32 ( state.bytes + at + 2 );

	if ( size < TDS_HEAD )
		return false;

	out.kind = stock::read_le16 ( state.bytes + at );
	out.from = at + TDS_HEAD;
	out.end = stock::min ( at + size, end );
	at = out.end;

	return true;

}

int32_t models::tds_two ( const tds_reading& state, int64_t at, int64_t end ) {

	return at + 2 <= end ? stock::read_le16 ( state.bytes + at ) : 0;

}

float models::tds_real ( const tds_reading& state, int64_t at, int64_t end ) {

	float value = 0.0f;

	if ( at + 4 > end )
		return 0.0f;

	stock::bytes_copy ( &value, state.bytes + at, 4 );

	return stock::is_finite ( value ) ? value : 0.0f;

}

stock::text models::tds_name ( const tds_reading& state, int64_t& at, int64_t end ) {

	int64_t from = at;

	while ( at < end && at - from < TDS_NAME_MOST && state.bytes [ at ] != 0 )
		at++;

	stock::text name ( reinterpret_cast < const char* > ( state.bytes + from ), static_cast < int32_t > ( at - from ) );

	at++;

	return name;

}

bool models::tds_parse ( tds_reading& state, int64_t size, stock::text& why ) {

	int64_t start = 0;
	tds_chunk file;
	tds_chunk one;

	if ( !state.bytes || size < TDS_HEAD || size > GATHER_FILE_MOST || !tds_next ( state, start, size, file ) || file.kind != TDS_FILE ) {

		why = stock::text ( "the file is not a 3DS file" );

		return false;

	}

	gather_look ( state.shape, stock::text ( ) );

	for ( int64_t at = file.from; tds_next ( state, at, file.end, one ); ) {

		tds_chunk held;

		if ( one.kind == TDS_MOVES && state.nodes.empty ( ) )
			tds_moves_read ( state, one );

		if ( one.kind != TDS_SCENE )
			continue;

		for ( int64_t from = one.from; tds_next ( state, from, one.end, held ); )
			if ( held.kind == TDS_LOOK )
				tds_look ( state, held );

		for ( int64_t from = one.from; tds_next ( state, from, one.end, held ); )
			if ( held.kind == TDS_OBJECT && !tds_object ( state, held, why ) )
				return false;

	}

	return true;

}

bool models::tds_color ( const tds_reading& state, const tds_chunk& holder, float* out ) {

	bool found = false;
	tds_chunk one;

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		bool whole = one.kind == TDS_COLOR_BYTE || one.kind == TDS_COLOR_BYTE_LINEAR;

		if ( !whole && one.kind != TDS_COLOR_FLOAT && one.kind != TDS_COLOR_FLOAT_LINEAR )
			continue;

		if ( one.end - one.from < ( whole ? 3 : 12 ) || ( found && one.kind != TDS_COLOR_BYTE && one.kind != TDS_COLOR_FLOAT ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = whole ? static_cast < float > ( state.bytes [ one.from + k ] ) / 255.0f : stock::clamp ( tds_real ( state, one.from + k * 4, one.end ), 0.0f, 1.0f );

		found = true;

	}

	return found;

}

float models::tds_part ( const tds_reading& state, const tds_chunk& holder, float fallback ) {

	tds_chunk one;

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		if ( one.kind == TDS_PERCENT_WHOLE )
			return stock::clamp ( static_cast < float > ( tds_two ( state, one.from, one.end ) ) / 100.0f, 0.0f, 1.0f );

		if ( one.kind == TDS_PERCENT_FLOAT )
			return stock::clamp ( tds_real ( state, one.from, one.end ), 0.0f, 1.0f );

	}

	return fallback;

}

stock::text models::tds_image ( const tds_reading& state, const tds_chunk& holder ) {

	tds_chunk one;

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		if ( one.kind != TDS_IMAGE_FILE )
			continue;

		int64_t from = one.from;

		return tds_name ( state, from, one.end );

	}

	return stock::text ( );

}

void models::tds_look ( tds_reading& state, const tds_chunk& holder ) {

	tds_chunk one;
	gathered_look made;
	bool own = false;

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		int64_t from = one.from;

		if ( one.kind == TDS_LOOK_NAME )
			made.name = tds_name ( state, from, one.end );
		else if ( one.kind == TDS_LOOK_COLOR )
			tds_color ( state, one, made.color );
		else if ( one.kind == TDS_LOOK_SHINE )
			made.rough = stock::max ( 1.0f - tds_part ( state, one, 0.5f ), 0.02f );
		else if ( one.kind == TDS_LOOK_CLEAR )
			made.color [ 3 ] = 1.0f - tds_part ( state, one, 0.0f );
		else if ( one.kind == TDS_LOOK_LIGHTS_ITSELF && tds_color ( state, one, made.glow ) )
			own = true;
		else if ( one.kind == TDS_LOOK_LIGHTS_ITSELF || one.kind == TDS_LOOK_GLOW )
			made.glow [ 0 ] = stock::max ( made.glow [ 0 ], one.kind == TDS_LOOK_GLOW ? tds_part ( state, one, 0.0f ) : 1.0f );
		else if ( one.kind == TDS_LOOK_IMAGE )
			made.image = tds_image ( state, one );
		else if ( one.kind == TDS_LOOK_GLOW_IMAGE )
			made.glow_image = tds_image ( state, one );

	}

	float light = made.glow [ 0 ];

	for ( int32_t k = 0; k < 3 && ( !own || !made.glow_image.empty ( ) ); k++ )
		made.glow [ k ] = made.glow_image.empty ( ) ? made.color [ k ] * light : 1.0f;

	if ( !made.image.empty ( ) )
		for ( int32_t k = 0; k < 3; k++ )
			made.color [ k ] = 1.0f;

	int32_t place = gather_look ( state.shape, made.name );

	if ( place > 0 )
		state.shape.looks [ place ] = made;

}

bool models::tds_object ( tds_reading& state, const tds_chunk& holder, stock::text& why ) {

	int64_t at = holder.from;
	tds_chunk one;
	tds_mesh made;

	made.name = tds_name ( state, at, holder.end );

	while ( tds_next ( state, at, holder.end, one ) ) {

		if ( one.kind == TDS_LIGHT )
			tds_light ( state, one, made.name );

		if ( one.kind == TDS_CAMERA )
			tds_camera ( state, one, made.name );

		if ( one.kind != TDS_MESH )
			continue;

		if ( !tds_mesh_read ( state, one, made, why ) )
			return false;

		if ( !made.faces.empty ( ) )
			state.meshes.push ( stock::move ( made ) );

		return true;

	}

	return true;

}

stock::vector3 models::tds_place ( const tds_reading& state, int64_t at, int64_t end ) {

	return tds_turned ( { tds_real ( state, at, end ), tds_real ( state, at + 4, end ), tds_real ( state, at + 8, end ) } );

}

void models::tds_light ( tds_reading& state, const tds_chunk& holder, const stock::text& name ) {

	tds_fixture made;
	tds_chunk one;
	tds_chunk parts = holder;
	bool fades = false;

	if ( holder.end - holder.from < 12 || state.fixtures.count ( ) >= MODEL_FIXTURES_MOST )
		return;

	made.name = name;
	made.place = tds_place ( state, holder.from, holder.end );
	parts.from += 12;
	tds_color ( state, parts, made.color );

	for ( int64_t at = parts.from; tds_next ( state, at, holder.end, one ); ) {

		if ( one.kind == TDS_LIGHT_OFF )
			return;

		if ( one.kind == TDS_LIGHT_SPOT && one.end - one.from >= 20 ) {

			made.aimed = true;
			made.aim = tds_place ( state, one.from, one.end );
			made.inner = tds_real ( state, one.from + 12, one.end );
			made.cone = tds_real ( state, one.from + 16, one.end );

		}

		fades = fades || one.kind == TDS_LIGHT_FADES;

		if ( one.kind == TDS_LIGHT_REACH )
			made.range = tds_real ( state, one.from, one.end );

		if ( one.kind == TDS_LIGHT_TIMES )
			made.strength = tds_real ( state, one.from, one.end );

	}

	made.range = fades ? made.range : 0.0f;
	state.fixtures.push ( stock::move ( made ) );

}

void models::tds_camera ( tds_reading& state, const tds_chunk& holder, const stock::text& name ) {

	tds_fixture made;

	if ( holder.end - holder.from < 32 || state.fixtures.count ( ) >= MODEL_FIXTURES_MOST )
		return;

	made.name = name;
	made.camera = true;
	made.aimed = true;
	made.place = tds_place ( state, holder.from, holder.end );
	made.aim = tds_place ( state, holder.from + 12, holder.end );
	made.roll = tds_real ( state, holder.from + 24, holder.end );
	made.lens = tds_real ( state, holder.from + 28, holder.end );
	state.fixtures.push ( stock::move ( made ) );

}

void models::tds_matrix ( const tds_reading& state, const tds_chunk& holder, tds_mesh& out ) {

	stock::vector3 columns [ 4 ];

	if ( holder.end - holder.from < 48 )
		return;

	for ( int32_t c = 0; c < 4; c++ )
		columns [ c ] = tds_place ( state, holder.from + c * 12, holder.end );

	out.matrix.columns [ 0 ] = { columns [ 0 ].x, columns [ 0 ].y, columns [ 0 ].z, 0.0f };
	out.matrix.columns [ 1 ] = { columns [ 2 ].x, columns [ 2 ].y, columns [ 2 ].z, 0.0f };
	out.matrix.columns [ 2 ] = { -columns [ 1 ].x, -columns [ 1 ].y, -columns [ 1 ].z, 0.0f };
	out.matrix.columns [ 3 ] = { columns [ 3 ].x, columns [ 3 ].y, columns [ 3 ].z, 1.0f };
	out.placed = true;

}

bool models::tds_mesh_read ( tds_reading& state, const tds_chunk& holder, tds_mesh& out, stock::text& why ) {

	tds_chunk one;

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		int64_t count = stock::min ( static_cast < int64_t > ( tds_two ( state, one.from, one.end ) ), ( one.end - one.from - 2 ) / ( one.kind == TDS_PLACES ? 8 : 12 ) );

		if ( one.kind == TDS_POINTS ) {

			out.points.clear ( );

			for ( int64_t i = 0; i < count; i++ ) {

				int64_t from = one.from + 2 + i * 12;

				out.points.push ( tds_real ( state, from, one.end ) );
				out.points.push ( tds_real ( state, from + 8, one.end ) );
				out.points.push ( -tds_real ( state, from + 4, one.end ) );

			}

		} else if ( one.kind == TDS_PLACES ) {

			out.places.clear ( );

			for ( int64_t i = 0; i < count * 2; i++ )
				out.places.push ( tds_real ( state, one.from + 2 + i * 4, one.end ) );

		} else if ( one.kind == TDS_FACES ) {

			tds_faces ( state, one, out );

		} else if ( one.kind == TDS_MATRIX ) {

			tds_matrix ( state, one, out );

		}

	}

	int32_t points = out.points.count ( ) / 3;

	for ( int32_t corner : out.faces ) {

		if ( corner < points )
			continue;

		why = stock::writer ( ).add ( "in the mesh " ).add ( out.name ).add ( ", a face names point " ).number ( corner ).add ( " of " ).number ( points ).take ( );

		return false;

	}

	if ( out.places.count ( ) / 2 < points )
		out.places.clear ( );

	return true;

}

void models::tds_faces ( tds_reading& state, const tds_chunk& holder, tds_mesh& out ) {

	int64_t count = stock::min ( static_cast < int64_t > ( tds_two ( state, holder.from, holder.end ) ), ( holder.end - holder.from - 2 ) / 8 );
	int32_t faces = static_cast < int32_t > ( stock::max ( count, static_cast < int64_t > ( 0 ) ) );
	int64_t at = holder.from + 2 + static_cast < int64_t > ( faces ) * 8;
	tds_chunk one;

	out.faces.clear ( );
	out.looks.fill ( faces, 0 );
	out.smoothing.fill ( faces, 0u );

	for ( int32_t i = 0; i < faces; i++ )
		for ( int32_t k = 0; k < 3; k++ )
			out.faces.push ( tds_two ( state, holder.from + 2 + i * 8 + k * 2, holder.end ) );

	while ( tds_next ( state, at, holder.end, one ) ) {

		int64_t from = one.from;

		if ( one.kind == TDS_FACE_LOOK ) {

			int32_t look = gather_look ( state.shape, tds_name ( state, from, one.end ) );
			int32_t named = tds_two ( state, from, one.end );

			for ( int32_t i = 0; i < named && from + 4 + i * 2 <= one.end; i++ ) {

				int32_t face = tds_two ( state, from + 2 + i * 2, one.end );

				if ( face < faces )
					out.looks [ face ] = look;

			}

		} else if ( one.kind == TDS_SMOOTHING ) {

			for ( int32_t i = 0; i < faces && from + 4 + static_cast < int64_t > ( i ) * 4 <= one.end; i++ )
				out.smoothing [ i ] = stock::read_le32 ( state.bytes + from + static_cast < int64_t > ( i ) * 4 );

		}

	}

}

void models::tds_normals ( const tds_mesh& mesh, stock::list < float >& out, stock::list < int32_t >& facing_of ) {

	int32_t points = mesh.points.count ( ) / 3;
	int32_t faces = mesh.faces.count ( ) / 3;
	stock::list < int32_t > first;
	stock::list < int32_t > next;
	stock::list < stock::vector3 > facings;

	out.clear ( );
	facing_of.clear ( );
	first.fill ( points, -1 );
	next.fill ( faces * 3, -1 );

	for ( int32_t c = 0; c < faces * 3; c++ ) {

		int32_t point = mesh.faces [ c ];

		next [ c ] = first [ point ];
		first [ point ] = c;

	}

	for ( int32_t f = 0; f < faces; f++ ) {

		stock::vector3 corner [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = mesh.points.data ( ) + mesh.faces [ f * 3 + k ] * 3;

			corner [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		facings.push ( stock::cross ( corner [ 1 ] - corner [ 0 ], corner [ 2 ] - corner [ 0 ] ) );

	}

	for ( int32_t c = 0; c < faces * 3; c++ ) {

		uint32_t groups = mesh.smoothing [ c / 3 ];
		stock::vector3 facing = facings [ c / 3 ];
		int32_t known = -1;
		int32_t seen = 0;

		for ( int32_t other = groups ? first [ mesh.faces [ c ] ] : -1; other >= 0 && seen < TDS_NEIGHBORS_MOST; other = next [ other ], seen++ )
			if ( other / 3 != c / 3 && ( mesh.smoothing [ other / 3 ] & groups ) )
				facing = facing + facings [ other / 3 ];

		facing = stock::length ( facing ) > MODEL_FLAT_NORMAL ? stock::normalize ( facing ) : stock::vector3 { 0.0f, 1.0f, 0.0f };
		seen = 0;

		for ( int32_t other = first [ mesh.faces [ c ] ]; other >= 0 && known < 0 && seen < TDS_NEIGHBORS_MOST; other = next [ other ], seen++ ) {

			const float* held = other < c ? out.data ( ) + facing_of [ other ] * 3 : nullptr;

			if ( held && held [ 0 ] == facing.x && held [ 1 ] == facing.y && held [ 2 ] == facing.z )
				known = facing_of [ other ];

		}

		facing_of.push ( known >= 0 ? known : out.count ( ) / 3 );

		if ( known >= 0 )
			continue;

		out.push ( facing.x );
		out.push ( facing.y );
		out.push ( facing.z );

	}

}

bool models::tds_shape ( tds_reading& state, const tds_mesh& mesh, int32_t node, const stock::matrix4& placed, model& out, stock::text& why ) {

	stock::list < int32_t > facing_of;
	gathering& shape = state.shape;
	int32_t faces = mesh.faces.count ( ) / 3;
	int32_t base = out.vertices.count ( );
	int32_t first_index = out.indices.count ( );

	shape.positions = mesh.points;
	shape.uvs = mesh.places;
	tds_normals ( mesh, shape.normals, facing_of );

	for ( stock::list < gathered_corner >& group : shape.groups )
		group.clear ( );

	for ( int32_t f = 0; f < faces; f++ ) {

		shape.look = mesh.looks [ f ];
		shape.face.clear ( );

		for ( int32_t k = 0; k < 3; k++ ) {

			gathered_corner one;

			one.position = mesh.faces [ f * 3 + k ];
			one.uv = mesh.places.empty ( ) ? -1 : one.position;
			one.normal = facing_of [ f * 3 + k ];
			shape.face.push ( one );

		}

		gather_face ( shape );

	}

	if ( !gather_build ( shape, state.folder, node, -1, out, why ) )
		return false;

	if ( stock::determinant ( placed ) < 0.0f )
		gather_turn_over ( out, first_index );

	model_place ( out, base, placed );

	return true;

}

bool models::tds_build ( tds_reading& state, model& out, stock::text& why ) {

	tds_moves_build ( state, out );

	for ( const tds_mesh& mesh : state.meshes ) {

		bool put = false;

		for ( const tds_node& node : state.nodes ) {

			stock::matrix4 undo;

			if ( node.kind != TDS_NODE_OBJECT || !( node.name == mesh.name ) || !tds_moves_undo ( node, mesh, undo ) )
				continue;

			if ( !tds_shape ( state, mesh, node.place, out.nodes [ node.place ].rest_world * undo, out, why ) )
				return false;

			put = true;

		}

		if ( put )
			continue;

		model_node node;

		node.name = mesh.name;

		if ( !tds_shape ( state, mesh, out.nodes.count ( ), stock::matrix4 ( ), out, why ) )
			return false;

		out.nodes.push ( stock::move ( node ) );

	}

	for ( tds_fixture& fixture : state.fixtures ) {

		if ( fixture.range > 0.0f )
			continue;

		model_bounds ( out );
		fixture.range = 2.0f * stock::length ( stock::vector3 { out.high [ 0 ] - out.low [ 0 ], out.high [ 1 ] - out.low [ 1 ], out.high [ 2 ] - out.low [ 2 ] } );

	}

	tds_moves_fixtures ( state, out );

	return true;

}

void models::tds_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	tds_reading state;
	stock::text why;

	out.clear ( );

	if ( !gather_file ( path, bytes ) )
		return;

	state.bytes = bytes.data ( );

	if ( tds_parse ( state, bytes.count ( ), why ) )
		gather_sides ( state.shape, stock::path_parent ( path ), out );

}