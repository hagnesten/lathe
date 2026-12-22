#include "play/spatial/ambience/ambience.h"
#include "play/drawing/drawing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "world/store/store.h"

float play::ambience_inside ( const lathe::ambience_3d& one, stock::vector3 from_center ) {

	float out = 0.0f;

	if ( one.shape == lathe::AMBIENCE_EVERYWHERE )
		return 1.0f;

	if ( one.shape == lathe::AMBIENCE_BALL ) {

		out = stock::length ( from_center ) - stock::max ( one.size.x, 0.0f ) * 0.5f;

	} else {

		stock::vector3 beyond = stock::abs ( from_center ) - stock::vector3 { one.size.x, one.size.y, one.size.z } * 0.5f;

		out = stock::length ( stock::vector3 { stock::max ( beyond.x, 0.0f ), stock::max ( beyond.y, 0.0f ), stock::max ( beyond.z, 0.0f ) } );

	}

	return out <= 0.0f ? 1.0f : one.edge > 0.0f ? stock::max ( 1.0f - out / one.edge, 0.0f ) : 0.0f;

}

void play::ambience_places ( world::world& in, const listener& ear, stock::list < ambience_place >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	out.clear ( );

	while ( world::query_each ( in, in.types.ambience_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			ambience_place made;

			made.one = chunk.ids [ r ];
			stock::bytes_copy ( &made.settings, world::world_read ( in, made.one, in.types.ambience_3d ), sizeof ( made.settings ) );

			if ( !made.settings.active )
				continue;

			world::placed_transform placed = drawing_place ( in, made.one );

			made.inside = ambience_inside ( made.settings, stock::rotate ( stock::conjugate ( placed.rotation ), stock::relative ( ear.place, placed.position ) ) );
			out.push ( made );

		}

	}

	stock::sort_stable ( out, [ ] ( const ambience_place& a, const ambience_place& b ) {

		return a.settings.priority > b.settings.priority;

	} );

	ambience_share ( out );

}

void play::ambience_share ( stock::list < ambience_place >& places ) {

	float left = 1.0f;

	for ( int32_t first = 0; first < places.count ( ); ) {

		int32_t end = first;
		float asked = 0.0f;

		while ( end < places.count ( ) && places [ end ].settings.priority == places [ first ].settings.priority )
			asked += places [ end++ ].inside;

		float scale = left / stock::max ( asked, 1.0f );

		for ( int32_t i = first; i < end; i++ )
			places [ i ].share = places [ i ].inside * scale;

		left -= asked * scale;
		first = end;

	}

}

void play::ambience_follow ( ambience_state& state, world::world& in, const listener& ear, double seconds ) {

	stock::list < ambience_place > places;
	world::query_walk walk;
	world::query_chunk chunk;

	ambience_places ( in, ear, places );
	state.due.clear ( );

	for ( ambience_bed& one : state.beds )
		one.wanted = 0.0f;

	for ( ambience_wait& one : state.waits )
		one.seen = false;

	while ( world::query_each ( in, in.types.ambience_layer_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			world::entity above = world::world_has ( in, one, in.types.ambience_3d ) ? one : world::hierarchy_parent ( in, one );

			for ( const ambience_place& place : places )
				if ( place.one == above )
					ambience_layer ( state, in, one, place, ear, seconds );

		}

	}

	for ( ambience_bed& one : state.beds ) {

		float step = one.fade > 0.0f ? static_cast < float > ( seconds ) / one.fade : 1.0f;

		one.level = stock::clamp ( one.wanted, one.level - step, one.level + step );

	}

	for ( int32_t i = state.waits.count ( ) - 1; i >= 0; i-- )
		if ( !state.waits [ i ].seen )
			state.waits.remove ( i );

}

void play::ambience_layer ( ambience_state& state, const world::world& in, world::entity one, const ambience_place& place, const listener& ear, double seconds ) {

	lathe::ambience_layer_3d layer;
	world::store_handle handles [ 2 ];

	stock::bytes_copy ( &layer, world::world_read ( in, one, in.types.ambience_layer_3d ), sizeof ( layer ) );
	stock::bytes_copy ( handles, &layer.clip, 8 );
	stock::bytes_copy ( handles + 1, &layer.bus, 8 );

	const char* clip = world::store_text ( in.data, handles [ 0 ] );
	const char* bus = world::store_text ( in.data, handles [ 1 ] );
	stock::text path = stock::text ( clip ? clip : "" );
	stock::text route = stock::text ( bus ? bus : "" );

	if ( path.empty ( ) )
		return;

	if ( layer.kind == lathe::AMBIENCE_SHOT ) {

		ambience_wait_for ( state, world::scene_key ( in, one ), layer, place, path, route, seconds );

		return;

	}

	float level = stock::sqrt ( place.share ) * stock::clamp ( place.settings.volume, 0.0f, 4.0f ) * stock::clamp ( layer.volume, 0.0f, 4.0f );

	if ( level <= AMBIENCE_SILENT )
		return;

	ambience_bed& bed = ambience_bed_of ( state, path, route, layer.kind == lathe::AMBIENCE_FIELD );

	if ( bed.field && level > bed.wanted )
		bed.facing = stock::conjugate ( drawing_place ( in, one ).rotation ) * ear.turn;

	bed.wanted = stock::max ( bed.wanted, level );
	bed.fade = place.settings.fade;

}

play::ambience_bed& play::ambience_bed_of ( ambience_state& state, const stock::text& path, const stock::text& bus, bool field ) {

	for ( ambience_bed& one : state.beds )
		if ( one.path == path && one.bus == bus && one.field == field )
			return one;

	ambience_bed made;

	made.path = path;
	made.bus = bus;
	made.field = field;
	state.beds.push ( made );

	return state.beds.back ( );

}

void play::ambience_wait_for ( ambience_state& state, uint64_t key, const lathe::ambience_layer_3d& layer, const ambience_place& place, const stock::text& path, const stock::text& bus, double seconds ) {

	float least = stock::max ( layer.every_least, AMBIENCE_WAIT_LEAST );
	float most = stock::max ( layer.every_most, least );
	int32_t at = 0;

	while ( at < state.waits.count ( ) && state.waits [ at ].key != key )
		at++;

	if ( at == state.waits.count ( ) ) {

		ambience_wait made;

		made.key = key;
		made.left = stock::random_between ( state.chance, 0.0f, most );
		state.waits.push ( made );

	}

	ambience_wait& wait = state.waits [ at ];

	wait.seen = true;

	if ( place.share <= AMBIENCE_SILENT )
		return;

	wait.left -= static_cast < float > ( seconds );

	if ( wait.left > 0.0f )
		return;

	float near = stock::max ( layer.near, 0.1f );
	float away = stock::random_between ( state.chance, near, stock::max ( layer.far, near ) );
	float swing = stock::clamp ( layer.pitch_swing, 0.0f, AMBIENCE_PITCH_MOST );
	ambience_shot shot;

	wait.left = stock::random_between ( state.chance, least, most );
	shot.path = path;
	shot.bus = bus;
	shot.volume = stock::sqrt ( place.share ) * stock::clamp ( place.settings.volume, 0.0f, 4.0f ) * stock::clamp ( layer.volume, 0.0f, 4.0f ) * near / away;
	shot.angle = stock::random_between ( state.chance, -stock::pi_float, stock::pi_float );
	shot.pitch = stock::random_between ( state.chance, 1.0f - swing, 1.0f + swing );
	state.due.push ( shot );

}

bool play::ambience_over ( const ambience_bed& bed ) {

	return bed.level <= AMBIENCE_SILENT && bed.wanted <= AMBIENCE_SILENT;

}

void play::ambience_stop ( ambience_state& state ) {

	music_stop ( state.streams );
	state.beds.clear ( );
	state.waits.clear ( );
	state.due.clear ( );

}