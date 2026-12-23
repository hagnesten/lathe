#include "play/depths/depths.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"

play::depths_place play::depths_of ( const world::world& in, world::entity one, const world::placed_transform& placed, uint64_t key ) {

	depths_place made;
	lathe::order_2d order;
	lathe::vector2 foot;
	lathe::vector2 group_foot;
	lathe::vector2 axis;
	lathe::vector2 group_axis;
	world::entity group;
	int64_t layers = 0;

	if ( world::cells_read ( in, one, in.types.order_2d, order ) )
		foot = order.foot;

	for ( world::entity at = one; at.valid ( ); at = world::hierarchy_parent ( in, at ) ) {

		if ( !world::cells_read ( in, at, in.types.order_2d, order ) )
			continue;

		bool leans = order.axis.x != 0.0f || order.axis.y != 0.0f;

		if ( order.together ) {

			group = at;
			group_foot = order.foot;
			group_axis = lathe::vector2 ( );
			made.own.layer = layers;

		}

		if ( leans && axis.x == 0.0f && axis.y == 0.0f )
			axis = order.axis;

		if ( leans && group_axis.x == 0.0f && group_axis.y == 0.0f )
			group_axis = order.axis;

		layers += order.layer;

	}

	made.own.z = placed.position.z;
	made.own.along = depths_along ( placed, foot, axis );
	made.own.key = key;
	made.own.index = one.index;

	if ( !group.valid ( ) ) {

		made.own.layer = layers;
		made.group = made.own;

		return made;

	}

	world::placed_transform whole = drawing_place ( in, group );

	made.group.layer = layers - made.own.layer;
	made.group.z = whole.position.z;
	made.group.along = depths_along ( whole, group_foot, group_axis );
	made.group.key = world::scene_key ( in, group );
	made.group.index = group.index;

	return made;

}

double play::depths_along ( const world::placed_transform& placed, const lathe::vector2& foot, const lathe::vector2& axis ) {

	float length = stock::sqrt ( axis.x * axis.x + axis.y * axis.y );

	if ( !( length > 0.0f ) )
		return 0.0;

	stock::vector3 stands = stock::rotate ( placed.rotation, stock::vector3 { foot.x * placed.scale.x, foot.y * placed.scale.y, 0.0f } );

	return -( ( placed.position.x + stands.x ) * axis.x + ( placed.position.y + stands.y ) * axis.y ) / length;

}

int32_t play::depths_compare ( const depths_place& a, const depths_place& b ) {

	int32_t way = depths_compare_marks ( a.group, b.group );

	return way != 0 ? way : depths_compare_marks ( a.own, b.own );

}

int32_t play::depths_compare_marks ( const depths_mark& a, const depths_mark& b ) {

	if ( a.layer != b.layer )
		return a.layer < b.layer ? -1 : 1;

	if ( a.z != b.z )
		return a.z < b.z ? -1 : 1;

	if ( a.along != b.along )
		return a.along < b.along ? -1 : 1;

	if ( a.key != b.key )
		return a.key < b.key ? -1 : 1;

	return a.index == b.index ? 0 : a.index < b.index ? -1 : 1;

}

bool play::depths_touched ( const world::world& in, int32_t type, uint64_t since ) {

	for ( const world::table& rows : in.tables ) {

		int32_t column = world::table_column_of ( rows, type );

		if ( column == TABLE_NO_COLUMN )
			continue;

		for ( const world::table_chunk& chunk : rows.chunks )
			if ( chunk.written [ column ] >= since )
				return true;

	}

	return false;

}