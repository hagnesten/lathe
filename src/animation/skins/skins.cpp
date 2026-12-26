#include "animation/skins/skins.h"
#include "animation/molds/molds.h"
#include "animation/bones/bones.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool animation::skins_is ( const world::world& in, world::entity one ) {

	return in.types.skin_2d >= 0 && world::world_has ( in, one, in.types.skin_2d );

}

bool animation::skins_held ( const world::world& in, world::entity one ) {

	lathe::skin_2d kept;

	if ( !skins_is ( in, one ) || !world::cells_read ( in, one, in.types.skin_2d, kept ) )
		return false;

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		if ( world::cells_link ( in, kept.bones [ s ] ).valid ( ) )
			return true;

	return false;

}

int32_t animation::skins_vertex_count ( uint32_t columns, uint32_t rows ) {

	return static_cast < int32_t > ( ( columns + 1 ) * ( rows + 1 ) );

}

int32_t animation::skins_count ( const skin_data& data ) {

	return data.own ? data.mesh.points.count ( ) : skins_vertex_count ( data.columns, data.rows );

}

void animation::skins_place ( const skin_data& data, const float* size, const float* pivot, int32_t index, float& x, float& y, float& u, float& v ) {

	if ( !data.own ) {

		skins_local ( size, pivot, data.columns, data.rows, index, x, y, u, v );

		return;

	}

	u = data.mesh.points [ index ].x;
	v = data.mesh.points [ index ].y;
	x = ( u - pivot [ 0 ] ) * size [ 0 ];
	y = ( v - pivot [ 1 ] ) * size [ 1 ];

}

void animation::skins_near ( const skin_data& data, int32_t index, stock::list < int32_t >& out ) {

	if ( data.own ) {

		webs_around ( data.mesh, index, out );

		return;

	}

	int32_t across = static_cast < int32_t > ( data.columns ) + 1;

	out.clear ( );

	if ( index % across > 0 )
		out.push ( index - 1 );

	if ( index % across < across - 1 )
		out.push ( index + 1 );

	if ( index >= across )
		out.push ( index - across );

	if ( index / across < static_cast < int32_t > ( data.rows ) )
		out.push ( index + across );

}

void animation::skins_web ( const world::world& in, world::entity one, const skin_data& data, web& out ) {

	float size [ 2 ] = { };
	float pivot [ 2 ] = { };

	if ( data.own )
		out = data.mesh;
	else
		webs_grid ( data.columns, data.rows, out );

	skins_sprite ( in, one, size, pivot );

	float wide = stock::abs ( size [ 0 ] );
	float high = stock::abs ( size [ 1 ] );

	out.stretch = wide > 0.0f && high > 0.0f && stock::is_finite ( wide / high ) ? wide / high : 1.0f;

}

bool animation::skins_read ( const world::world& in, world::entity one, skin_data& out, stock::text& why ) {

	lathe::skin_2d held;

	out = skin_data ( );

	if ( !world::cells_read ( in, one, in.types.skin_2d, held ) ) {

		why = stock::text ( "the entity has no skin_2d" );

		return false;

	}

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		out.bones [ s ] = world::cells_link ( in, held.bones [ s ] );

	world::store_handle weights = world::cells_handle ( held.weights );
	world::store_handle binds = world::cells_handle ( held.binds );

	out.columns = held.columns;
	out.rows = held.rows;

	if ( out.columns < 1 || out.rows < 1 || out.columns > SKINS_GRID_MOST || out.rows > SKINS_GRID_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a skin's grid is 1 to 64 cells each way, this one is " ).natural ( out.columns ).add ( " by " ).natural ( out.rows ).get ( ) );

		return false;

	}

	world::store_handle mesh = world::cells_handle ( held.mesh );
	int32_t mesh_size = world::store_size ( in.data, mesh );

	if ( mesh_size > 0 ) {

		if ( !webs_decode ( world::store_bytes ( in.data, mesh ), mesh_size, out.mesh, why ) )
			return false;

		out.own = true;

	}

	int32_t count = skins_count ( out );
	int32_t weight_size = world::store_size ( in.data, weights );

	if ( weight_size > 0 ) {

		if ( !skins_weights_decode ( world::store_bytes ( in.data, weights ), weight_size, count, out.vertices, why, out.own ? "mesh" : "grid" ) )
			return false;

		out.weighted = true;

	}

	int32_t bind_size = world::store_size ( in.data, binds );

	if ( bind_size > 0 ) {

		if ( bind_size != SKINS_BONES * SKINS_BIND_BYTES ) {

			why = stock::text ( stock::writer ( ).add ( "the binds hold " ).number ( bind_size ).add ( " bytes, a skin's are " ).number ( SKINS_BONES * SKINS_BIND_BYTES ).get ( ) );

			return false;

		}

		const uint8_t* bytes = world::store_bytes ( in.data, binds );

		for ( int32_t s = 0; s < SKINS_BONES; s++ ) {

			float values [ 6 ] = { };

			stock::bytes_copy ( values, bytes + s * SKINS_BIND_BYTES, SKINS_BIND_BYTES );

			for ( int32_t k = 0; k < 6; k++ ) {

				if ( stock::is_finite ( values [ k ] ) )
					continue;

				why = stock::text ( stock::writer ( ).add ( "the bind of slot " ).number ( s ).add ( " is not a number" ).get ( ) );

				return false;

			}

			for ( int32_t k = 0; k < 4; k++ )
				out.binds [ s ].m [ k ] = values [ k ];

			out.binds [ s ].x = values [ 4 ];
			out.binds [ s ].y = values [ 5 ];

		}

		for ( int32_t s = 0; s < SKINS_BONES && !out.bound; s++ )
			out.bound = out.bones [ s ].valid ( );

	}

	return true;

}

bool animation::skins_weights_decode ( const uint8_t* bytes, int32_t size, int32_t count, stock::list < skin_vertex >& out, stock::text& why, const char* on ) {

	out.clear ( );

	if ( size != count * SKINS_VERTEX_BYTES ) {

		why = stock::text ( stock::writer ( ).add ( "the weights hold " ).number ( size ).add ( " bytes but the " ).add ( on ).add ( "'s " ).number ( count ).add ( " points need " ).number ( count * SKINS_VERTEX_BYTES ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		skin_vertex one;
		const uint8_t* at = bytes + i * SKINS_VERTEX_BYTES;
		uint32_t total = 0;

		stock::bytes_copy ( one.slots, at, 4 );
		stock::bytes_copy ( one.weights, at + 4, 8 );

		for ( int32_t k = 0; k < SKINS_INFLUENCES; k++ ) {

			if ( one.weights [ k ] == 0 )
				continue;

			if ( one.slots [ k ] >= SKINS_BONES ) {

				why = stock::text ( stock::writer ( ).add ( "point " ).number ( i ).add ( " leans on slot " ).natural ( one.slots [ k ] ).add ( " but a skin has " ).number ( SKINS_BONES ).get ( ) );

				return false;

			}

			total += one.weights [ k ];

		}

		if ( total != 0 && total != SKINS_WHOLE ) {

			why = stock::text ( stock::writer ( ).add ( "the weights of point " ).number ( i ).add ( " add up to " ).natural ( total ).add ( ", not " ).natural ( SKINS_WHOLE ).get ( ) );

			return false;

		}

		out.push ( one );

	}

	return true;

}

void animation::skins_weights_encode ( const stock::list < skin_vertex >& vertices, stock::list < uint8_t >& out ) {

	out.clear ( );
	out.fill ( vertices.count ( ) * SKINS_VERTEX_BYTES, 0 );

	for ( int32_t i = 0; i < vertices.count ( ); i++ ) {

		stock::bytes_copy ( out.data ( ) + i * SKINS_VERTEX_BYTES, vertices [ i ].slots, 4 );
		stock::bytes_copy ( out.data ( ) + i * SKINS_VERTEX_BYTES + 4, vertices [ i ].weights, 8 );

	}

}

void animation::skins_local ( const float* size, const float* pivot, uint32_t columns, uint32_t rows, int32_t index, float& x, float& y, float& u, float& v ) {

	int32_t across = static_cast < int32_t > ( columns ) + 1;
	int32_t column = index % across;
	int32_t row = index / across;

	u = static_cast < float > ( column ) / static_cast < float > ( columns );
	v = static_cast < float > ( row ) / static_cast < float > ( rows );
	x = ( u - pivot [ 0 ] ) * size [ 0 ];
	y = ( v - pivot [ 1 ] ) * size [ 1 ];

}

void animation::skins_sprite ( const world::world& in, world::entity one, float* size, float* pivot ) {

	lathe::sprite_2d held;

	world::cells_read ( in, one, in.types.sprite_2d, held );
	size [ 0 ] = held.size.x;
	size [ 1 ] = held.size.y;
	pivot [ 0 ] = held.pivot.x;
	pivot [ 1 ] = held.pivot.y;

}

void animation::skins_triangles ( uint32_t columns, uint32_t rows, stock::list < int32_t >& out ) {

	int32_t across = static_cast < int32_t > ( columns ) + 1;

	out.clear ( );

	for ( int32_t row = 0; row < static_cast < int32_t > ( rows ); row++ ) {

		for ( int32_t column = 0; column < static_cast < int32_t > ( columns ); column++ ) {

			int32_t a = row * across + column;
			int32_t b = a + 1;
			int32_t c = a + across;
			int32_t d = c + 1;
			const int32_t made [ 6 ] = { a, b, d, a, d, c };

			out.add ( made, 6 );

		}

	}

}

bool animation::skins_mesh ( const world::world& in, world::entity one, skin_mesh& out ) {

	skin_data data;
	stock::text why;
	float size [ 2 ] = { };
	float pivot [ 2 ] = { };

	out.points.clear ( );
	out.corners.clear ( );
	out.triangles.clear ( );

	if ( !skins_read ( in, one, data, why ) )
		return false;

	affine_2d now = affine_placed ( world::transforms_world ( in, one ) );
	affine_2d places [ SKINS_BONES ];
	int32_t first = -1;
	int32_t count = skins_count ( data );
	stock::list < float > moves;
	bool shaped = molds_sum ( in, one, data, moves );

	skins_sprite ( in, one, size, pivot );
	out.columns = data.columns;
	out.rows = data.rows;
	out.own = data.own;

	for ( int32_t s = 0; s < SKINS_BONES && data.bound; s++ ) {

		if ( !data.bones [ s ].valid ( ) )
			continue;

		places [ s ] = bones_place ( in, data.bones [ s ] );

		if ( first < 0 )
			first = s;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		float x = 0.0f;
		float y = 0.0f;
		float u = 0.0f;
		float v = 0.0f;
		double wx = 0.0;
		double wy = 0.0;
		double total = 0.0;

		skins_place ( data, size, pivot, i, x, y, u, v );
		out.corners.push ( u );
		out.corners.push ( v );

		if ( shaped ) {

			x += moves [ i * 2 ] * size [ 0 ];
			y += moves [ i * 2 + 1 ] * size [ 1 ];

		}

		for ( int32_t k = 0; k < SKINS_INFLUENCES && first >= 0; k++ ) {

			int32_t slot = data.weighted ? data.vertices [ i ].slots [ k ] : k == 0 ? first : SKINS_NO_SLOT;
			double weight = data.weighted ? static_cast < double > ( data.vertices [ i ].weights [ k ] ) / static_cast < double > ( SKINS_WHOLE ) : k == 0 ? 1.0 : 0.0;

			if ( slot >= SKINS_BONES || !( weight > 0.0 ) || !data.bones [ slot ].valid ( ) )
				continue;

			const skin_bind& bind = data.binds [ slot ];
			float bx = bind.m [ 0 ] * x + bind.m [ 2 ] * y + bind.x;
			float by = bind.m [ 1 ] * x + bind.m [ 3 ] * y + bind.y;
			double px = 0.0;
			double py = 0.0;

			affine_point ( places [ slot ], static_cast < double > ( bx ), static_cast < double > ( by ), px, py );
			wx += px * weight;
			wy += py * weight;
			total += weight;

		}

		if ( total > 0.0 ) {

			out.points.push ( wx / total );
			out.points.push ( wy / total );

			continue;

		}

		affine_point ( now, static_cast < double > ( x ), static_cast < double > ( y ), wx, wy );
		out.points.push ( wx );
		out.points.push ( wy );

	}

	if ( data.own )
		out.triangles = data.mesh.corners;
	else
		skins_triangles ( data.columns, data.rows, out.triangles );

	return true;

}

animation::affine_2d animation::skins_lean ( const world::world& in, world::entity one, const skin_data& data, int32_t index ) {

	affine_2d made;
	float total = 0.0f;
	int32_t first = 0;

	while ( first < SKINS_BONES && !data.bones [ first ].valid ( ) )
		first++;

	for ( float& part : made.m )
		part = 0.0f;

	for ( int32_t k = 0; k < SKINS_INFLUENCES && data.bound; k++ ) {

		int32_t slot = data.weighted ? data.vertices [ index ].slots [ k ] : k == 0 ? first : SKINS_NO_SLOT;
		float weight = data.weighted ? static_cast < float > ( data.vertices [ index ].weights [ k ] ) / static_cast < float > ( SKINS_WHOLE ) : k == 0 ? 1.0f : 0.0f;

		if ( slot >= SKINS_BONES || !( weight > 0.0f ) || !data.bones [ slot ].valid ( ) )
			continue;

		affine_2d bind;

		for ( int32_t m = 0; m < 4; m++ )
			bind.m [ m ] = data.binds [ slot ].m [ m ];

		affine_2d moved = affine_then ( bones_place ( in, data.bones [ slot ] ), bind );

		for ( int32_t m = 0; m < 4; m++ )
			made.m [ m ] += moved.m [ m ] * weight;

		total += weight;

	}

	if ( !( total > 0.0f ) )
		return affine_placed ( world::transforms_world ( in, one ) );

	for ( float& part : made.m )
		part /= total;

	return made;

}

bool animation::skins_bind ( world::world& in, world::entity one, const world::entity* bones, int32_t count, stock::text& why ) {

	if ( count < 1 || count > SKINS_BONES ) {

		why = stock::text ( stock::writer ( ).add ( "a skin follows 1 to " ).number ( SKINS_BONES ).add ( " bones" ).get ( ) );

		return false;

	}

	affine_2d skin = affine_placed ( world::transforms_world ( in, one ) );
	float values [ SKINS_BONES * 6 ] = { };

	for ( int32_t s = 0; s < SKINS_BONES; s++ ) {

		values [ s * 6 ] = 1.0f;
		values [ s * 6 + 3 ] = 1.0f;

	}

	for ( int32_t s = 0; s < count; s++ ) {

		affine_2d inverse;

		if ( !bones_is ( in, bones [ s ] ) ) {

			why = stock::text ( stock::writer ( ).add ( "slot " ).number ( s ).add ( " is not an entity with a bone_2d" ).get ( ) );

			return false;

		}

		for ( int32_t other = 0; other < s; other++ ) {

			if ( bones [ other ] != bones [ s ] )
				continue;

			why = stock::text ( "a bone is named twice" );

			return false;

		}

		if ( !affine_invert ( bones_place ( in, bones [ s ] ), inverse ) ) {

			why = stock::text ( "a bone is scaled to nothing, so the skin cannot be bound to it" );

			return false;

		}

		affine_2d bind = affine_then ( inverse, skin );

		for ( int32_t k = 0; k < 4; k++ )
			values [ s * 6 + k ] = bind.m [ k ];

		values [ s * 6 + 4 ] = static_cast < float > ( bind.x );
		values [ s * 6 + 5 ] = static_cast < float > ( bind.y );

	}

	lathe::skin_2d held;

	if ( !skins_is ( in, one ) )
		world::world_add ( in, one, in.types.skin_2d );

	if ( !world::cells_read ( in, one, in.types.skin_2d, held ) ) {

		why = stock::text ( "the skin_2d could not be added" );

		return false;

	}

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		held.bones [ s ] = world::cells_entity ( s < count ? bones [ s ] : world::entity ( ) );

	world::cells_write ( in, one, in.types.skin_2d, held );

	world::store_handle handle = world::cells_handle ( held.binds );

	if ( !world::store_put ( in.data, handle, values, static_cast < int32_t > ( sizeof ( values ) ) ) ) {

		why = stock::text ( "the binds could not be stored" );

		return false;

	}

	world::cells_hold ( held.binds, handle );

	return world::cells_write ( in, one, in.types.skin_2d, held );

}

bool animation::skins_weights_write ( world::world& in, world::entity one, uint32_t columns, uint32_t rows, const stock::list < skin_vertex >& vertices ) {

	stock::list < uint8_t > bytes;
	lathe::skin_2d held;

	if ( !world::cells_read ( in, one, in.types.skin_2d, held ) || columns < 1 || rows < 1 || columns > SKINS_GRID_MOST || rows > SKINS_GRID_MOST || vertices.count ( ) != skins_vertex_count ( columns, rows ) )
		return false;

	world::store_handle handle = world::cells_handle ( held.weights );

	skins_weights_encode ( vertices, bytes );

	if ( !world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) ) )
		return false;

	world::store_handle mesh = world::cells_handle ( held.mesh );

	world::store_put ( in.data, mesh, nullptr, 0 );
	world::cells_hold ( held.weights, handle );
	world::cells_hold ( held.mesh, mesh );
	held.columns = columns;
	held.rows = rows;

	return world::cells_write ( in, one, in.types.skin_2d, held );

}

bool animation::skins_weights_keep ( world::world& in, world::entity one, const skin_data& data, const stock::list < skin_vertex >& vertices ) {

	return data.own ? skins_mesh_write ( in, one, data.mesh, vertices ) : skins_weights_write ( in, one, data.columns, data.rows, vertices );

}

bool animation::skins_mesh_write ( world::world& in, world::entity one, const web& mesh, const stock::list < skin_vertex >& vertices ) {

	stock::list < uint8_t > bytes;
	lathe::skin_2d held;
	stock::text why;

	if ( !world::cells_read ( in, one, in.types.skin_2d, held ) || !webs_whole ( mesh, why ) || ( !vertices.empty ( ) && vertices.count ( ) != mesh.points.count ( ) ) )
		return false;

	world::store_handle shape = world::cells_handle ( held.mesh );
	world::store_handle weights = world::cells_handle ( held.weights );

	webs_encode ( mesh, bytes );

	if ( !world::store_put ( in.data, shape, bytes.data ( ), bytes.count ( ) ) )
		return false;

	skins_weights_encode ( vertices, bytes );

	if ( !world::store_put ( in.data, weights, bytes.data ( ), bytes.count ( ) ) )
		return false;

	world::cells_hold ( held.mesh, shape );
	world::cells_hold ( held.weights, weights );

	return world::cells_write ( in, one, in.types.skin_2d, held );

}

int32_t animation::skins_slot_of ( const skin_data& data, world::entity bone ) {

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		if ( data.bones [ s ].valid ( ) && data.bones [ s ] == bone )
			return s;

	return -1;

}