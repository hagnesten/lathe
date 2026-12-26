#include "play/lineup/lineup.h"
#include "play/cels/playing/playing.h"
#include "play/framing/framing.h"
#include "world/cells/cells.h"
#include "animation/skins/skins.h"
#include "world/links/smoothing/smoothing.h"
#include "world/links/transforms/transforms.h"
#include "world/lines/lines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit stock::atomic < uint64_t > play::lineup_stamps;

void play::lineup_clear ( lineup_state& state ) {

	state.tables.clear ( );
	state.items.clear ( );
	state.shown.clear ( );
	state.names.clear ( );
	state.stamp = 0;
	state.tick = 0;
	state.held_blending = false;
	state.spans_changed = true;

}

void play::lineup_anew ( lineup_shelf& shelf ) {

	shelf.whole.edition = 0;

	for ( lineup_state& part : shelf.parts )
		part.edition = 0;

}

void play::lineup_update ( lineup_state& state, world::world& in, const drawing_frame& frame ) {

	float affine [ 6 ] = { };
	bool anew = state.edition != in.edition || in.shown || state.frame.sees != frame.sees || ( frame.sees != LATHE_LAYERS_ALL && framing_moved ( in, state.tick ) );

	if ( anew )
		lineup_clear ( state );

	bool reframed = anew || !lineup_follows ( state.frame, frame, affine );
	uint64_t since = in.smooth ? stock::min ( state.tick, in.smooth->tick ) : state.tick;
	bool held_moved = state.held_blending;

	if ( reframed )
		state.frame = frame;

	state.fresh.clear ( );
	state.dirty_low = 0;
	state.dirty_high = 0;
	state.first_gone = state.items.count ( );

	while ( state.tables.count ( ) < in.tables.count ( ) )
		state.tables.push ( lineup_table ( ) );

	bool held = false;

	for ( const lineup_table& each : state.tables )
		held = held || !each.known || ( each.any && each.held );

	if ( held ) {

		held_moved = held_moved || world::transforms_any_touched ( in, since ) || depths_touched ( in, in.types.order_2d, since ) || depths_touched ( in, in.types.cut_2d, since );
		state.held_blending = in.smooth && ( in.smooth->edition != in.edition || world::transforms_any_touched ( in, in.smooth->tick ) );

	}

	sliding_update ( state.slides, in, frame.x, frame.y, since );

	for ( int32_t t = 0; t < in.tables.count ( ); t++ )
		lineup_table_update ( state, in, t, held_moved );

	if ( !state.fresh.empty ( ) || state.first_gone < state.items.count ( ) )
		lineup_merge ( state );

	if ( reframed && !anew ) {

		for ( int32_t i = 0; i < state.items.count ( ); i++ )
			if ( state.items [ i ].name != LINEUP_NAMELESS )
				lineup_picture ( state, in, state.items [ i ], state.shown [ i ] );

		lineup_dirty ( state, 0, state.items.count ( ) );

	}

	if ( state.dirty_high > state.dirty_low || state.spans_changed ) {

		state.before = state.stamp;
		state.stamp = lineup_stamps.add ( 1 );

	}

	if ( state.spans_changed )
		lineup_spans ( state, in );

	state.spans_changed = false;
	state.tick = in.tick;
	state.edition = in.shown ? 0 : in.edition;

}

void play::lineup_table_update ( lineup_state& state, world::world& in, int32_t index, bool held_moved ) {

	const world::table& rows = in.tables [ index ];
	lineup_table& mine = state.tables [ index ];

	if ( !mine.known && world::world_rests ( in, rows ) )
		mine.known = true;

	if ( !mine.known ) {

		const int32_t also [ LINEUP_ALSO ] = { in.types.scene_entry, in.types.order_2d, in.types.stretch_2d, in.types.stencil_2d, in.types.cut_2d, in.types.material_2d };
		const int32_t kinds [ LINEUP_KINDS ] = { in.types.shape_2d, in.types.tile_map_2d, in.types.sprite_2d, in.types.grains_2d, in.types.ribbon_2d };
		bool flat = world::table_column_of ( rows, in.types.flat_3d ) != TABLE_NO_COLUMN;

		mine.known = true;
		mine.held = world::table_column_of ( rows, in.types.parent ) != TABLE_NO_COLUMN;

		for ( int32_t k = 0; k < LINEUP_ALSO; k++ )
			mine.also [ k ] = world::table_column_of ( rows, also [ k ] );

		for ( int32_t k = 0; k < LINEUP_KINDS; k++ ) {

			mine.shows [ k ] = flat && ( k == LINEUP_TILES || k == LINEUP_SPRITE ) ? TABLE_NO_COLUMN : world::table_column_of ( rows, kinds [ k ] );
			mine.any = mine.any || mine.shows [ k ] != TABLE_NO_COLUMN;

		}

	}

	if ( !mine.any )
		return;

	while ( mine.chunks.count ( ) < rows.chunks.count ( ) )
		mine.chunks.push ( lineup_chunk ( ) );

	for ( int32_t c = 0; c < mine.chunks.count ( ); c++ ) {

		lineup_chunk& kept = mine.chunks [ c ];
		int32_t count = c < rows.chunks.count ( ) ? rows.chunks [ c ].rows : 0;
		const world::entity* ids = count > 0 ? world::table_entities ( rows, c ) : nullptr;
		bool regrouped = kept.ids.count ( ) != count || ( rows.moved >= state.tick && !stock::bytes_equal ( kept.ids.data ( ), ids, static_cast < int64_t > ( count ) * sizeof ( world::entity ) ) );

		if ( regrouped )
			lineup_regroup ( state, kept, ids, count );

		if ( count == 0 )
			continue;

		const world::table_chunk& place = rows.chunks [ c ];

		auto touched = [ & ] ( uint64_t since ) {

			bool found = world::transforms_touched ( in, rows, place, since );

			for ( int32_t column : mine.also )
				found = found || ( column != TABLE_NO_COLUMN && place.written [ column ] >= since );

			for ( int32_t k = 0; k < LINEUP_KINDS; k++ )
				found = found || ( mine.shows [ k ] != TABLE_NO_COLUMN && place.written [ mine.shows [ k ] ] >= since );

			return found;

		};

		bool blends = in.smooth && ( in.smooth->edition != in.edition || touched ( in.smooth->tick ) );

		if ( !regrouped && !blends && !kept.blending && !( mine.held && held_moved ) && !state.slides.anew && !( kept.sliding && state.slides.moved ) && !touched ( state.tick ) )
			continue;

		bool moved = !regrouped && !state.slides.anew && !kept.sliding && !( in.smooth && in.smooth->edition != in.edition ) && lineup_only_moved ( in, rows, mine, c, in.smooth ? stock::min ( state.tick, in.smooth->tick ) : state.tick );
		bool settled = !kept.turning;

		kept.blending = blends;
		kept.turning = blends && !moved;
		kept.sliding = kept.sliding && moved;

		if ( moved && settled ) {

			lineup_move ( state, in, rows, index, c );

			continue;

		}

		for ( int32_t r = 0; r < count; r++ )
			for ( int32_t k = 0; k < LINEUP_KINDS; k++ )
				if ( mine.shows [ k ] != TABLE_NO_COLUMN && framing_shown ( in, ids [ r ], state.frame.sees ) )
					lineup_row ( state, in, k, ids [ r ], index, c, r );

	}

}

bool play::lineup_only_moved ( const world::world& in, const world::table& rows, const lineup_table& mine, int32_t chunk, uint64_t since ) {

	const world::table_chunk& place = rows.chunks [ chunk ];
	const int32_t turns [ 5 ] = { in.types.rotation, in.types.scale, in.types.position_2d, in.types.rotation_2d, in.types.scale_2d };

	if ( mine.held || mine.also [ LINEUP_ORDER ] != TABLE_NO_COLUMN || world::table_column_of ( rows, in.types.position ) == TABLE_NO_COLUMN )
		return false;

	for ( int32_t k = 0; k < LINEUP_KINDS; k++ )
		if ( ( mine.shows [ k ] != TABLE_NO_COLUMN ) != ( k == LINEUP_SPRITE ) )
			return false;

	if ( place.written [ mine.shows [ LINEUP_SPRITE ] ] >= since )
		return false;

	for ( int32_t column : mine.also )
		if ( column != TABLE_NO_COLUMN && place.written [ column ] >= since )
			return false;

	for ( int32_t type : turns ) {

		int32_t column = world::table_column_of ( rows, type );

		if ( column != TABLE_NO_COLUMN && place.written [ column ] >= since )
			return false;

	}

	return true;

}

void play::lineup_move ( lineup_state& state, const world::world& in, const world::table& rows, int32_t table, int32_t chunk ) {

	const lineup_chunk& kept = state.tables [ table ].chunks [ chunk ];
	const stock::list < int32_t >& places = kept.items [ LINEUP_SPRITE ];
	int32_t position = world::table_column_of ( rows, in.types.position );
	int32_t sprite = state.tables [ table ].shows [ LINEUP_SPRITE ];

	for ( int32_t r = 0; r < kept.ids.count ( ); r++ ) {

		world::entity one = kept.ids [ r ];
		int32_t at = places [ r ];

		if ( at < 0 || state.items [ at ].name == LINEUP_NAMELESS ) {

			if ( framing_shown ( in, one, state.frame.sees ) )
				lineup_row ( state, in, LINEUP_SPRITE, one, table, chunk, r );

			continue;

		}

		lineup_item& item = state.items [ at ];
		graphics::sprite_instance& shown = state.shown [ at ];
		world::placed_transform placed = item.drawn.placed;
		float pivot [ 2 ] = { };
		float middle [ 2 ] = { };

		stock::bytes_copy ( &placed.position, world::table_cell ( rows, chunk, r, position ), 24 );

		if ( in.smooth )
			placed.position = world::smoothing_from ( in, one, placed ).position;

		if ( placed.position.z != item.drawn.depth.own.z ) {

			lineup_row ( state, in, LINEUP_SPRITE, one, table, chunk, r );

			continue;

		}

		stock::bytes_copy ( pivot, world::table_cell ( rows, chunk, r, sprite ) + LINEUP_PIVOT, 8 );
		drawing_middle ( state.frame, placed.position, shown.size, pivot, shown.angle, middle );
		item.drawn.placed.position = placed.position;
		state.work.placed++;
		state.work.moved++;

		if ( stock::bytes_equal ( shown.center, middle, 8 ) )
			continue;

		shown.center [ 0 ] = middle [ 0 ];
		shown.center [ 1 ] = middle [ 1 ];
		lineup_dirty ( state, at, at + 1 );

	}

}

void play::lineup_regroup ( lineup_state& state, lineup_chunk& kept, const world::entity* ids, int32_t count ) {

	for ( int32_t k = 0; k < LINEUP_KINDS; k++ ) {

		stock::list < int32_t >& places = kept.items [ k ];

		for ( int32_t r = 0; r < places.count ( ); r++ ) {

			if ( places [ r ] < 0 || ( r < count && ids [ r ] == kept.ids [ r ] ) )
				continue;

			state.items [ places [ r ] ].gone = true;
			state.first_gone = stock::min ( state.first_gone, places [ r ] );
			places [ r ] = -1;

		}

		places.cut ( count );

		while ( places.count ( ) < count )
			places.push ( -1 );

	}

	kept.ids.clear ( );
	kept.ids.add ( ids, count );

}

void play::lineup_row ( lineup_state& state, const world::world& in, int32_t kind, world::entity one, int32_t table, int32_t chunk, int32_t row ) {

	int32_t& at = state.tables [ table ].chunks [ chunk ].items [ kind ] [ row ];
	lineup_fresh made;
	lineup_item& item = made.item;

	item.drawn = drawing_item_of ( in, one );

	if ( state.slides.count > 0 && sliding_of ( in, one, state.slides.x, state.slides.y, item.drawn.slid ) ) {

		item.drawn.placed.position.x += item.drawn.slid [ 0 ];
		item.drawn.placed.position.y += item.drawn.slid [ 1 ];
		state.tables [ table ].chunks [ chunk ].sliding = true;

	}

	item.drawn.tiles = kind == LINEUP_TILES;
	item.drawn.sprite = kind == LINEUP_SPRITE;
	item.drawn.grains = kind == LINEUP_GRAINS;
	item.drawn.ribbon = kind == LINEUP_RIBBON;
	item.table = table;
	item.chunk = chunk;
	item.row = row;
	item.name = at >= 0 ? state.items [ at ].name : LINEUP_NAMELESS;
	item.cut = stenciling_of ( in, one );
	item.stencil = stenciling_read ( in, one, item.seen );
	lineup_coat ( in, item );
	state.work.placed++;

	if ( kind == LINEUP_SPRITE && !lineup_picture ( state, in, item, made.shown ) )
		item.name = LINEUP_NAMELESS;

	if ( at < 0 ) {

		state.fresh.push ( made );

		return;

	}

	lineup_item& old = state.items [ at ];

	if ( depths_compare ( old.drawn.depth, item.drawn.depth ) != 0 ) {

		old.gone = true;
		state.first_gone = stock::min ( state.first_gone, at );
		at = -1;
		state.fresh.push ( made );

		return;

	}

	state.spans_changed = state.spans_changed || old.name != item.name || old.crisp != item.crisp || old.bent != item.bent || old.stretched != item.stretched || old.normals != item.normals || old.stencil != item.stencil || old.seen != item.seen || old.cut.outside != item.cut.outside || !( old.cut.stencil == item.cut.stencil ) || !lineup_coat_same ( old, item );

	if ( !stock::bytes_equal ( &state.shown [ at ], &made.shown, sizeof ( graphics::sprite_instance ) ) )
		lineup_dirty ( state, at, at + 1 );

	old = item;
	state.shown [ at ] = made.shown;

}

bool play::lineup_picture ( lineup_state& state, const world::world& in, lineup_item& item, graphics::sprite_instance& shown ) {

	code::module_picture picture;
	graphics::sprite placed;

	if ( !drawing_picture ( in, item.drawn, state.frame, picture ) )
		return false;

	item.name = lineup_name ( state, picture.path, item.name );
	item.crisp = picture.crisp;
	item.bent = animation::skins_is ( in, item.drawn.one );
	item.stretched = !item.bent && ( world::world_has ( in, item.drawn.one, in.types.stretch_2d ) || cel_blending ( in, item.drawn.one ) );
	item.normals = picture.normals != nullptr;

	for ( int32_t i = 0; i < 2; i++ ) {

		placed.position [ i ] = picture.center [ i ];
		placed.size [ i ] = picture.size [ i ];

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		placed.source [ i ] = picture.window [ i ];
		placed.tint [ i ] = picture.color [ i ];

	}

	placed.angle = picture.angle;
	placed.flip_x = picture.flip_x;
	placed.flip_y = picture.flip_y;
	graphics::sprite_instance_fill ( placed, 1, 1, true, shown );

	return true;

}

int32_t play::lineup_name ( lineup_state& state, const char* path, int32_t guess ) {

	int32_t last = state.names.count ( ) - 1;

	if ( guess >= 0 && state.names.keys [ guess ] == path )
		return guess;

	if ( last >= 0 && state.names.keys [ last ] == path )
		return last;

	stock::text name ( path );

	state.work.named++;

	if ( const int32_t* found = state.names.find ( name ) )
		return *found;

	return state.names.set ( name, state.names.count ( ) );

}

bool play::lineup_before ( const lineup_item& a, const lineup_item& b ) {

	int32_t way = depths_compare ( a.drawn.depth, b.drawn.depth );

	return way != 0 ? way < 0 : drawing_rank ( a.drawn ) < drawing_rank ( b.drawn );

}

void play::lineup_merge ( lineup_state& state ) {

	stock::sort_stable ( state.fresh, [ ] ( const lineup_fresh& a, const lineup_fresh& b ) {

		return lineup_before ( a.item, b.item );

	} );

	int32_t low = 0;
	int32_t high = state.fresh.empty ( ) ? 0 : state.first_gone;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( lineup_before ( state.fresh [ 0 ].item, state.items [ middle ] ) )
			high = middle;
		else
			low = middle + 1;

	}

	int32_t first = state.fresh.empty ( ) ? state.first_gone : low;
	int32_t next = 0;

	state.tail.clear ( );

	for ( int32_t i = first; i < state.items.count ( ); i++ )
		if ( !state.items [ i ].gone )
			state.tail.push ( lineup_fresh { state.items [ i ], state.shown [ i ] } );

	state.items.cut ( first );
	state.shown.cut ( first );

	auto put = [ & ] ( const lineup_fresh& one ) {

		state.tables [ one.item.table ].chunks [ one.item.chunk ].items [ drawing_rank ( one.item.drawn ) ] [ one.item.row ] = state.items.count ( );
		state.items.push ( one.item );
		state.shown.push ( one.shown );

	};

	for ( const lineup_fresh& kept : state.tail ) {

		while ( next < state.fresh.count ( ) && lineup_before ( state.fresh [ next ].item, kept.item ) )
			put ( state.fresh [ next++ ] );

		put ( kept );

	}

	while ( next < state.fresh.count ( ) )
		put ( state.fresh [ next++ ] );

	state.work.sorted += state.fresh.count ( );
	state.spans_changed = true;
	state.dirty_low = stock::min ( state.dirty_low, first );
	state.dirty_high = stock::min ( state.dirty_high, state.items.count ( ) );
	lineup_dirty ( state, first, state.items.count ( ) );

}

void play::lineup_dirty ( lineup_state& state, int32_t low, int32_t high ) {

	if ( high <= low )
		return;

	bool any = state.dirty_high > state.dirty_low;

	state.dirty_low = any ? stock::min ( state.dirty_low, low ) : low;
	state.dirty_high = any ? stock::max ( state.dirty_high, high ) : high;

}

play::lineup_way play::lineup_way_of ( const lineup_item& item ) {

	if ( item.drawn.tiles )
		return lineup_way::TILES;

	if ( item.drawn.grains )
		return lineup_way::GRAINS;

	if ( item.drawn.ribbon )
		return lineup_way::RIBBONS;

	if ( !item.drawn.sprite )
		return lineup_way::SHAPES;

	return item.bent ? lineup_way::BENT : item.stretched ? lineup_way::STRETCHED : lineup_way::SPRITES;

}

void play::lineup_coat ( const world::world& in, lineup_item& item ) {

	lathe::material_2d from;

	item.coated = world::cells_read ( in, item.drawn.one, in.types.material_2d, from );

	if ( !item.coated )
		return;

	stock::bytes_copy ( &item.coat, &from.file, sizeof ( item.coat ) );
	stock::bytes_copy ( item.own, &from.own, sizeof ( item.own ) );

	const char* path = world::store_text ( in.data, item.coat );

	item.coated = path && path [ 0 ];

}

bool play::lineup_coat_same ( const lineup_item& a, const lineup_item& b ) {

	return a.coated == b.coated && ( !a.coated || ( stock::bytes_equal ( &a.coat, &b.coat, sizeof ( a.coat ) ) && stock::bytes_equal ( a.own, b.own, sizeof ( a.own ) ) && a.drawn.placed.position.z == b.drawn.placed.position.z ) );

}

void play::lineup_stencils ( lineup_state& state, const world::world& in ) {

	stock::list < world::entity > path;
	world::entity last;

	state.stencils.clear ( );
	state.stencil_items.clear ( );

	for ( const lineup_item& item : state.items ) {

		if ( !item.cut.stencil.valid ( ) || item.cut.stencil == last )
			continue;

		last = item.cut.stencil;
		stenciling_add ( in, last, path, state.stencils );

	}

	for ( int32_t i = 0; !state.stencils.empty ( ) && i < state.items.count ( ); i++ )
		if ( state.items [ i ].stencil && state.stencils.find ( state.items [ i ].drawn.one ) >= 0 )
			state.stencil_items.push ( i );

}

void play::lineup_spans ( lineup_state& state, const world::world& in ) {

	state.spans.clear ( );
	state.runs.clear ( );
	state.normals = false;
	state.coats = false;
	state.arranged = lineup_stamps.add ( 1 );
	lineup_stencils ( state, in );

	for ( int32_t i = 0; i < state.items.count ( ); i++ ) {

		const lineup_item& item = state.items [ i ];
		lineup_way way = lineup_way_of ( item );

		if ( ( item.drawn.sprite && item.name == LINEUP_NAMELESS ) || ( item.stencil && !item.seen ) )
			continue;

		int32_t cut = item.cut.stencil.valid ( ) ? state.stencils.find ( item.cut.stencil ) : -1;

		state.normals = state.normals || item.normals;
		state.coats = state.coats || item.coated;

		if ( state.spans.empty ( ) || state.spans.back ( ).way != way || state.spans.back ( ).stencil != cut || ( state.spans.back ( ).coated >= 0 ) != item.coated || ( item.coated && !lineup_coat_same ( state.items [ state.spans.back ( ).coated ], item ) ) || ( cut >= 0 && state.spans.back ( ).outside != item.cut.outside ) || ( way != lineup_way::SPRITES && state.spans.back ( ).first + state.spans.back ( ).count != i ) )
			state.spans.push ( lineup_span { way, way == lineup_way::SPRITES ? state.runs.count ( ) : i, 0, cut, cut >= 0 && item.cut.outside, item.coated ? i : -1 } );

		lineup_span& span = state.spans.back ( );

		if ( way != lineup_way::SPRITES ) {

			span.count++;

			continue;

		}

		if ( span.count > 0 ) {

			graphics::sheaf_run& run = state.runs.back ( );

			if ( run.first + run.count == i && run.name == item.name && run.crisp == item.crisp ) {

				run.count++;

				continue;

			}

		}

		state.runs.push ( graphics::sheaf_run { i, 1, item.name, item.crisp } );
		span.count++;

	}

}

bool play::lineup_follows ( const drawing_frame& kept, const drawing_frame& now, float* affine ) {

	if ( kept.snap != now.snap || kept.step != now.step || !( kept.scale > 0.0f ) )
		return false;

	float zoom = now.scale / kept.scale;
	float moved_x = static_cast < float > ( ( kept.x - now.x ) * now.scale );
	float moved_y = static_cast < float > ( ( kept.y - now.y ) * now.scale );

	if ( now.snap ) {

		if ( zoom != 1.0f || kept.width != now.width || kept.height != now.height )
			return false;

		moved_x = stock::round ( moved_x );
		moved_y = stock::round ( moved_y );

	}

	affine [ 0 ] = zoom;
	affine [ 1 ] = 0.0f;
	affine [ 2 ] = 0.0f;
	affine [ 3 ] = zoom;
	affine [ 4 ] = now.left + now.width * 0.5f + moved_x - zoom * ( kept.left + kept.width * 0.5f );
	affine [ 5 ] = now.top + now.height * 0.5f - moved_y - zoom * ( kept.top + kept.height * 0.5f );

	return zoom <= LINEUP_ZOOM_MOST && zoom * LINEUP_ZOOM_MOST >= 1.0f && stock::abs ( moved_x ) < LINEUP_SHIFT_MOST && stock::abs ( moved_y ) < LINEUP_SHIFT_MOST;

}

graphics::sprite_sheaf play::lineup_sheaf ( const lineup_state& state ) {

	graphics::sprite_sheaf made;

	made.stamp = state.stamp;
	made.before = state.before;
	made.instances = state.shown.data ( );
	made.count = state.shown.count ( );
	made.dirty_first = state.dirty_low;
	made.dirty_count = state.dirty_high - state.dirty_low;
	made.names = state.names.keys.data ( );
	made.name_count = state.names.count ( );
	made.arranged = state.arranged;
	made.runs = state.runs.data ( );
	made.run_count = state.runs.count ( );

	return made;

}