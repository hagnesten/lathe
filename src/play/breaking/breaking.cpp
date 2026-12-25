#include "play/breaking/breaking.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "play/striking/striking.h"
#include "physics/collision/casting/casting.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/zones/zones.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

void play::breaking_add ( world::schedule& plan, const world::type_registry* types ) {

	world::system_record made;

	made.name = stock::text ( BREAKING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = breaking_tick;
	made.module = -1;
	made.after.push ( stock::text ( BODIES_SYSTEM ) );

	for ( int32_t i = 0; types && i < types->types.count ( ); i++ )
		made.writes.push ( i );

	world::schedule_add ( plan, made );

}

void play::breaking_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	stock::list < world::entity > all;
	stock::list < break_hit > hits;

	if ( in.types.breakable_3d < 0 )
		return;

	moving_gather ( in, in.types.breakable_3d, all );

	if ( all.empty ( ) )
		return;

	shared_space& of = sharing_of ( in, false );
	os::write_hold hold ( of.guard );

	breaking_hits ( in, of, hits );
	breaking_zone_hits ( in, of, hits );
	breaking_strikes ( in, of, hits );

	stock::sort_stable ( hits, [ ] ( const break_hit& a, const break_hit& b ) {

		return bodies_key ( a.whole ) < bodies_key ( b.whole );

	} );

	for ( int32_t from = 0; from < hits.count ( ); ) {

		int32_t until = from;

		while ( until < hits.count ( ) && hits [ until ].whole == hits [ from ].whole )
			until++;

		breaking_break ( in, of, &hits [ from ], until - from );
		from = until;

	}

	breaking_clear ( in, all );

}

void play::breaking_watch ( const world::world& in, shared_space& of ) {

	bool any = false;

	of.before.clear ( );

	for ( const world::table& rows : in.tables )
		any = any || ( rows.rows > 0 && in.types.breakable_3d >= 0 && world::table_column_of ( rows, in.types.breakable_3d ) != TABLE_NO_COLUMN );

	for ( int32_t i = 0; any && i < of.space.bodies.count ( ); i++ )
		of.before.push ( { of.space.bodies [ i ].velocity, of.space.bodies [ i ].angular_velocity } );

}

bool play::breaking_look_up ( const world::world& in, world::entity one, stock::vector3 scale, break_thing& out ) {

	if ( !world::cells_read ( in, one, in.types.breakable_3d, out.rule ) || !breaking_state ( in, one, out.state ) )
		return false;

	out.broken = world::world_has ( in, one, in.types.broken_3d );
	out.model = stock::text ( out.state.shape == lathe::BROKEN_MODEL ? world::cells_text ( in, out.state.model ) : "" );
	out.cuts = stock::text ( world::cells_text ( in, out.rule.cuts ) );
	out.placed = enclosing_place ( in, one );
	out.placed.scale = scale;

	return true;

}

bool play::breaking_state ( const world::world& in, world::entity one, lathe::broken_3d& out ) {

	lathe::model_3d model;
	lathe::mesh_3d mesh;

	if ( world::cells_read ( in, one, in.types.broken_3d, out ) )
		return true;

	bool formed = world::cells_read ( in, one, in.types.mesh_3d, mesh );

	if ( formed )
		out.color = mesh.color;

	if ( world::cells_read ( in, one, in.types.model_3d, model ) ) {

		out.shape = lathe::BROKEN_MODEL;
		out.model = model.path;

		return true;

	}

	out.metal = mesh.metal;
	out.rough = mesh.rough;

	switch ( mesh.shape ) {

		case lathe::MESH_3D_CUBE:
			out.shape = lathe::BROKEN_CUBE;

			break;

		case lathe::MESH_3D_SPHERE:
			out.shape = lathe::BROKEN_SPHERE;

			break;

		case lathe::MESH_3D_CYLINDER:
			out.shape = lathe::BROKEN_CYLINDER;

			break;

		case lathe::MESH_3D_CONE:
			out.shape = lathe::BROKEN_CONE;

			break;

		default:
			return false;

	}

	return formed;

}

bool play::breaking_cut ( break_thing& of ) {

	forming_crack want;

	want.shape = of.state.shape;
	want.scale = of.placed.scale;
	want.cuts = of.cuts;

	if ( !of.cuts.empty ( ) )
		return forming_find_shards ( of.model.get ( ), want, of.cut );

	want.rule.pieces = of.rule.pieces;
	want.rule.seed = of.rule.seed;
	want.rule.crowd = of.rule.crowd;

	if ( of.rule.crowd > 0.0f )
		want.rule.hit = { of.state.hit.x, of.state.hit.y, of.state.hit.z };

	return forming_find_shards ( of.model.get ( ), want, of.cut );

}

bool play::breaking_shapes ( const world::world& in, world::entity one, stock::vector3 scale, physics::space& into, stock::list < physics::shape >& out ) {

	break_thing what;
	break_mask held;
	lathe::collider_3d collider;
	physics::shape made;

	if ( !world::cells_read ( in, one, in.types.collider_3d, collider ) || !breaking_look_up ( in, one, scale, what ) || !breaking_cut ( what ) )
		return false;

	stock::bytes_copy ( &held, what.state.held, sizeof ( held ) );
	made.kind = physics::shape_kind::HULL;
	made.friction = collider.friction;
	made.restitution = collider.bounce;
	made.layer = collider.layer;
	made.sensor = collider.sensor;
	made.offset.position = stock::vector3 { what.state.middle.x, what.state.middle.y, what.state.middle.z } * -1.0f;

	const stock::list < physics::shard_piece >& pieces = what.cut.set.get ( )->pieces;

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		if ( !held.has ( i ) )
			continue;

		for ( const physics::hull& solid : pieces [ i ].solids ) {

			made.hull = physics::space_keep_hull ( into, what.state.since > 0 ? breaking_shrunk ( solid ) : physics::hull ( solid ) );
			out.push ( made );

		}

	}

	return !out.empty ( );

}

physics::hull play::breaking_shrunk ( const physics::hull& from ) {

	physics::hull made = from;

	for ( stock::vector3& point : made.points )
		point = from.centroid + ( point - from.centroid ) * BREAKING_ROOM;

	for ( physics::hull_face& face : made.faces )
		face.offset = stock::dot ( face.normal, from.centroid ) * ( 1.0f - BREAKING_ROOM ) + face.offset * BREAKING_ROOM;

	made.box.least = from.centroid + ( from.box.least - from.centroid ) * BREAKING_ROOM;
	made.box.most = from.centroid + ( from.box.most - from.centroid ) * BREAKING_ROOM;
	physics::hulls_mass ( made );

	return made;

}

uint64_t play::breaking_hash ( const world::world& in, world::entity one ) {

	lathe::broken_3d state;
	lathe::breakable_3d rule;

	world::cells_read ( in, one, in.types.broken_3d, state );
	world::cells_read ( in, one, in.types.breakable_3d, rule );

	const uint32_t cut [ 5 ] = { static_cast < uint32_t > ( rule.pieces ), rule.seed, stock::float_bits ( rule.crowd ), state.shape, state.since > 0 ? 1u : 0u };
	const char* cuts = world::cells_text ( in, rule.cuts );
	uint64_t hash = state.shape == lathe::BROKEN_MODEL ? forming_hash ( world::cells_text ( in, state.model ) ) : 0;

	hash = stock::hash_bytes ( cuts, stock::length ( cuts ), hash );
	hash = stock::hash_bytes ( cut, sizeof ( cut ), hash );
	hash = stock::hash_bytes ( &state.hit, sizeof ( state.hit ), hash );
	hash = stock::hash_bytes ( &state.middle, sizeof ( state.middle ), hash );

	return stock::hash_bytes ( state.held, sizeof ( state.held ), hash );
}

void play::breaking_hits ( const world::world& in, const shared_space& of, stock::list < break_hit >& out ) {

	const stock::list < physics::contact >& contacts = of.contacts;

	if ( of.before.empty ( ) )
		return;

	for ( int32_t from = 0; from < contacts.count ( ); ) {

		const physics::contact& first = contacts [ from ];
		break_hit hit;
		stock::vector3 middle;
		stock::vector3 normal;
		float whole = 0.0f;

		for ( ; from < contacts.count ( ) && contacts [ from ].a == first.a && contacts [ from ].b == first.b; from++ ) {

			const physics::manifold& found = contacts [ from ].found;

			for ( int32_t k = 0; k < found.count && !contacts [ from ].sensor; k++ ) {

				whole += found.points [ k ].most_impulse;
				middle = middle + found.points [ k ].point * found.points [ k ].most_impulse;
				normal = normal + found.normal * found.points [ k ].most_impulse;

			}

		}

		if ( !( whole > 0.0f ) || first.a >= of.before.count ( ) || first.b >= of.before.count ( ) )
			continue;

		const int32_t ends [ 2 ] = { first.a, first.b };

		hit.block = first.block;
		hit.point = middle / whole;
		breaking_blow ( of, first.a, first.b, stock::normalize ( normal ), hit );

		for ( int32_t e = 0; e < 2; e++ ) {

			lathe::breakable_3d rule;

			hit.push = hit.push * -1.0f;
			hit.body = ends [ e ];
			hit.other = ends [ 1 - e ];
			hit.whole = of.owners [ hit.body ];
			hit.by = of.owners [ hit.other ];
			hit.light = of.space.bodies [ hit.other ].inverse_mass;

			if ( world::cells_read ( in, hit.whole, in.types.breakable_3d, rule ) && hit.impulse > rule.strength && !world::world_has ( in, hit.whole, in.types.taken_3d ) )
				out.push ( hit );

		}

	}

}

void play::breaking_blow ( const shared_space& of, int32_t a, int32_t b, stock::vector3 normal, break_hit& out ) {

	const int32_t ends [ 2 ] = { a, b };
	float closing = 0.0f;
	float light = 0.0f;

	for ( int32_t e = 0; e < 2; e++ ) {

		const physics::body& one = of.space.bodies [ ends [ e ] ];
		const shared_motion& before = of.before [ ends [ e ] ];
		stock::vector3 turn = stock::cross ( out.point - physics::bodies_center ( one, out.block ), normal );
		float along = stock::dot ( before.velocity, normal ) + stock::dot ( before.angular_velocity, turn );

		closing += e == 0 ? along : -along;
		light += one.inverse_mass + stock::dot ( turn, physics::frames_rotate_inertia ( one.inverse_inertia, one.place.rotation ) * turn );

	}

	closing = stock::max ( closing, 0.0f );
	out.push = normal * closing;
	out.impulse = light > 0.0f ? closing / light : 0.0f;

}

void play::breaking_zone_hits ( const world::world& in, const shared_space& of, stock::list < break_hit >& out ) {

	stock::list < int32_t > inside;

	for ( int32_t z = 0; z < of.zones.count ( ); z++ ) {

		const physics::zone& zone = of.zones [ z ];

		if ( !( zone.smash > 0.0f ) )
			continue;

		physics::zones_inside ( of.space, zone, inside );

		for ( int32_t body : inside ) {

			lathe::breakable_3d rule;
			break_hit hit;

			if ( !world::cells_read ( in, of.owners [ body ], in.types.breakable_3d, rule ) || rule.strength > zone.smash || world::world_has ( in, of.owners [ body ], in.types.taken_3d ) )
				continue;

			hit.whole = of.owners [ body ];
			hit.by = zone.body == SPACE_NONE ? world::entity ( ) : of.owners [ zone.body ];
			hit.body = body;
			hit.zone = z;
			hit.block = zone.body == SPACE_NONE ? of.space.bodies [ body ].block : zone.block;
			hit.point = zone.body == SPACE_NONE ? of.space.bodies [ body ].center : zone.place.position;
			hit.impulse = zone.smash;
			out.push ( hit );

		}

	}

}

void play::breaking_strikes ( const world::world& in, const shared_space& of, stock::list < break_hit >& out ) {

	stock::list < strike > strikes;

	striking_read ( in, of, strikes );

	for ( const strike& one : strikes ) {

		lathe::breakable_3d rule;
		break_hit hit;

		hit.impulse = stock::length ( one.impulse );

		if ( !world::cells_read ( in, one.who, in.types.breakable_3d, rule ) || !( hit.impulse > rule.strength ) || world::world_has ( in, one.who, in.types.taken_3d ) )
			continue;

		hit.whole = one.who;
		hit.body = one.body;
		hit.block = one.block;
		hit.point = one.point;
		hit.light = 1.0f / BREAKING_SHOT;
		hit.push = one.impulse * hit.light;
		out.push ( hit );

	}

}

void play::breaking_break ( world::world& in, const shared_space& of, const break_hit* hits, int32_t count ) {

	break_thing what;
	break_mask loose;
	stock::list < break_part > parts;
	lathe::rigid_body_3d rigid;
	lathe::break_3d told;
	const break_hit* hardest = hits;
	int32_t stays = 0;
	float volume = 0.0f;

	for ( int32_t i = 1; i < count; i++ )
		if ( hits [ i ].impulse > hardest->impulse )
			hardest = &hits [ i ];

	if ( !world::entities_alive ( in.entities, hits->whole ) || !breaking_look_up ( in, hits->whole, world::transforms_world ( in, hits->whole ).scale, what ) )
		return;

	if ( !what.broken ) {

		stock::vector3 at = breaking_into ( what, physics::frames_whole ( hardest->point, hardest->block ) );

		what.state.hit = { at.x, at.y, at.z };

	}

	if ( !breaking_cut ( what ) )
		return;

	stock::list < stock::vector3 > kicks;

	if ( !what.broken )
		for ( int32_t i = 0; i < what.cut.set.get ( )->pieces.count ( ); i++ )
			what.state.held [ i / 32 ] |= 1u << ( i % 32 );

	for ( int32_t i = 0; i < count; i++ )
		breaking_loosen ( of, what, hits [ i ], loose );

	bool still = !world::cells_read ( in, hits->whole, in.types.rigid_body_3d, rigid ) || rigid.kind != lathe::BODY_DYNAMIC;

	breaking_parts ( what, still && what.state.since == 0, loose, parts );

	if ( parts.count ( ) < 2 )
		return;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		volume += parts [ i ].volume;

		if ( parts [ i ].anchored || ( !parts [ stays ].anchored && parts [ i ].volume > parts [ stays ].volume ) )
			stays = i;

	}

	float density = still ? what.rule.density : rigid.mass / volume;

	kicks.resize ( what.cut.set.get ( )->pieces.count ( ) );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( hits [ i ].zone >= 0 )
			continue;

		float used = breaking_kick ( what, hits [ i ], loose, density, kicks );

		if ( hits [ i ].other != SPACE_NONE )
			breaking_give_back ( in, of, hits [ i ].other, hits [ i ].by, used );

	}

	if ( hardest->zone < 0 && hardest->other != SPACE_NONE )
		breaking_give_back ( in, of, hits->body, hits->whole, what.rule.strength / hardest->impulse );

	for ( break_part& part : parts )
		if ( loose.has ( part.first ) )
			part.kick = kicks [ part.first ];

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		if ( i == stays )
			continue;

		told.loose += parts [ i ].pieces;
		breaking_spawn ( in, hits->whole, what, parts [ i ], density );

	}

	breaking_keep ( in, hits->whole, what, parts [ stays ], density );
	told.whole = world::cells_entity ( hits->whole );
	told.by = world::cells_entity ( hardest->by );

	stock::vector3 point = stock::rough ( enclosing_point ( in, enclosing_of ( in, hits->whole ), physics::frames_whole ( hardest->point, hardest->block ) ) );

	told.point = { point.x, point.y, point.z };
	told.impulse = hardest->impulse;
	world::events_post ( in, in.types.break_3d, &told, sizeof ( told ) );

}

void play::breaking_loosen ( const shared_space& of, const break_thing& what, const break_hit& hit, break_mask& out ) {

	const stock::list < physics::shard_piece >& pieces = what.cut.set.get ( )->pieces;

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		if ( hit.zone >= 0 ) {

			const physics::zone& zone = of.zones [ hit.zone ];
			bool inside = zone.body == SPACE_NONE;
			stock::vector3 center = stock::relative ( breaking_out ( what, pieces [ i ].center ), stock::precise ( zone.block ) );

			for ( int32_t p = 0; !inside && p < physics::pieces_count ( of.space, of.space.bodies [ zone.body ] ); p++ ) {

				const physics::shape& form = physics::pieces_at ( of.space, of.space.bodies [ zone.body ], p );

				inside = form.kind != physics::shape_kind::MESH && physics::casting_closest ( form, physics::space_hull_of ( of.space, form ), zone.place, center ).inside;

			}

			if ( inside )
				out.add ( i );

			continue;

		}

		if ( hit.impulse * breaking_share ( what, pieces [ i ], hit ) > what.rule.strength )
			out.add ( i );

	}

}

float play::breaking_share ( const break_thing& what, const physics::shard_piece& piece, const break_hit& hit ) {

	const physics::bounds& box = piece.box;
	stock::vector3 point = breaking_into ( what, physics::frames_whole ( hit.point, hit.block ) );
	stock::vector3 near = { stock::clamp ( point.x, box.least.x, box.most.x ), stock::clamp ( point.y, box.least.y, box.most.y ), stock::clamp ( point.z, box.least.z, box.most.z ) };
	float reach = stock::max ( what.rule.reach, BODIES_SMALLEST );

	return 1.0f / ( 1.0f + stock::length_squared ( point - near ) / ( reach * reach ) );

}

float play::breaking_kick ( const break_thing& what, const break_hit& hit, const break_mask& loose, float density, stock::list < stock::vector3 >& kicks ) {

	const stock::list < physics::shard_piece >& pieces = what.cut.set.get ( )->pieces;
	float heavy = 0.0f;

	for ( int32_t i = 0; i < pieces.count ( ); i++ )
		if ( loose.has ( i ) )
			heavy += breaking_share ( what, pieces [ i ], hit ) * pieces [ i ].volume * density;

	float left = 1.0f - what.rule.strength / hit.impulse;
	stock::vector3 change = hit.push * ( left / ( 1.0f + heavy * hit.light ) );

	for ( int32_t i = 0; i < pieces.count ( ); i++ )
		if ( loose.has ( i ) )
			kicks [ i ] = kicks [ i ] + change * breaking_share ( what, pieces [ i ], hit );

	return stock::min ( ( what.rule.strength + heavy * stock::length ( change ) ) / hit.impulse, 1.0f );

}

bool play::breaking_held_at ( const break_thing& what, const physics::shard_piece& piece ) {

	const physics::bounds& whole = what.cut.set.get ( )->box;
	stock::vector3 size = whole.most - whole.least;
	stock::vector3 low = piece.box.least - whole.least;
	stock::vector3 high = whole.most - piece.box.most;
	bool wide = size.x >= size.z;
	bool bottom = low.y < size.y * BREAKING_EDGE;
	bool top = high.y < size.y * BREAKING_EDGE;
	bool side = wide ? stock::min ( low.x, high.x ) < size.x * BREAKING_EDGE : stock::min ( low.z, high.z ) < size.z * BREAKING_EDGE;

	switch ( what.rule.hold ) {

		case lathe::BREAK_BOTTOM:
			return bottom;

		case lathe::BREAK_TOP:
			return top;

		case lathe::BREAK_SIDES:
			return side;

		case lathe::BREAK_ROUND:
			return bottom || top || side;

		default:
			return false;

	}

}

void play::breaking_parts ( const break_thing& what, bool still, const break_mask& loose, stock::list < break_part >& out ) {

	const stock::list < physics::shard_piece >& pieces = what.cut.set.get ( )->pieces;
	break_mask held;
	break_mask seen;
	stock::list < int32_t > fixed;
	break_part made;

	stock::bytes_copy ( &held, what.state.held, sizeof ( held ) );

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		stock::list < int32_t > group;
		bool anchored = false;

		if ( !held.has ( i ) || seen.has ( i ) )
			continue;

		group.push ( i );
		seen.add ( i );

		for ( int32_t at = 0; at < group.count ( ) && !loose.has ( i ); at++ ) {

			anchored = anchored || ( still && breaking_held_at ( what, pieces [ group [ at ] ] ) );

			for ( int32_t next : pieces [ group [ at ] ].next ) {

				if ( !held.has ( next ) || loose.has ( next ) || seen.has ( next ) )
					continue;

				seen.add ( next );
				group.push ( next );

			}

		}

		if ( anchored ) {

			fixed.add ( group.data ( ), group.count ( ) );

			continue;

		}

		breaking_part_of ( what, group, made );
		out.push ( made );

	}

	if ( fixed.empty ( ) )
		return;

	breaking_part_of ( what, fixed, made );
	made.anchored = true;
	out.push ( made );

}

void play::breaking_part_of ( const break_thing& what, const stock::list < int32_t >& pieces, break_part& out ) {

	out = break_part ( );
	out.pieces = pieces.count ( );
	out.first = pieces [ 0 ];

	for ( int32_t i : pieces ) {

		const physics::shard_piece& piece = what.cut.set.get ( )->pieces [ i ];

		out.held.add ( i );
		out.volume += piece.volume;
		out.center = out.center + piece.center * piece.volume;

	}

	out.center = out.center / out.volume;

}

void play::breaking_give_back ( world::world& in, const shared_space& of, int32_t body, world::entity one, float used ) {

	lathe::rigid_body_3d rigid;
	const shared_motion& before = of.before [ body ];

	if ( !world::cells_read ( in, one, in.types.rigid_body_3d, rigid ) || rigid.kind != lathe::BODY_DYNAMIC )
		return;

	stock::vector3 velocity = stock::lerp ( before.velocity, stock::vector3 { rigid.velocity.x, rigid.velocity.y, rigid.velocity.z }, used );
	stock::vector3 turning = stock::lerp ( before.angular_velocity, stock::vector3 { rigid.angular_velocity.x, rigid.angular_velocity.y, rigid.angular_velocity.z }, used );

	rigid.velocity = { velocity.x, velocity.y, velocity.z };
	rigid.angular_velocity = { turning.x, turning.y, turning.z };
	world::cells_write ( in, one, in.types.rigid_body_3d, rigid );

}

void play::breaking_keep ( world::world& in, world::entity one, const break_thing& what, const break_part& part, float density ) {

	lathe::broken_3d state = what.state;
	lathe::rigid_body_3d rigid;

	stock::bytes_copy ( state.held, &part.held, sizeof ( state.held ) );

	if ( !what.broken ) {

		state.model = breaking_text ( in, state.model );
		world::world_remove ( in, one, in.types.mesh_3d );
		world::world_remove ( in, one, in.types.model_3d );

	}

	if ( !part.anchored ) {

		world::cells_read ( in, one, in.types.rigid_body_3d, rigid );

		lathe::rigid_body_3d whole = rigid;

		breaking_move ( whole, what, part, rigid );
		rigid.mass = stock::max ( part.volume * density, BREAKING_LIGHTEST );
		world::cells_put ( in, one, in.types.rigid_body_3d, rigid );
		state.since = state.since > 0 ? state.since : breaking_now ( in );

	}

	world::cells_put ( in, one, in.types.broken_3d, state );

}

world::entity play::breaking_spawn ( world::world& in, world::entity from, const break_thing& what, const break_part& part, float density ) {

	const int32_t types [ 7 ] = { in.types.position, in.types.rotation, in.types.scale, in.types.rigid_body_3d, in.types.collider_3d, in.types.breakable_3d, in.types.broken_3d };
	lathe::broken_3d state = what.state;
	lathe::breakable_3d rule = what.rule;
	lathe::rigid_body_3d whole;
	lathe::collider_3d collider;

	world::cells_read ( in, from, in.types.rigid_body_3d, whole );
	world::cells_read ( in, from, in.types.collider_3d, collider );

	lathe::rigid_body_3d rigid = whole;

	breaking_move ( whole, what, part, rigid );
	rigid.mass = stock::max ( part.volume * density, BREAKING_LIGHTEST );
	stock::bytes_copy ( state.held, &part.held, sizeof ( state.held ) );
	state.since = breaking_now ( in );
	state.from = world::cells_entity ( from );
	state.middle = { part.center.x, part.center.y, part.center.z };
	state.model = breaking_text ( in, state.model );
	rule.inside = breaking_text ( in, rule.inside );
	rule.cuts = breaking_text ( in, rule.cuts );
	collider.surface = breaking_text ( in, collider.surface );
	collider.model = breaking_text ( in, collider.model );
	collider.part = false;

	world::entity made = world::world_create_with ( in, types, 7 );

	enclosing_put ( in, made, enclosing_of ( in, from ), breaking_out ( what, part.center ), what.placed.rotation, what.placed.scale );
	world::cells_put ( in, made, in.types.rigid_body_3d, rigid );
	world::cells_put ( in, made, in.types.collider_3d, collider );
	world::cells_put ( in, made, in.types.breakable_3d, rule );
	world::cells_put ( in, made, in.types.broken_3d, state );

	return made;

}

void play::breaking_show ( world::world& in, world::entity one, const break_mask& held, stock::vector3 hit, bool loose ) {

	break_thing what;
	break_part before;
	break_part after;

	if ( !breaking_look_up ( in, one, world::transforms_world ( in, one ).scale, what ) || ( what.broken && stock::bytes_equal ( what.state.held, &held, sizeof ( held ) ) ) )
		return;

	if ( !what.broken ) {

		what.state.hit = { hit.x, hit.y, hit.z };
		what.state.model = breaking_text ( in, what.state.model );
		what.state.since = loose ? breaking_now ( in ) : 0;
		world::world_remove ( in, one, in.types.mesh_3d );
		world::world_remove ( in, one, in.types.model_3d );

	}

	if ( loose && breaking_cut ( what ) ) {

		break_mask known;

		stock::bytes_copy ( &known, what.state.held, sizeof ( known ) );

		if ( breaking_held ( what, held, after ) )
			breaking_weigh ( in, one, what.broken && breaking_held ( what, known, before ) ? before.volume : breaking_volume ( what ), after.volume );

	}

	stock::bytes_copy ( what.state.held, &held, sizeof ( held ) );
	world::cells_put ( in, one, in.types.broken_3d, what.state );

}

void play::breaking_mend ( world::world& in, world::entity one ) {

	break_thing what;
	break_mask known;
	break_part before;

	if ( !world::world_has ( in, one, in.types.broken_3d ) || !breaking_look_up ( in, one, world::transforms_world ( in, one ).scale, what ) )
		return;

	stock::bytes_copy ( &known, what.state.held, sizeof ( known ) );

	if ( what.state.since > 0 && breaking_cut ( what ) && breaking_held ( what, known, before ) )
		breaking_weigh ( in, one, before.volume, breaking_volume ( what ) );

	if ( what.state.shape == lathe::BROKEN_MODEL ) {

		lathe::model_3d model;

		model.path = breaking_text ( in, what.state.model );
		world::cells_put ( in, one, in.types.model_3d, model );

	} else {

		const uint32_t shapes [ 4 ] = { lathe::MESH_3D_CUBE, lathe::MESH_3D_SPHERE, lathe::MESH_3D_CYLINDER, lathe::MESH_3D_CONE };
		lathe::mesh_3d mesh;

		mesh.shape = shapes [ what.state.shape & 3u ];
		mesh.color = what.state.color;
		mesh.metal = what.state.metal;
		mesh.rough = what.state.rough;
		world::cells_put ( in, one, in.types.mesh_3d, mesh );

	}

	world::world_remove ( in, one, in.types.broken_3d );

}

world::entity play::breaking_piece ( world::world& in, world::entity whole, const break_mask& held, stock::vector3d position, stock::quaternion rotation ) {

	break_thing what;
	break_mask known;
	break_part part;
	break_part stays;
	lathe::rigid_body_3d rigid;

	if ( !breaking_look_up ( in, whole, world::transforms_world ( in, whole ).scale, what ) || !what.broken || !breaking_cut ( what ) || !breaking_held ( what, held, part ) )
		return world::entity ( );

	stock::bytes_copy ( &known, what.state.held, sizeof ( known ) );

	bool moves = what.state.since > 0 && world::cells_read ( in, whole, in.types.rigid_body_3d, rigid ) && breaking_held ( what, known, stays );
	world::entity made = breaking_spawn ( in, whole, what, part, moves ? rigid.mass / stays.volume : what.rule.density );

	world::cells_read ( in, made, in.types.rigid_body_3d, rigid );
	rigid.kind = lathe::BODY_KINEMATIC;
	world::cells_write ( in, made, in.types.rigid_body_3d, rigid );
	enclosing_put ( in, made, enclosing_of ( in, whole ), position, rotation, what.placed.scale );

	return made;

}

bool play::breaking_held ( const break_thing& what, const break_mask& held, break_part& out ) {

	stock::list < int32_t > pieces;

	for ( int32_t i = 0; i < what.cut.set.get ( )->pieces.count ( ); i++ )
		if ( held.has ( i ) )
			pieces.push ( i );

	if ( pieces.empty ( ) )
		return false;

	breaking_part_of ( what, pieces, out );

	return true;

}

float play::breaking_volume ( const break_thing& what ) {

	float volume = 0.0f;

	for ( const physics::shard_piece& piece : what.cut.set.get ( )->pieces )
		volume += piece.volume;

	return volume;

}

void play::breaking_weigh ( world::world& in, world::entity one, float before, float after ) {

	lathe::rigid_body_3d rigid;

	if ( !world::cells_read ( in, one, in.types.rigid_body_3d, rigid ) )
		return;

	rigid.mass = stock::max ( rigid.mass * after / before, BREAKING_LIGHTEST );
	world::cells_write ( in, one, in.types.rigid_body_3d, rigid );

}

stock::vector3 play::breaking_into ( const break_thing& what, stock::vector3d point ) {

	return stock::rotate ( stock::conjugate ( what.placed.rotation ), stock::relative ( point, what.placed.position ) ) + stock::vector3 { what.state.middle.x, what.state.middle.y, what.state.middle.z };

}

stock::vector3d play::breaking_out ( const break_thing& what, stock::vector3 point ) {

	return what.placed.position + stock::precise ( stock::rotate ( what.placed.rotation, point - stock::vector3 { what.state.middle.x, what.state.middle.y, what.state.middle.z } ) );

}

stock::vector3 play::breaking_middle ( const break_thing& what ) {

	break_mask held;
	break_part whole;

	stock::bytes_copy ( &held, what.state.held, sizeof ( held ) );
	breaking_held ( what, held, whole );

	return whole.center;

}

void play::breaking_move ( const lathe::rigid_body_3d& whole, const break_thing& what, const break_part& part, lathe::rigid_body_3d& out ) {

	stock::vector3 arm = stock::rotate ( what.placed.rotation, part.center - breaking_middle ( what ) );
	stock::vector3 turning = { whole.angular_velocity.x, whole.angular_velocity.y, whole.angular_velocity.z };
	stock::vector3 velocity = stock::vector3 { whole.velocity.x, whole.velocity.y, whole.velocity.z } + stock::cross ( turning, arm ) + part.kick;

	out = whole;
	out.kind = lathe::BODY_DYNAMIC;
	out.velocity = { velocity.x, velocity.y, velocity.z };
	out.asleep = false;
	out.sleep_time = 0.0f;

}

lathe::text play::breaking_text ( world::world& in, const lathe::text& from ) {

	stock::text letters = stock::text ( world::cells_text ( in, from ) );
	world::store_handle handle;
	lathe::text made;

	if ( letters.empty ( ) )
		return made;

	world::store_text_set ( in.data, handle, letters.get ( ) );
	world::cells_hold ( made, handle );

	return made;

}

int64_t play::breaking_now ( const world::world& in ) {

	return world::schedule_tick_number ( in ) + 1;

}

float play::breaking_age ( const world::world& in, const lathe::broken_3d& state ) {

	lathe::tick now;

	if ( state.since == 0 || !world::cells_resource ( in, in.types.tick, now ) )
		return 0.0f;

	return static_cast < float > ( static_cast < double > ( breaking_now ( in ) - state.since ) * now.step );

}

void play::breaking_clear ( world::world& in, const stock::list < world::entity >& all ) {

	stock::list < world::entity > loose;
	stock::list < int64_t > since;
	lathe::physics_settings settings;

	world::cells_resource ( in, in.types.physics_settings, settings );

	for ( world::entity one : all ) {

		lathe::broken_3d state;
		lathe::breakable_3d rule;

		if ( !world::cells_read ( in, one, in.types.broken_3d, state ) || state.since == 0 || world::world_has ( in, one, in.types.taken_3d ) )
			continue;

		world::cells_read ( in, one, in.types.breakable_3d, rule );

		if ( rule.keep > 0.0f && breaking_age ( in, state ) >= rule.keep ) {

			world::hierarchy_destroy_tree ( in, one );

			continue;

		}

		loose.push ( one );
		since.push ( state.since );

	}

	int32_t over = settings.debris > 0 ? loose.count ( ) - settings.debris : 0;
	stock::list < int32_t > order;

	for ( int32_t i = 0; i < loose.count ( ) && over > 0; i++ )
		order.push ( i );

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return since [ a ] < since [ b ];

	} );

	for ( int32_t i = 0; i < over; i++ )
		world::hierarchy_destroy_tree ( in, loose [ order [ i ] ] );

}