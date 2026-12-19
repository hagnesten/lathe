#include "animation/posing/posing.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "stock/containers/sorting/sorting.h"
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

	const uint8_t* cell = in.types.animator_2d >= 0 ? world::world_read ( in, one, in.types.animator_2d ) : nullptr;
	world::entity clip;
	world::entity next;

	out = animator_state ( );

	if ( !cell )
		return false;

	stock::bytes_copy ( &clip, cell, 8 );
	stock::bytes_copy ( &next, cell + 8, 8 );
	stock::bytes_copy ( &out.time, cell + 16, 4 );
	stock::bytes_copy ( &out.speed, cell + 20, 4 );
	stock::bytes_copy ( &out.next_time, cell + 24, 4 );
	stock::bytes_copy ( &out.fade, cell + 28, 4 );
	stock::bytes_copy ( &out.faded, cell + 32, 4 );
	out.playing = cell [ 36 ] != 0;
	out.clip = world::world_link ( in, clip );
	out.next = world::world_link ( in, next );

	return true;

}

void animation::posing_write ( world::world& in, world::entity one, const animator_state& state ) {

	uint8_t* cell = in.types.animator_2d >= 0 ? world::world_write ( in, one, in.types.animator_2d ) : nullptr;

	if ( !cell )
		return;

	stock::bytes_copy ( cell, &state.clip, 8 );
	stock::bytes_copy ( cell + 8, &state.next, 8 );
	stock::bytes_copy ( cell + 16, &state.time, 4 );
	stock::bytes_copy ( cell + 20, &state.speed, 4 );
	stock::bytes_copy ( cell + 24, &state.next_time, 4 );
	stock::bytes_copy ( cell + 28, &state.fade, 4 );
	stock::bytes_copy ( cell + 32, &state.faded, 4 );
	cell [ 36 ] = state.playing ? 1 : 0;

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

				if ( other_track.channel == track.channel && same_target && !other_track.keys.empty ( ) )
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

				channels_set ( in, target, track.channel, here );

				continue;

			}

			if ( match )
				there = clips_sample ( *match, their_time );
			else if ( !posing_rest ( in, target, track.channel, there ) )
				there = here;

			if ( channels_stepped ( track.channel ) )
				channels_set ( in, target, track.channel, weight >= 0.5f ? there : here );
			else
				channels_set ( in, target, track.channel, here + ( there - here ) * weight );

		}

	}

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

			uint8_t record [ TYPES_ANIMATION_EVENT_2D_SIZE ] = { };
			uint32_t named = posing_key ( posing_picture ( clip, key.value ) );

			stock::bytes_copy ( record, &animator, 8 );
			stock::bytes_copy ( record + 8, &holder, 8 );
			stock::bytes_copy ( record + 16, &named, 4 );
			stock::bytes_copy ( record + 20, &key.time, 4 );
			world::events_post ( in, in.types.animation_event_2d, record, TYPES_ANIMATION_EVENT_2D_SIZE );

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