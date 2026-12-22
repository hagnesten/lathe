#include "play/stepping/stepping.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"

void play::stepping_tick ( world::world& in ) {

	lathe::tick clock;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.stepped_3d < 0 || in.types.skeleton_3d < 0 || !world::cells_resource ( in, in.types.tick, clock ) )
		return;

	world::query_add ( all, in.types.stepped_3d, world::query_access::WRITE );
	world::query_add ( all, in.types.skeleton_3d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::stepped_3d stepped;
			lathe::skeleton_3d posed;

			world::cells_read ( in, chunk.ids [ r ], in.types.stepped_3d, stepped );
			world::cells_read ( in, chunk.ids [ r ], in.types.skeleton_3d, posed );

			world::store_handle held = world::cells_handle ( stepped.held );
			world::store_handle from = world::cells_handle ( posed.pose );
			double now = static_cast < double > ( clock.number ) * clock.step + static_cast < double > ( stepped.start );
			int32_t size = world::store_size ( in.data, from );

			if ( size <= 0 || !( stepped.rate > 0.0f ) || ( world::store_size ( in.data, held ) == size && stepping_frame ( now, stepped.rate ) == stepping_frame ( now - clock.step, stepped.rate ) ) )
				continue;

			world::store_put ( in.data, held, world::store_bytes ( in.data, from ), size );
			world::cells_hold ( stepped.held, held );
			world::cells_write ( in, chunk.ids [ r ], in.types.stepped_3d, stepped );

		}

	}

}

int64_t play::stepping_frame ( double seconds, float rate ) {

	return static_cast < int64_t > ( stock::floor ( seconds * static_cast < double > ( rate ) + STEPPING_CLOSE ) );

}

void play::stepping_materials ( const char* words, stock::list < stock::name >& out ) {

	stock::text all ( words ? words : "" );
	int32_t start = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= all.size ( ); i++ ) {

		if ( i < all.size ( ) && all [ i ] != ';' )
			continue;

		int32_t from = start;
		int32_t to = i;

		while ( from < to && all [ from ] == ' ' )
			from++;

		while ( to > from && all [ to - 1 ] == ' ' )
			to--;

		if ( to > from )
			out.push ( stock::name ( all.part ( from, to - from ) ) );

		start = i + 1;

	}

}

bool play::stepping_split ( const world::world& in, world::entity one, graphics::mesh_item& item, graphics::mesh_item& held ) {

	lathe::stepped_3d stepped;

	if ( !world::cells_read ( in, one, in.types.stepped_3d, stepped ) || !( stepped.rate > 0.0f ) )
		return false;

	stepping_materials ( world::store_text ( in.data, world::cells_handle ( stepped.materials ) ), item.materials );

	if ( item.materials.empty ( ) ) {

		stepping_drawn ( in, one, item );

		return false;

	}

	held = item;
	item.others = true;
	stepping_drawn ( in, one, held );

	return true;

}

void play::stepping_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::stepped_3d stepped;
	lathe::skeleton_3d posed;
	animation::pose held;

	if ( !world::cells_read ( in, one, in.types.stepped_3d, stepped ) || !( stepped.rate > 0.0f ) )
		return;

	if ( item.animated )
		item.clip_time = static_cast < float > ( static_cast < double > ( stepping_frame ( static_cast < double > ( item.clip_time ), stepped.rate ) ) / static_cast < double > ( stepped.rate ) );

	if ( !world::cells_read ( in, one, in.types.skeleton_3d, posed ) || item.pose.empty ( ) )
		return;

	world::store_handle from = world::cells_handle ( stepped.held );

	if ( !animation::skeletons_pose_read ( world::store_bytes ( in.data, from ), world::store_size ( in.data, from ), static_cast < int32_t > ( posed.joints ), static_cast < int32_t > ( posed.weights ), held ) )
		return;

	item.pose = stock::move ( held.locals );
	item.weights = stock::move ( held.weights );

}