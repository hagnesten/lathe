#include "models/volumes/surfacing/surfacing.h"
#include "models/gathering/gathering.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::volume_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return volume_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool models::volume_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	grids_file file;
	stock::writer others;
	int32_t left = 0;

	out = model ( );

	bool fine = grids_open ( bytes, size, file );

	for ( int32_t i = 0; fine && i < file.entries.count ( ); i++ ) {

		grid one;

		fine = grids_head ( file, i, one );

		if ( fine && !( one.kind == "level set" ) ) {

			others.add ( left++ > 0 ? ", " : "" ).add ( one.name.empty ( ) ? stock::text ( "a grid without a name" ) : one.name );

			continue;

		}

		fine = fine && grids_read ( file, i, one );

		if ( fine && !surfacing_build ( one, out, why ) ) {

			out = model ( );

			return false;

		}

	}

	if ( !fine ) {

		out = model ( );
		why = file.problem;

		return false;

	}

	if ( out.indices.empty ( ) ) {

		out = model ( );
		why = left > 0 ? stock::writer ( ).add ( "it holds amounts such as smoke, not a surface (" ).add ( others.get ( ) ).add ( "); Lathe makes models of level sets" ).take ( ) : stock::text ( "it holds no surface" );

		return false;

	}

	if ( !gather_finish ( out, why ) )
		return false;

	if ( left > 0 )
		out.remark = stock::writer ( ).add ( "left out amounts that have no surface: " ).add ( others.get ( ) ).take ( );

	return true;

}

bool models::surfacing_build ( const grid& from, model& out, stock::text& why ) {

	surfacing state;
	model_node node;
	model_part part;

	state.from = &from;
	state.base = out.vertices.count ( );
	part.first_index = out.indices.count ( );
	surfacing_turning ( state );
	surfacing_cells ( state );

	for ( surfacing_cell& cell : state.cells )
		if ( !surfacing_points ( state, cell, out, why ) )
			return false;

	for ( const surfacing_cell& cell : state.cells )
		if ( !surfacing_faces ( state, cell, out, why ) )
			return false;

	if ( out.indices.count ( ) == part.first_index ) {

		out.vertices.resize ( state.base );

		return true;

	}

	node.name = from.name.empty ( ) ? stock::text ( "Surface" ) : from.name;
	part.index_count = out.indices.count ( ) - part.first_index;
	part.material = stock::text ( "Material" );
	part.node = out.nodes.count ( );
	model_tangents ( out, state.base, part.first_index );
	out.nodes.push ( stock::move ( node ) );
	out.parts.push ( part );

	return true;

}

void models::surfacing_turning ( surfacing& state ) {

	const double* m = state.from->turning;
	const double* rows [ 3 ] = { m, m + 4, m + 8 };
	double size = 0.0;

	for ( int32_t i = 0; i < 3; i++ ) {

		const double* a = rows [ ( i + 1 ) % 3 ];
		const double* b = rows [ ( i + 2 ) % 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			state.normals [ i * 3 + k ] = a [ ( k + 1 ) % 3 ] * b [ ( k + 2 ) % 3 ] - a [ ( k + 2 ) % 3 ] * b [ ( k + 1 ) % 3 ];

	}

	for ( int32_t k = 0; k < 3; k++ )
		size += rows [ 0 ] [ k ] * state.normals [ k ];

	state.mirrored = size < 0.0;

	for ( double& one : state.normals )
		one = state.mirrored ? -one : one;

}

void models::surfacing_cells ( surfacing& state ) {

	for ( const grid_block& block : state.from->blocks ) {

		for ( int32_t i = 0; i < SURFACING_CORNERS; i++ ) {

			surfacing_cell made;

			for ( int32_t k = 0; k < 3; k++ )
				made.place [ k ] = block.place [ k ] - ( i >> k & 1 );

			uint64_t key = grids_key ( made.place [ 0 ], made.place [ 1 ], made.place [ 2 ] );

			if ( state.cell_of.has ( key ) )
				continue;

			state.cell_of.set ( key, state.cells.count ( ) );
			state.cells.push ( made );

		}

	}

}

void models::surfacing_sample ( surfacing& state, const surfacing_cell& cell ) {

	const grid& from = *state.from;

	state.samples.resize ( SURFACING_SAMPLES );

	for ( int32_t i = 0; i < SURFACING_CORNERS; i++ ) {

		int32_t side [ 3 ] = { i & 1, i >> 1 & 1, i >> 2 & 1 };
		int32_t place [ 3 ] = { cell.place [ 0 ] + side [ 0 ], cell.place [ 1 ] + side [ 1 ], cell.place [ 2 ] + side [ 2 ] };
		const int32_t* block = from.block_of.find ( grids_key ( place [ 0 ], place [ 1 ], place [ 2 ] ) );
		const float* values = block ? from.values.data ( ) + static_cast < int64_t > ( *block ) * GRIDS_BLOCK : nullptr;
		float filling = values ? 0.0f : grids_filling ( from, place [ 0 ], place [ 1 ], place [ 2 ] );

		for ( int32_t x = side [ 0 ] * 8; x < 8 + side [ 0 ]; x++ )
			for ( int32_t y = side [ 1 ] * 8; y < 8 + side [ 1 ]; y++ )
				for ( int32_t z = side [ 2 ] * 8; z < 8 + side [ 2 ]; z++ )
					state.samples [ ( x * SURFACING_SIDE + y ) * SURFACING_SIDE + z ] = values ? values [ ( x & 7 ) << 6 | ( y & 7 ) << 3 | ( z & 7 ) ] : filling;

	}

}

float models::surfacing_at ( const surfacing& state, int32_t x, int32_t y, int32_t z ) {

	return state.samples [ ( x * SURFACING_SIDE + y ) * SURFACING_SIDE + z ];

}

bool models::surfacing_points ( surfacing& state, surfacing_cell& cell, model& out, stock::text& why ) {

	surfacing_sample ( state, cell );

	for ( int32_t i = 0; i < GRIDS_BLOCK; i++ ) {

		const int32_t local [ 3 ] = { i >> 6, i >> 3 & 7, i & 7 };
		model_vertex made;

		if ( !surfacing_point ( state, cell, local, made ) )
			continue;

		if ( out.vertices.count ( ) >= MODEL_VERTICES_MOST ) {

			why = stock::text ( "its surface has too many points; save it with larger voxels" );

			return false;

		}

		if ( cell.points < 0 ) {

			cell.points = state.points.count ( );
			state.points.resize ( cell.points + GRIDS_BLOCK );

			for ( int32_t k = 0; k < GRIDS_BLOCK; k++ )
				state.points [ cell.points + k ] = -1;

		}

		state.points [ cell.points + i ] = out.vertices.count ( );
		out.vertices.push ( made );

	}

	return true;

}

bool models::surfacing_point ( const surfacing& state, const surfacing_cell& cell, const int32_t* local, model_vertex& out ) {

	float corners [ SURFACING_CORNERS ];
	double middle [ 3 ] = { };
	double slope [ 3 ] = { };
	int32_t within = 0;
	int32_t crossings = 0;

	for ( int32_t i = 0; i < SURFACING_CORNERS; i++ ) {

		corners [ i ] = surfacing_at ( state, local [ 0 ] + ( i & 1 ), local [ 1 ] + ( i >> 1 & 1 ), local [ 2 ] + ( i >> 2 & 1 ) );
		within += corners [ i ] < 0.0f ? 1 : 0;

	}

	if ( within == 0 || within == SURFACING_CORNERS )
		return false;

	for ( int32_t i = 0; i < SURFACING_CORNERS; i++ ) {

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			int32_t other = i | 1 << axis;

			if ( other == i || ( corners [ i ] < 0.0f ) == ( corners [ other ] < 0.0f ) )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				middle [ k ] += k == axis ? static_cast < double > ( corners [ i ] ) / ( static_cast < double > ( corners [ i ] ) - corners [ other ] ) : i >> k & 1;

			crossings++;

		}

	}

	for ( double& one : middle )
		one /= crossings;

	for ( int32_t i = 0; i < SURFACING_CORNERS; i++ ) {

		double near [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			near [ k ] = ( i >> k & 1 ) != 0 ? middle [ k ] : 1.0 - middle [ k ];

		for ( int32_t k = 0; k < 3; k++ )
			slope [ k ] += ( ( i >> k & 1 ) != 0 ? 1.0 : -1.0 ) * near [ ( k + 1 ) % 3 ] * near [ ( k + 2 ) % 3 ] * corners [ i ];

	}

	const double* m = state.from->turning;
	double normal [ 3 ] = { };
	double length = 0.0;

	for ( int32_t k = 0; k < 3; k++ ) {

		double place = m [ 12 + k ];

		for ( int32_t i = 0; i < 3; i++ ) {

			place += ( cell.place [ i ] * 8.0 + local [ i ] + middle [ i ] ) * m [ i * 4 + k ];
			normal [ k ] += slope [ i ] * state.normals [ i * 3 + k ];

		}

		out.position [ k ] = static_cast < float > ( place );
		length += normal [ k ] * normal [ k ];

	}

	length = stock::sqrt ( length );

	for ( int32_t k = 0; k < 3 && length > 0.0 && stock::is_finite ( length ); k++ )
		out.normal [ k ] = static_cast < float > ( normal [ k ] / length );

	return true;

}

bool models::surfacing_faces ( surfacing& state, const surfacing_cell& cell, model& out, stock::text& why ) {

	if ( cell.points < 0 )
		return true;

	surfacing_sample ( state, cell );

	for ( int32_t i = 0; i < GRIDS_BLOCK * 3; i++ ) {

		int32_t axis = i % 3;
		int32_t at = i / 3;
		const int32_t local [ 3 ] = { at >> 6, at >> 3 & 7, at & 7 };
		bool within = surfacing_at ( state, local [ 0 ], local [ 1 ], local [ 2 ] ) < 0.0f;

		if ( within == ( surfacing_at ( state, local [ 0 ] + ( axis == 0 ), local [ 1 ] + ( axis == 1 ), local [ 2 ] + ( axis == 2 ) ) < 0.0f ) )
			continue;

		int32_t corners [ 4 ];
		bool whole = true;

		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t place [ 3 ] = { cell.place [ 0 ] * 8 + local [ 0 ], cell.place [ 1 ] * 8 + local [ 1 ], cell.place [ 2 ] * 8 + local [ 2 ] };

			place [ ( axis + 1 ) % 3 ] -= k == 1 || k == 2 ? 1 : 0;
			place [ ( axis + 2 ) % 3 ] -= k >= 2 ? 1 : 0;
			corners [ k ] = surfacing_found ( state, place [ 0 ], place [ 1 ], place [ 2 ] );
			whole = whole && corners [ k ] >= 0;

		}

		if ( !whole )
			continue;

		if ( out.indices.count ( ) > GATHER_INDICES_MOST - 6 ) {

			why = stock::text ( "its surface has too many triangles; save it with larger voxels" );

			return false;

		}

		surfacing_quad ( corners, within == state.mirrored, out );

	}

	return true;

}

int32_t models::surfacing_found ( const surfacing& state, int32_t x, int32_t y, int32_t z ) {

	const int32_t* cell = state.cell_of.find ( grids_key ( x >> 3, y >> 3, z >> 3 ) );

	if ( !cell || state.cells [ *cell ].points < 0 )
		return -1;

	return state.points [ state.cells [ *cell ].points + ( ( x & 7 ) << 6 | ( y & 7 ) << 3 | ( z & 7 ) ) ];

}

void models::surfacing_quad ( const int32_t* corners, bool turned, model& out ) {

	bool other = surfacing_apart ( out.vertices [ corners [ 1 ] ], out.vertices [ corners [ 3 ] ] ) < surfacing_apart ( out.vertices [ corners [ 0 ] ], out.vertices [ corners [ 2 ] ] );
	const int32_t order [ 2 ] [ 6 ] = { { 0, 1, 2, 0, 2, 3 }, { 1, 2, 3, 1, 3, 0 } };

	for ( int32_t i = 0; i < 6; i++ )
		out.indices.push ( static_cast < uint32_t > ( corners [ order [ other ? 1 : 0 ] [ turned ? 5 - i : i ] ] ) );

}

double models::surfacing_apart ( const model_vertex& a, const model_vertex& b ) {

	double total = 0.0;

	for ( int32_t k = 0; k < 3; k++ )
		total += ( static_cast < double > ( a.position [ k ] ) - b.position [ k ] ) * ( static_cast < double > ( a.position [ k ] ) - b.position [ k ] );

	return total;

}