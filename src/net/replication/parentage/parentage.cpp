#include "net/replication/parentage/parentage.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"
#include "world/scenes/scenes.h"
#include "stock/containers/sorting/sorting.h"

net::entity_link net::parentage_read ( const world::world& in, world::entity which, const id_map& ids ) {

	world::entity above = world::hierarchy_parent ( in, which );
	entity_link made;

	if ( !above.valid ( ) )
		return made;

	made.above = ids_net ( ids, above );
	made.kind = link_kind::NETWORK;

	if ( made.above == 0 && world::world_has ( in, above, in.types.scene_entry ) ) {

		made.above = world::scene_key ( in, above );
		made.kind = link_kind::SCENE;

	}

	if ( made.above == 0 )
		return entity_link ( );

	made.order = world::hierarchy_order ( in, which );

	return made;

}

bool net::parentage_same ( const entity_link& a, const entity_link& b ) {

	return a.kind == b.kind && a.above == b.above && a.order == b.order;

}

bool net::parentage_known ( const world::world& in, const entity_link& link, const id_map& ids ) {

	return link.kind != link_kind::NETWORK || world::entities_alive ( in.entities, ids_local ( ids, static_cast < uint32_t > ( link.above ) ) );

}

world::entity net::parentage_find ( const world::world& in, world::entity which, const entity_link& link, const id_map& ids ) {

	if ( link.kind == link_kind::NETWORK )
		return world::world_link ( in, ids_local ( ids, static_cast < uint32_t > ( link.above ) ) );

	if ( link.kind != link_kind::SCENE )
		return world::entity ( );

	world::entity now = world::hierarchy_parent ( in, which );

	return world::world_has ( in, now, in.types.scene_entry ) && world::scene_key ( in, now ) == link.above ? now : world::scenes_find ( in, link.above );

}

void net::parentage_loosen ( world::world& in, world::entity which, const entity_link& link, const id_map& ids ) {

	world::entity now = world::hierarchy_parent ( in, which );

	if ( now.valid ( ) && !( now == parentage_find ( in, which, link, ids ) ) )
		world::hierarchy_set_parent ( in, which, world::entity ( ), 0 );

}

void net::parentage_write ( world::world& in, world::entity which, const entity_link& link, const id_map& ids ) {

	world::entity above = parentage_find ( in, which, link, ids );

	if ( above == world::hierarchy_parent ( in, which ) && ( !above.valid ( ) || world::hierarchy_order ( in, which ) == link.order ) )
		return;

	if ( parentage_depth ( in, above ) + parentage_height ( in, which ) <= TRANSFORMS_DEPTH )
		world::hierarchy_set_parent ( in, which, above, link.order );

}

void net::parentage_put ( const entity_link& link, stock::pack_writer& out ) {

	out.bits ( static_cast < uint32_t > ( link.kind ), 2 );

	if ( link.kind == link_kind::NONE )
		return;

	out.varint ( link.above );
	out.signed_varint ( link.order );

}

bool net::parentage_take ( stock::pack_reader& in, entity_link& out ) {

	uint32_t kind = in.bits ( 2 );

	out = entity_link ( );

	if ( kind == static_cast < uint32_t > ( link_kind::NONE ) )
		return !in.failed;

	out.kind = static_cast < link_kind > ( kind );
	out.above = in.varint ( );

	int64_t order = in.signed_varint ( );

	out.order = static_cast < int32_t > ( order );

	return !in.failed && kind <= static_cast < uint32_t > ( link_kind::SCENE ) && out.above != 0 && order == out.order && ( out.kind == link_kind::SCENE || out.above <= 0xFFFFFFFFull );

}

bool net::parentage_part ( const world::world& in, world::entity which ) {

	return world::world_has ( in, which, in.types.net_part ) && !world::world_has ( in, which, in.types.net_entity );

}

bool net::parentage_off ( const world::world& in, world::entity which, const entity_link& link ) {

	return world::world_has ( in, which, in.types.switched_off ) || ( link.kind != link_kind::NETWORK && world::world_has ( in, which, in.types.resting ) );

}

int32_t net::parentage_owner ( const world::world& in, world::entity which ) {

	lathe::net_entity known;

	for ( world::entity at = which; at.valid ( ); at = world::hierarchy_parent ( in, at ) )
		if ( world::cells_read ( in, at, in.types.net_entity, known ) )
			return known.owner;

	return PARENTAGE_NOBODY;

}

int32_t net::parentage_depth ( const world::world& in, world::entity which ) {

	int32_t depth = 0;

	for ( world::entity at = which; at.valid ( ) && depth < TRANSFORMS_DEPTH; at = world::hierarchy_parent ( in, at ) )
		depth++;

	return depth;

}

int32_t net::parentage_height ( const world::world& in, world::entity which ) {

	stock::list < world::entity > open;
	int32_t height = 0;

	open.push ( which );

	for ( int32_t at = 0; at < open.count ( ) && height < TRANSFORMS_DEPTH; height++ ) {

		for ( int32_t end = open.count ( ); at < end; at++ ) {

			const world::entity* below = nullptr;
			int32_t count = world::hierarchy_children ( in, open [ at ], below );

			open.add ( below, count );

		}

	}

	return height;

}

void net::parentage_mark ( world::world& in ) {

	const int32_t kinds [ 2 ] = { in.types.net_entity, in.types.net_part };
	const int32_t sides [ 2 ] = { in.types.children, in.types.parent };
	stock::list < world::entity > open;
	stock::list < world::entity > held;

	for ( int32_t kind : kinds ) {

		for ( int32_t side : sides ) {

			world::query all;
			world::query_walk walk;
			world::query_chunk chunk;

			all.resting = true;
			world::query_add ( all, kind, world::query_access::WITH );
			world::query_add ( all, side, world::query_access::WITH );

			while ( world::query_next ( in, all, walk, chunk ) )
				for ( int32_t r = 0; r < chunk.count; r++ )
					( side == in.types.children ? open : held ).push ( chunk.ids [ r ] );

		}

	}

	for ( int32_t at = 0; at < open.count ( ); at++ ) {

		world::own_net_part part;
		const world::entity* below = nullptr;

		if ( !world::world_has ( in, open [ at ], in.types.net_entity ) && ( !world::cells_read ( in, open [ at ], in.types.net_part, part ) || part.whole == 0 ) )
			continue;

		stock::list < world::entity > children;
		int32_t count = world::hierarchy_children ( in, open [ at ], below );

		children.add ( below, count );

		for ( world::entity child : children ) {

			world::own_net_part known;
			bool marked = world::cells_read ( in, child, in.types.net_part, known );

			if ( !world::entities_alive ( in.entities, child ) || world::world_has ( in, child, in.types.net_entity ) || ( marked && known.whole != 0 ) )
				continue;

			parentage_mark_one ( in, child, true );
			open.push ( child );

		}

	}

	for ( world::entity one : held ) {

		world::entity above = world::hierarchy_parent ( in, one );

		while ( above.valid ( ) && !world::world_has ( in, above, in.types.net_entity ) && !world::world_has ( in, above, in.types.net_part ) && !world::world_has ( in, above, in.types.scene_entry ) ) {

			parentage_mark_one ( in, above, false );
			above = world::hierarchy_parent ( in, above );

		}

	}

}

void net::parentage_mark_one ( world::world& in, world::entity which, bool whole ) {

	world::own_net_part part;

	world::cells_read ( in, which, in.types.net_part, part );
	part.whole = whole ? 1 : 0;
	world::cells_put ( in, which, in.types.net_part, part );

}

void net::parentage_carry ( const world::world& in, stock::list < moved_pose >& carried, stock::list < world::moved_transform >& moved ) {

	for ( moved_pose& one : carried )
		one.depth = parentage_depth ( in, moved [ one.at ].one );

	stock::sort_stable ( carried, [ ] ( const moved_pose& a, const moved_pose& b ) {

		return a.depth < b.depth;

	} );

	for ( const moved_pose& one : carried ) {

		world::moved_transform& put = moved [ one.at ];
		world::placed_transform stood = world::transforms_combine ( world::transforms_world ( in, one.then, &moved ), world::transforms_local ( in, put.one, &moved ) );
		world::placed_transform under = world::transforms_under ( world::transforms_world ( in, world::hierarchy_parent ( in, put.one ), &moved ), stood );

		put.position = under.position;
		put.rotation = under.rotation;

	}

}