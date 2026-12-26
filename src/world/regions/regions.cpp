#include "world/regions/regions.h"
#include "world/beside/beside.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/links/transforms/transforms.h"
#include "world/passage/passage.h"
#include "world/queries/queries.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/sorting/sorting.h"

double world::regions_away ( const lathe::scene_region& what, stock::vector3d middle, bool flat, stock::vector3d from ) {

	double x = stock::max ( 0.0, stock::abs ( from.x - middle.x ) - what.size.x * 0.5 );
	double y = stock::max ( 0.0, stock::abs ( from.y - middle.y ) - what.size.y * 0.5 );
	double z = flat ? 0.0 : stock::max ( 0.0, stock::abs ( from.z - middle.z ) - what.size.z * 0.5 );

	return stock::sqrt ( x * x + y * y + z * z );

}

void world::regions_visitors ( world& in, stock::list < stock::vector3d >& out ) {

	const int32_t kinds [ 3 ] = { in.types.scene_visitor, in.types.camera_3d, in.types.camera_2d };

	for ( int32_t i = 0; i < 3; i++ ) {

		query_walk walk;
		query_chunk chunk;

		if ( i == 1 && !out.empty ( ) )
			return;

		while ( kinds [ i ] >= 0 && query_each ( in, kinds [ i ], walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				if ( !world_has ( in, chunk.ids [ r ], in.types.resting ) )
					out.push ( transforms_world ( in, chunk.ids [ r ] ).position );

	}

}

void world::regions_gather ( world& in, stock::list < region_wish >& out ) {

	stock::list < stock::vector3d > visitors;
	query_walk walk;
	query_chunk chunk;

	while ( query_each ( in, in.types.scene_region, walk, chunk ) ) {

		if ( visitors.empty ( ) )
			regions_visitors ( in, visitors );

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			entity one = chunk.ids [ r ];
			lathe::scene_region what;
			region_wish made;

			if ( world_has ( in, one, in.types.resting ) || !cells_read ( in, one, in.types.scene_region, what ) )
				continue;

			const char* name = cells_text ( in, what.scene );

			made.name = stock::hash_of ( name );
			made.file = passage_find ( in, name );

			if ( !name [ 0 ] || in.scenes_missed.find ( made.name ) >= 0 )
				continue;

			if ( made.file < 0 && !in.scene_problem.empty ( ) )
				continue;

			if ( made.file < 0 ) {

				in.scenes_missed.push ( made.name );
				in.scene_problem = stock::writer ( ).add ( "a scene region names " ).add ( name ).add ( ", which is not a scene of this game" ).take ( );

				continue;

			}

			bool flat = world_has ( in, one, in.types.position_2d );
			stock::vector3d middle = transforms_world ( in, one ).position;

			made.name = stock::hash_of ( in.scene_files [ made.file ].name );
			made.pace = what.pace;
			made.away = -1.0;

			for ( const stock::vector3d& from : visitors ) {

				double away = regions_away ( what, middle, flat, from );

				made.away = made.away < 0.0 ? away : stock::min ( made.away, away );

			}

			if ( made.away < 0.0 || made.away > static_cast < double > ( what.ahead ) + stock::max ( 0.0f, what.slack ) )
				continue;

			made.near = made.away <= static_cast < double > ( what.ahead );
			out.push ( made );

		}

	}

	stock::sort_stable ( out, [ ] ( const region_wish& a, const region_wish& b ) { return a.away < b.away || ( a.away == b.away && a.name < b.name ); } );

}

void world::regions_step ( world& in ) {

	own_beside all;
	own_open_scene first;
	lathe::network network;
	stock::list < region_wish > wishes;

	cells_resource ( in, in.types.beside, all );

	if ( in.types.scene_region < 0 || ( cells_resource ( in, in.types.network, network ) && network.role == lathe::NETWORK_CLIENT ) )
		return;

	if ( !in.scene_problem.empty ( ) )
		return;

	regions_gather ( in, wishes );
	cells_resource ( in, in.types.open_scene, first );

	for ( int32_t i = 0; i < BESIDE_MOST; i++ ) {

		bool wished = false;

		if ( all.names [ i ] == 0 || !( all.regions & ( 1u << i ) ) )
			continue;

		for ( const region_wish& one : wishes )
			wished = wished || one.name == all.names [ i ];

		if ( !wished )
			beside_shut ( in, all.names [ i ] );

	}

	cells_resource ( in, in.types.beside, all );

	if ( !in.scene_problem.empty ( ) )
		return;

	for ( const region_wish& one : wishes ) {

		int32_t slot = -1;
		bool open = one.name == first.name;

		for ( int32_t i = BESIDE_MOST - 1; i >= 0; i-- ) {

			open = open || all.names [ i ] == one.name;
			slot = all.names [ i ] == 0 ? i : slot;

		}

		if ( open || !one.near )
			continue;

		if ( slot < 0 )
			return;

		if ( !beside_open ( in, one.file, one.pace ) ) {

			in.scenes_missed.push ( one.name );

			return;

		}

		cells_resource ( in, in.types.beside, all );
		all.regions |= 1u << slot;
		cells_resource_put ( in, in.types.beside, all );

		return;

	}

}