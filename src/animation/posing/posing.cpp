#include "animation/posing/posing.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/fields/fields.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint32_t animation::posing_key ( const char* name ) {

	uint32_t hash = POSING_KEY_START;

	for ( int32_t i = 0; name && name [ i ]; i++ ) {

		hash ^= static_cast < uint8_t > ( name [ i ] );
		hash *= POSING_KEY_STEP;

	}

	return hash;

}

bool animation::posing_read ( const world::world& in, world::entity one, animator_state& out ) {

	lathe::animator_2d held;

	out = animator_state ( );

	if ( !world::cells_read ( in, one, in.types.animator_2d, held ) )
		return false;

	out.time = held.time;
	out.speed = held.speed;
	out.next_time = held.next_time;
	out.fade = held.fade;
	out.faded = held.faded;
	out.playing = held.playing;
	out.clip = world::cells_link ( in, held.clip );
	out.next = world::cells_link ( in, held.next );

	return true;

}

void animation::posing_write ( world::world& in, world::entity one, const animator_state& state ) {

	lathe::animator_2d* held = world::cells_edit < lathe::animator_2d > ( in, one, in.types.animator_2d );

	if ( !held )
		return;

	held->clip = world::cells_entity ( state.clip );
	held->next = world::cells_entity ( state.next );
	held->time = state.time;
	held->speed = state.speed;
	held->next_time = state.next_time;
	held->fade = state.fade;
	held->faded = state.faded;
	held->playing = state.playing;

}

world::entity animation::posing_find ( const world::world& in, world::entity root, const char* path ) {

	world::entity at = root;
	int32_t start = 0;

	if ( !path )
		return root;

	for ( int32_t i = 0; at.valid ( ); i++ ) {

		if ( path [ i ] != '/' && path [ i ] != 0 )
			continue;

		if ( i > start ) {

			const world::entity* children = nullptr;
			int32_t count = world::hierarchy_children ( in, at, children );
			world::entity found;

			for ( int32_t c = 0; c < count && !found.valid ( ); c++ ) {

				const uint8_t* cell = in.types.name >= 0 ? world::world_read ( in, children [ c ], in.types.name ) : nullptr;
				world::store_handle handle;

				if ( !cell || world::hierarchy_parent ( in, children [ c ] ) != at )
					continue;

				stock::bytes_copy ( &handle, cell, 8 );

				const char* name = world::store_text ( in.data, handle );
				int32_t size = stock::length ( name );

				if ( size == i - start && stock::bytes_equal ( name, path + start, size ) )
					found = children [ c ];

			}

			at = found;

		}

		if ( path [ i ] == 0 )
			break;

		start = i + 1;

	}

	return at;

}

bool animation::posing_path ( const world::world& in, world::entity root, world::entity one, stock::text& out, stock::text& why ) {

	stock::list < stock::text > parts;
	world::entity at = one;

	for ( int32_t steps = 0; at.valid ( ) && at != root; steps++ ) {

		const uint8_t* cell = in.types.name >= 0 ? world::world_read ( in, at, in.types.name ) : nullptr;
		world::store_handle handle;
		world::entity above = world::hierarchy_parent ( in, at );

		if ( steps >= POSING_DEPTH || !above.valid ( ) ) {

			why = stock::text ( "it is not under the animated entity" );

			return false;

		}

		if ( cell )
			stock::bytes_copy ( &handle, cell, 8 );

		const char* name = cell ? world::store_text ( in.data, handle ) : "";

		if ( !name || !name [ 0 ] ) {

			why = stock::text ( "an entity on the way to it has no name, so a key cannot find it" );

			return false;

		}

		for ( int32_t i = 0; name [ i ]; i++ ) {

			if ( name [ i ] != '/' && name [ i ] != '\n' )
				continue;

			why = stock::text ( stock::writer ( ).add ( "the name " ).add ( name ).add ( " holds a / or a line break; rename it so a key can find it" ).get ( ) );

			return false;

		}

		if ( posing_find ( in, above, name ) != at ) {

			why = stock::text ( stock::writer ( ).add ( "two entities side by side are named " ).add ( name ).add ( "; rename one so a key finds the right one" ).get ( ) );

			return false;

		}

		parts.insert ( 0, stock::text ( name ) );
		at = above;

	}

	if ( !at.valid ( ) ) {

		why = stock::text ( "it is not under the animated entity" );

		return false;

	}

	stock::writer joined;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		if ( i > 0 )
			joined.letter ( '/' );

		joined.add ( parts [ i ] );

	}

	out = stock::text ( joined.get ( ), joined.size ( ) );

	return true;

}

bool animation::posing_get ( const world::world& in, world::entity target, const clip_data& clip, uint32_t channel, float& out ) {

	field_place place;
	const char* field = clips_field ( clip, channel );

	if ( !field )
		return channels_get ( in, target, channel, out );

	return fields_find ( in.types, field, place ) && fields_get ( in, target, place, out );

}

bool animation::posing_mix ( world::world& in, world::entity target, const clip_data& clip, uint32_t channel, float here, float there, float weight, stock::list < posing_turn >& turns ) {

	field_place place;
	const char* field = clips_field ( clip, channel );
	float mixed = weight > 0.0f ? here + ( there - here ) * weight : here;
	float nearest = weight >= 0.5f ? there : here;

	if ( !field )
		return channels_set ( in, target, channel, channels_stepped ( channel ) ? nearest : mixed );

	if ( !fields_find ( in.types, field, place ) )
		return false;

	if ( place.meaning != FIELDS_YAW && place.meaning != FIELDS_PITCH && place.meaning != FIELDS_ROLL )
		return fields_set ( in, target, place, fields_whole ( place ) ? nearest : mixed );

	posing_turn* found = nullptr;

	for ( posing_turn& turn : turns )
		if ( turn.target == target && turn.type == place.type && turn.offset == place.offset )
			found = &turn;

	if ( !found ) {

		posing_turn made;

		made.target = target;
		made.type = place.type;
		made.offset = place.offset;
		turns.push ( made );
		found = &turns.back ( );

	}

	found->angles [ place.meaning - FIELDS_YAW ] = mixed;
	found->given [ place.meaning - FIELDS_YAW ] = true;

	return true;

}

void animation::posing_turn_all ( world::world& in, const stock::list < posing_turn >& turns ) {

	for ( const posing_turn& turn : turns ) {

		uint8_t* cell = world::world_has ( in, turn.target, turn.type ) ? world::world_write ( in, turn.target, turn.type ) : nullptr;
		stock::quaternion facing;
		float angles [ 3 ] = { };

		if ( !cell )
			continue;

		stock::bytes_copy ( &facing, cell + turn.offset, sizeof ( facing ) );
		stock::to_euler ( facing, angles [ 0 ], angles [ 1 ], angles [ 2 ] );

		for ( int32_t i = 0; i < 3; i++ )
			if ( turn.given [ i ] )
				angles [ i ] = turn.angles [ i ];

		facing = stock::from_euler ( angles [ 0 ], angles [ 1 ], angles [ 2 ] );
		stock::bytes_copy ( cell + turn.offset, &facing, sizeof ( facing ) );

	}

}

bool animation::posing_same ( const clip_data& a, uint32_t first, const clip_data& b, uint32_t second ) {

	const char* one = clips_field ( a, first );
	const char* other = clips_field ( b, second );

	return one && other ? stock::equal ( one, other ) : !one && !other && first == second;

}

bool animation::posing_rest ( const world::world& in, world::entity target, uint32_t channel, float& out ) {

	bone_shape shape;

	if ( channel <= CHANNELS_SCALE_Y && bones_read ( in, target, shape ) ) {

		const float values [ 5 ] = { shape.rest_position [ 0 ], shape.rest_position [ 1 ], shape.rest_angle, shape.rest_scale [ 0 ], shape.rest_scale [ 1 ] };

		out = values [ channel ];

		return true;

	}

	return channels_get ( in, target, channel, out );

}

const char* animation::posing_picture ( const clip_data& clip, float index ) {

	int32_t at = static_cast < int32_t > ( index );

	return at >= 0 && at < clip.names.count ( ) ? clip.names [ at ].get ( ) : "";

}

void animation::posing_apply ( world::world& in, world::entity root, const clip_data& clip, float time, const clip_data* other, float other_time, float blend ) {

	float share = other ? stock::clamp ( blend, 0.0f, 1.0f ) : 0.0f;
	stock::list < posing_turn > turns;

	for ( int32_t side = 0; side < ( other ? 2 : 1 ); side++ ) {

		const clip_data& mine = side == 0 ? clip : *other;
		const clip_data* theirs = side == 0 ? other : &clip;
		float mine_time = side == 0 ? time : other_time;
		float their_time = side == 0 ? other_time : time;

		for ( const clip_track& track : mine.tracks ) {

			if ( track.channel == CHANNELS_EVENT || track.keys.empty ( ) )
				continue;

			const char* path = track.target == CLIPS_SELF ? nullptr : mine.names [ track.target ].get ( );
			const clip_track* match = nullptr;

			for ( int32_t t = 0; theirs && t < theirs->tracks.count ( ) && !match; t++ ) {

				const clip_track& other_track = theirs->tracks [ t ];
				const char* other_path = other_track.target == CLIPS_SELF ? nullptr : theirs->names [ other_track.target ].get ( );
				bool same_target = path && other_path ? stock::equal ( path, other_path ) : path == other_path;

				if ( same_target && posing_same ( *theirs, other_track.channel, mine, track.channel ) && !other_track.keys.empty ( ) )
					match = &other_track;

			}

			if ( side == 1 && match )
				continue;

			world::entity target = path ? posing_find ( in, root, path ) : root;

			if ( !target.valid ( ) )
				continue;

			float here = clips_sample ( track, mine_time );
			float there = 0.0f;
			float weight = side == 0 ? share : 1.0f - share;

			if ( track.channel == CHANNELS_PICTURE ) {

				const char* picture = posing_picture ( mine, here );

				if ( theirs && weight >= 0.5f )
					picture = match ? posing_picture ( *theirs, clips_sample ( *match, their_time ) ) : channels_picture ( in, target );

				channels_picture_set ( in, target, picture ? picture : "" );

				continue;

			}

			if ( !theirs || !( weight > 0.0f ) ) {

				posing_mix ( in, target, mine, track.channel, here, here, 0.0f, turns );

				continue;

			}

			if ( match )
				there = clips_sample ( *match, their_time );
			else if ( clips_field ( mine, track.channel ) ? !posing_get ( in, target, mine, track.channel, there ) : !posing_rest ( in, target, track.channel, there ) )
				there = here;

			posing_mix ( in, target, mine, track.channel, here, there, weight, turns );

		}

	}

	posing_turn_all ( in, turns );

}

void animation::posing_fire ( world::world& in, world::entity animator, world::entity holder, const clip_data& clip, float low, float high, bool closed ) {

	if ( in.types.animation_event_2d < 0 )
		return;

	for ( const clip_track& track : clip.tracks ) {

		if ( track.channel != CHANNELS_EVENT )
			continue;

		for ( const clip_key& key : track.keys ) {

			bool inside = key.time >= low && ( key.time < high || ( closed && key.time == high ) );

			if ( !inside )
				continue;

			lathe::animation_event_2d told;

			told.who = world::cells_entity ( animator );
			told.clip = world::cells_entity ( holder );
			told.key = posing_key ( posing_picture ( clip, key.value ) );
			told.time = key.time;
			world::events_post ( in, in.types.animation_event_2d, &told, sizeof ( told ) );

		}

	}

}

void animation::posing_events ( world::world& in, world::entity animator, world::entity holder, const clip_data& clip, float from, float to ) {

	float length = clip.length;

	if ( !( length > 0.0f ) || from == to )
		return;

	if ( !clip.loop ) {

		float low = stock::clamp ( stock::min ( from, to ), 0.0f, length );
		float high = stock::clamp ( stock::max ( from, to ), 0.0f, length );

		if ( to > from )
			posing_fire ( in, animator, holder, clip, low, high, high == length && low < length );
		else
			posing_fire ( in, animator, holder, clip, low, high, false );

		return;

	}

	float span = stock::abs ( to - from );
	float start = clips_wrap ( stock::min ( from, to ), length, true );

	for ( int32_t round = 0; round < POSING_LOOPS_MOST && span > 0.0f; round++ ) {

		float end = stock::min ( start + span, length );

		posing_fire ( in, animator, holder, clip, start, end, false );
		span -= end - start;
		start = 0.0f;

	}

}

void animation::posing_one ( world::world& in, world::entity animator, float step ) {

	animator_state state;
	clip_data first;
	clip_data second;
	stock::text why;

	if ( !posing_read ( in, animator, state ) || !state.clip.valid ( ) || !clips_read ( in, state.clip, first, why ) )
		return;

	bool blending = state.next.valid ( ) && state.next != state.clip && clips_read ( in, state.next, second, why );
	float advance = state.playing && stock::is_finite ( state.speed ) ? step * state.speed : 0.0f;

	if ( advance != 0.0f ) {

		posing_events ( in, animator, state.clip, first, state.time, state.time + advance );
		state.time = clips_wrap ( state.time + advance, first.length, first.loop );

		if ( blending ) {

			posing_events ( in, animator, state.next, second, state.next_time, state.next_time + advance );
			state.next_time = clips_wrap ( state.next_time + advance, second.length, second.loop );
			state.faded += step;

		}

	}

	float share = blending ? ( state.fade > 0.0f ? state.faded / state.fade : 1.0f ) : 0.0f;

	if ( blending && share >= 1.0f ) {

		state.clip = state.next;
		state.time = state.next_time;
		state.next = world::entity ( );
		state.next_time = 0.0f;
		state.faded = 0.0f;
		posing_apply ( in, animator, second, state.time, nullptr, 0.0f, 0.0f );

	} else {

		posing_apply ( in, animator, first, state.time, blending ? &second : nullptr, state.next_time, share );

	}

	if ( !blending && state.next.valid ( ) && state.next == state.clip )
		state.next = world::entity ( );

	posing_write ( in, animator, state );

}

void animation::posing_tick ( world::world& in, float step ) {

	if ( in.types.animator_2d < 0 )
		return;

	stock::list < world::entity > animators;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.animator_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			animators.push ( chunk.ids [ r ] );

	stock::sort_stable ( animators, [ & ] ( world::entity a, world::entity b ) {

		return world::scene_key ( in, a ) < world::scene_key ( in, b );

	} );

	for ( world::entity one : animators )
		posing_one ( in, one, step );

}