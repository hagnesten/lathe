#include "play/cels/playing/playing.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::cel_tick ( world::world& in, float step ) {

	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < cel_moment > passed;

	if ( in.types.cels_2d < 0 )
		return;

	while ( world::query_each ( in, in.types.cels_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::cels_2d held;

			world::cells_read ( in, one, in.types.cels_2d, held );

			const cel_file* file = cel_find ( world::cells_text ( in, held.sheet ) );
			bool still = file && cel_cell_of ( file->made, held.cell, world::cells_text ( in, held.shows ) ) >= 0;
			const cel_clip* clip = file && !still ? cel_clip_of ( file->made, held.clip, world::cells_text ( in, held.first ) ) : nullptr;

			bool fades = held.blend > 0.0f;
			bool plays = clip && held.playing && held.speed > 0.0f && step > 0.0f;

			passed.clear ( );

			if ( fades )
				cel_fade ( file ? cel_clip_of ( file->made, held.leaving, world::cells_text ( in, held.first ) ) : nullptr, held, step );

			if ( plays ) {

				held.time = cel_advance ( *clip, held.time, step * held.speed, passed );

				if ( !passed.empty ( ) && passed.back ( ).ended )
					held.playing = false;

			}

			if ( plays || fades )
				world::cells_write ( in, one, in.types.cels_2d, held );

			cel_show ( in, one );

			if ( fades && world::world_has ( in, one, in.types.sprite_2d ) )
				world::world_write ( in, one, in.types.sprite_2d );

			for ( const cel_moment& moment : passed ) {

				lathe::cels_event_2d told;

				told.who = world::cells_entity ( one );
				told.clip = clip->key;
				told.key = moment.key;
				told.time = moment.time;
				told.ended = moment.ended;
				world::events_post ( in, in.types.cels_event_2d, &told, sizeof ( told ) );

			}

		}

	}

	cel_pegs ( in );

}

int32_t play::cel_place ( const cel_clip& clip, float time ) {

	int32_t low = 0;
	int32_t high = clip.starts.count ( );

	while ( high - low > 1 ) {

		int32_t middle = ( low + high ) / 2;

		if ( clip.starts [ middle ] <= time )
			low = middle;
		else
			high = middle;

	}

	return low;

}

float play::cel_advance ( const cel_clip& clip, float time, float gone, stock::list < cel_moment >& out ) {

	if ( !( clip.length > 0.0f ) || !( gone > 0.0f ) || !( gone < CEL_HOLD_MOST * CEL_HOLD_MOST ) )
		return 0.0f;

	float from = time > 0.0f ? stock::min ( time, clip.length ) : 0.0f;
	float to = from + gone;

	if ( clip.way == cel_way::ONCE ) {

		cel_moments ( clip, from, to, out );

		if ( to < clip.length )
			return to;

		while ( out.count ( ) >= CEL_EVENTS_MOST )
			out.pop ( );

		out.push ( { 0, clip.length, true } );

		return clip.length;

	}

	float rounds = stock::floor ( to / clip.length );

	if ( rounds < 1.0f ) {

		cel_moments ( clip, from, to, out );

		return to;

	}

	float left = stock::clamp ( to - rounds * clip.length, 0.0f, clip.length );

	cel_moments ( clip, from, clip.length, out );

	for ( float i = 1.0f; i < rounds && out.count ( ) < CEL_EVENTS_MOST && i < CEL_EVENTS_MOST; i += 1.0f )
		cel_moments ( clip, 0.0f, clip.length, out );

	cel_moments ( clip, 0.0f, left, out );

	return left;

}

void play::cel_moments ( const cel_clip& clip, float from, float to, stock::list < cel_moment >& out ) {

	for ( int32_t i = 0; i < clip.path.count ( ) && out.count ( ) < CEL_EVENTS_MOST; i++ ) {

		const cel_step& step = clip.steps [ clip.path [ i ] ];

		if ( !step.event.empty ( ) && clip.starts [ i ] >= from && clip.starts [ i ] < to )
			out.push ( { lathe::event_key ( step.event.get ( ) ), clip.starts [ i ], false } );

	}

}

void play::cel_show_all ( world::world& in ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.cels_2d < 0 )
		return;

	while ( world::query_each ( in, in.types.cels_2d, walk, chunk ) )
		for ( int32_t i = 0; i < chunk.count; i++ )
			cel_show ( in, chunk.ids [ i ] );

}

const play::cel_look* play::cel_worn ( const world::world& in, world::entity one, const cel_sheet& from, const lathe::cels_2d& held ) {

	const char* wears = world::cells_text ( in, held.wears );
	world::entity up = held.look == 0 && !wears [ 0 ] && from.looks.count ( ) > 1 ? world::hierarchy_parent ( in, one ) : world::entity ( );

	for ( int32_t i = 0; i < CEL_PARENTS_MOST && up.valid ( ); i++ ) {

		lathe::cels_2d above;

		if ( world::cells_read ( in, up, in.types.cels_2d, above ) ) {

			const char* name = world::cells_text ( in, above.wears );
			const cel_look* look = above.look != 0 || name [ 0 ] ? cel_look_of ( from, above.look, name ) : nullptr;

			if ( look )
				return look;

		}

		up = world::hierarchy_parent ( in, up );

	}

	return cel_look_of ( from, held.look, wears );

}

bool play::cel_show ( world::world& in, world::entity one ) {

	lathe::cels_2d held;
	lathe::sprite_2d shown;
	lathe::sprite_2d before;

	if ( !world::cells_read ( in, one, in.types.cels_2d, held ) || !world::cells_read ( in, one, in.types.sprite_2d, shown ) )
		return false;

	const cel_file* file = cel_find ( world::cells_text ( in, held.sheet ) );

	if ( !file || !file->problem.empty ( ) )
		return false;

	int32_t cell = cel_cell_of ( file->made, held.cell, world::cells_text ( in, held.shows ) );
	const cel_clip* clip = cell >= 0 ? nullptr : cel_clip_of ( file->made, held.clip, world::cells_text ( in, held.first ) );

	before = shown;

	if ( cell >= 0 )
		shown.frame = static_cast < uint32_t > ( cell );

	cel_dress ( in, file->made, clip, cel_worn ( in, one, file->made, held ), held.time, shown );
	cel_edges ( in, one, file->made, before.size, shown );

	cel_outline ( in, one, file->made, shown );

	if ( stock::bytes_equal ( &before, &shown, sizeof ( shown ) ) )
		return true;

	return world::cells_write ( in, one, in.types.sprite_2d, shown );

}

void play::cel_dress ( world::world& in, const cel_sheet& from, const cel_clip* clip, const cel_look* look, float time, lathe::sprite_2d& shown ) {

	if ( look ) {

		cel_text_set ( in, shown.picture, look->picture );
		cel_text_set ( in, shown.normals, look->normals );

	}

	cel_fit ( from, clip ? clip->steps [ clip->path [ cel_place ( *clip, time ) ] ].frame : stock::min ( static_cast < int32_t > ( shown.frame ), cel_frame_count ( from ) - 1 ), shown );

}

void play::cel_fit ( const cel_sheet& from, int32_t frame, lathe::sprite_2d& shown ) {

	bool cut = !from.cells.empty ( );

	shown.frame = static_cast < uint32_t > ( stock::max ( frame, 0 ) );
	shown.columns = static_cast < uint32_t > ( from.columns );
	shown.rows = static_cast < uint32_t > ( from.rows );

	if ( from.pixels > 0.0f && from.width > 0 )
		shown.size = { static_cast < float > ( cut ? from.cells [ static_cast < int32_t > ( shown.frame ) ].width : from.width / from.columns ) / from.pixels, static_cast < float > ( cut ? from.cells [ static_cast < int32_t > ( shown.frame ) ].height : from.height / from.rows ) / from.pixels };

	if ( static_cast < int32_t > ( shown.frame ) < from.frames.count ( ) && from.frames [ static_cast < int32_t > ( shown.frame ) ].pivoted ) {

		stock::vector2 pivot = from.frames [ static_cast < int32_t > ( shown.frame ) ].pivot;

		shown.pivot = { pivot.x, pivot.y };

	}

}

void play::cel_edges ( world::world& in, world::entity one, const cel_sheet& from, lathe::vector2 size, lathe::sprite_2d& shown ) {

	lathe::stretch_2d edges;
	lathe::vector2 natural = shown.size;
	int32_t frame = static_cast < int32_t > ( shown.frame );

	if ( !world::cells_read ( in, one, in.types.stretch_2d, edges ) )
		return;

	shown.size = size;

	if ( frame >= from.frames.count ( ) || !from.frames [ frame ].bordered )
		return;

	cel_cell cell = cel_cell_at ( from, frame );
	stock::vector4 border = from.frames [ frame ].border;
	lathe::stretch_2d before = edges;
	float wide = static_cast < float > ( cell.width );
	float high = static_cast < float > ( cell.height );

	edges.cut = { border.x / wide, border.y / high, border.z / wide, border.w / high };

	if ( from.pixels > 0.0f )
		edges.art = natural;

	if ( !stock::bytes_equal ( &edges, &before, sizeof ( edges ) ) )
		world::cells_write ( in, one, in.types.stretch_2d, edges );

}

void play::cel_outline ( world::world& in, world::entity one, const cel_sheet& from, const lathe::sprite_2d& shown ) {

	lathe::outline_2d outline;
	lathe::outline_2d before;
	lathe::collider_2d collider;

	if ( shown.frame >= static_cast < uint32_t > ( from.frames.count ( ) ) || from.frames [ static_cast < int32_t > ( shown.frame ) ].shape.empty ( ) || !world::cells_read ( in, one, in.types.outline_2d, before ) )
		return;

	const stock::list < stock::vector2 >& shape = from.frames [ static_cast < int32_t > ( shown.frame ) ].shape;

	world::cells_read ( in, one, in.types.collider_2d, collider );
	stock::bytes_zero ( outline.points, sizeof ( outline.points ) );
	outline.count = static_cast < uint32_t > ( stock::min ( shape.count ( ), LATHE_OUTLINE_POINTS ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( outline.count ); i++ ) {

		float across = shown.flip_x ? 1.0f - shape [ i ].x : shape [ i ].x;
		float up = shown.flip_y ? 1.0f - shape [ i ].y : shape [ i ].y;

		outline.points [ i ] = { ( across - shown.pivot.x ) * stock::abs ( shown.size.x ) - collider.center.x, ( up - shown.pivot.y ) * stock::abs ( shown.size.y ) - collider.center.y };

	}

	if ( !stock::bytes_equal ( &outline, &before, sizeof ( outline ) ) )
		world::cells_write ( in, one, in.types.outline_2d, outline );

}

void play::cel_text_set ( world::world& in, lathe::text& into, const stock::text& letters ) {

	world::store_handle handle = world::cells_handle ( into );

	if ( letters == world::cells_text ( in, into ) )
		return;

	world::store_text_set ( in.data, handle, letters.get ( ) );
	world::cells_hold ( into, handle );

}

bool play::cel_window ( const world::world& in, world::entity one, float* window ) {

	lathe::cels_2d held;
	lathe::sprite_2d shown;

	if ( !world::cells_read ( in, one, in.types.cels_2d, held ) || !world::cells_read ( in, one, in.types.sprite_2d, shown ) )
		return false;

	const cel_file* file = cel_find ( world::cells_text ( in, held.sheet ) );

	return file && cel_cut ( file->made, shown.frame, window );

}

bool play::cel_cut ( const cel_sheet& from, uint32_t frame, float* window ) {

	if ( frame >= static_cast < uint32_t > ( from.cells.count ( ) ) )
		return false;

	const cel_cell& cell = from.cells [ static_cast < int32_t > ( frame ) ];

	window [ 0 ] = static_cast < float > ( cell.x ) / static_cast < float > ( from.width );
	window [ 1 ] = static_cast < float > ( cell.y ) / static_cast < float > ( from.height );
	window [ 2 ] = static_cast < float > ( cell.width ) / static_cast < float > ( from.width );
	window [ 3 ] = static_cast < float > ( cell.height ) / static_cast < float > ( from.height );

	return true;

}

bool play::cel_blending ( const world::world& in, world::entity one ) {

	lathe::cels_2d held;

	return in.types.cels_2d >= 0 && world::cells_read ( in, one, in.types.cels_2d, held ) && held.blend > held.passed;

}

void play::cel_fade ( const cel_clip* old, lathe::cels_2d& held, float step ) {

	stock::list < cel_moment > unsaid;

	held.passed += step;

	if ( !old || !( held.passed < held.blend ) ) {

		held.leaving = 0;
		held.left = 0.0f;
		held.blend = 0.0f;
		held.passed = 0.0f;

		return;

	}

	if ( held.speed > 0.0f && step > 0.0f )
		held.left = cel_advance ( *old, held.left, step * held.speed, unsaid );

}

bool play::cel_leaving ( const world::world& in, world::entity one, lathe::sprite_2d& shown, float* window, float& under, float& over ) {

	lathe::cels_2d held;

	if ( !cel_blending ( in, one ) || !world::cells_read ( in, one, in.types.cels_2d, held ) || !world::cells_read ( in, one, in.types.sprite_2d, shown ) )
		return false;

	const cel_file* file = cel_find ( world::cells_text ( in, held.sheet ) );
	const cel_clip* old = file && file->problem.empty ( ) ? cel_clip_of ( file->made, held.leaving, world::cells_text ( in, held.first ) ) : nullptr;

	if ( !old )
		return false;

	float part = held.passed / held.blend;

	cel_fit ( file->made, old->steps [ old->path [ cel_place ( *old, held.left ) ] ].frame, shown );
	window [ 0 ] = static_cast < float > ( shown.frame % shown.columns ) / static_cast < float > ( shown.columns );
	window [ 1 ] = static_cast < float > ( shown.frame / shown.columns ) / static_cast < float > ( shown.rows );
	window [ 2 ] = 1.0f / static_cast < float > ( shown.columns );
	window [ 3 ] = 1.0f / static_cast < float > ( shown.rows );
	cel_cut ( file->made, shown.frame, window );
	under = stock::min ( 2.0f - part * 2.0f, 1.0f );
	over = stock::min ( part * 2.0f, 1.0f );

	return true;

}

void play::cel_pegs ( world::world& in ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.peg_2d < 0 )
		return;

	while ( world::query_each ( in, in.types.peg_2d, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			cel_peg ( in, chunk.ids [ r ] );

}

void play::cel_peg ( world::world& in, world::entity one ) {

	world::entity parent = world::hierarchy_parent ( in, one );
	lathe::peg_2d peg;
	lathe::sprite_2d over;
	lathe::sprite_2d own;
	lathe::position_2d flat;
	lathe::position deep;
	lathe::rotation_2d turned;
	stock::vector2 at;
	float turn = 0.0f;

	world::cells_read ( in, one, in.types.peg_2d, peg );

	if ( !parent.valid ( ) || !cel_point_of ( in, parent, world::cells_text ( in, peg.point ), at, turn ) || !world::cells_read ( in, parent, in.types.sprite_2d, over ) )
		return;

	if ( world::cells_read ( in, one, in.types.position_2d, flat ) ) {

		flat.value = { at.x, at.y };
		world::cells_write ( in, one, in.types.position_2d, flat );

	} else if ( world::cells_read ( in, one, in.types.position, deep ) ) {

		deep.value.x = at.x;
		deep.value.y = at.y;
		world::cells_write ( in, one, in.types.position, deep );

	}

	if ( peg.turns && world::cells_read ( in, one, in.types.rotation_2d, turned ) ) {

		turned.angle = turn * CEL_RADIANS;
		world::cells_write ( in, one, in.types.rotation_2d, turned );

	}

	bool mirrored = over.flip_x != over.flip_y;

	if ( !peg.mirrors || !world::cells_read ( in, one, in.types.sprite_2d, own ) || own.flip_y == mirrored )
		return;

	own.flip_y = mirrored;
	world::cells_write ( in, one, in.types.sprite_2d, own );

}

bool play::cel_point_of ( const world::world& in, world::entity one, const char* name, stock::vector2& at, float& turn ) {

	lathe::cels_2d held;
	lathe::sprite_2d shown;

	if ( !world::cells_read ( in, one, in.types.cels_2d, held ) || !world::cells_read ( in, one, in.types.sprite_2d, shown ) )
		return false;

	const cel_file* file = cel_find ( world::cells_text ( in, held.sheet ) );

	if ( !file || shown.frame >= static_cast < uint32_t > ( file->made.frames.count ( ) ) )
		return false;

	for ( const cel_point& point : file->made.frames [ static_cast < int32_t > ( shown.frame ) ].points ) {

		if ( !( point.name == name ) )
			continue;

		at = { ( point.at.x - shown.pivot.x ) * shown.size.x, ( point.at.y - shown.pivot.y ) * shown.size.y };
		turn = point.turn;

		if ( shown.flip_x ) {

			at.x = ( 1.0f - point.at.x - shown.pivot.x ) * shown.size.x;
			turn = 180.0f - turn;

		}

		if ( shown.flip_y ) {

			at.y = ( 1.0f - point.at.y - shown.pivot.y ) * shown.size.y;
			turn = -turn;

		}

		return true;

	}

	return false;

}