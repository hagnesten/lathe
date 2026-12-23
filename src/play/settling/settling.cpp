#include "play/settling/settling.h"
#include "sdk/lathe/lathe.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/positions/positions.h"
#include "stock/memory/bytes/bytes.h"

void play::settling_write ( world::world& in, shared_space& of, jobs::pool* workers ) {

	of.settled.fill ( of.space.bodies.count ( ), 0 );
	of.parts.clear ( );

	if ( of.flat )
		return;

	for ( int32_t t = 0; t < of.tables.count ( ); t++ ) {

		world::table& rows = in.tables [ t ];

		if ( !settling_fits ( in, rows, of.tables [ t ] ) )
			continue;

		for ( int32_t c = 0; c < of.tables [ t ].chunks.count ( ); c++ )
			if ( settling_moved ( of, world::table_entities ( rows, c ), rows.chunks [ c ].rows ) )
				of.parts.push ( settling_open ( in, rows, c, of.tables [ t ] ) );

	}

	jobs::gang_clear ( of.gang );
	jobs::gang_add ( of.gang, of.parts.count ( ), 1 );
	jobs::gang_run ( of.gang, workers, [ & ] ( int32_t, int32_t part, int32_t ) {

		settling_part ( of, of.parts [ part ] );

	} );

}

bool play::settling_fits ( const world::world& in, const world::table& rows, const shared_table& known ) {

	auto has = [ & ] ( int32_t type ) {

		return type >= 0 && world::table_column_of ( rows, type ) != TABLE_NO_COLUMN;

	};

	bool whole = has ( in.types.rigid_body_3d ) && has ( in.types.position ) && has ( in.types.rotation );
	bool plain = !has ( in.types.parent ) && !has ( in.types.handover_2d ) && !has ( in.types.plane_3d ) && !has ( in.types.position_2d ) && !has ( in.types.rotation_2d );

	return !known.above && whole && plain;

}

bool play::settling_moved ( const shared_space& of, const world::entity* ids, int32_t count ) {

	for ( int32_t r = 0; r < count; r++ ) {

		int32_t at = sharing_find ( of, ids [ r ] );

		if ( at != SPACE_NONE && of.space.bodies [ at ].motion != BODIES_FIXED )
			return true;

	}

	return false;

}

play::shared_part play::settling_open ( world::world& in, world::table& rows, int32_t chunk, shared_table& known ) {

	const int32_t types [ 3 ] = { in.types.position, in.types.rotation, in.types.rigid_body_3d };
	world::table_chunk& place = rows.chunks [ chunk ];
	shared_part made;

	made.ids = world::table_entities ( rows, chunk );
	made.rows = place.rows;

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t column = world::table_column_of ( rows, types [ i ] );

		world::table_mark ( place, column, in.tick );
		place.touched [ column ] = world::stamps_touch ( in.stamps, types [ i ] );
		made.world [ i ] = place.memory + rows.columns [ column ].offset;
		made.kept [ i ] = known.chunks [ chunk ].bytes.data ( ) + sharing_column_at ( rows, known, column );

	}

	return made;

}

void play::settling_part ( shared_space& of, const shared_part& part ) {

	for ( int32_t r = 0; r < part.rows; r++ ) {

		int32_t at = sharing_find ( of, part.ids [ r ] );

		if ( at == SPACE_NONE || of.space.bodies [ at ].motion == BODIES_FIXED )
			continue;

		const physics::body& one = of.space.bodies [ at ];
		uint8_t* const* sides [ 2 ] = { part.world, part.kept };

		if ( !settling_reads_back ( one ) )
			continue;

		for ( uint8_t* const* side : sides )
			settling_body ( one, side [ 0 ] + r * SETTLING_POSITION, side [ 1 ] + r * SETTLING_ROTATION, side [ 2 ] + r * static_cast < int32_t > ( sizeof ( lathe::rigid_body_3d ) ) );

		of.settled [ at ] = 1;

	}

}

void play::settling_body ( const physics::body& one, uint8_t* position, uint8_t* rotation, uint8_t* rigid ) {

	stock::vector3d place = physics::frames_whole ( one.place.position, one.block );

	stock::bytes_copy ( position, &place, SETTLING_POSITION );
	stock::bytes_copy ( rotation, &one.place.rotation, SETTLING_ROTATION );
	stock::bytes_copy ( rigid + 20, &one.velocity, 12 );
	stock::bytes_copy ( rigid + 32, &one.angular_velocity, 12 );
	stock::bytes_copy ( rigid + 44, &one.sleep_time, 4 );
	rigid [ 49 ] = one.sleeping ? 1 : 0;

}

bool play::settling_reads_back ( const physics::body& one ) {

	world::placed_transform local;

	local.position = physics::frames_whole ( one.place.position, one.block );
	local.rotation = one.place.rotation;

	world::placed_transform placed = world::transforms_combine ( world::placed_transform ( ), local );
	stock::vector3 block;
	stock::vector3 position = physics::frames_split ( placed.position, block );
	stock::quaternion rotation = stock::normalize ( stock::normalize ( placed.rotation ) );

	return stock::bytes_equal ( &block, &one.block, sizeof ( block ) ) && stock::bytes_equal ( &position, &one.place.position, sizeof ( position ) ) && stock::bytes_equal ( &rotation, &one.place.rotation, sizeof ( rotation ) );

}