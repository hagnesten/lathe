#include "play/casting/casting.h"
#include "play/shadowing/shadowing.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "physics/geometry/outlines/outlines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "sdk/lathe/lathe.h"

constinit play::casting_hold play::casting_now;

play::casting_sheet* play::casting_open ( const char* picture, int32_t columns, int32_t rows ) {

	stock::text file;
	stock::text part;

	image::decoding_split ( stock::text ( picture ), file, part );

	stock::text full = animation::shelf_full ( file.get ( ) );

	if ( !casting_now.open )
		casting_now.open = stock::create < casting_shelf > ( stock::memory_tag::ASSETS );

	for ( casting_sheet* one : casting_now.open->sheets )
		if ( one->columns == columns && one->rows == rows && one->full == full && one->part == part )
			return one;

	casting_sheet* made = stock::create < casting_sheet > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;
	image::picture read;
	stock::text why;

	made->full = full;
	made->part = part;
	made->columns = columns;
	made->rows = rows;
	made->usable = content::mounting_load ( full, bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why ) && image::convert ( read, image::layout::RGBA8, made->pixels ) && made->pixels.width >= columns && made->pixels.height >= rows;
	casting_now.open->sheets.push ( made );

	return made;

}

bool play::casting_fit ( const stock::list < stock::vector2 >& traced, float tolerance, float coarsest, stock::list < stock::vector2 >& out ) {

	for ( float reach = tolerance; reach <= stock::max ( coarsest, tolerance ); reach *= CASTING_COARSER ) {

		image::silhouette_simplify ( traced, reach, out );
		physics::outlines_clean ( out, true );

		if ( out.count ( ) < 3 )
			return false;

		if ( out.count ( ) <= CASTING_POINTS_MOST && !physics::outlines_cross ( out ) )
			return true;

	}

	return false;

}

void play::casting_trace ( const casting_sheet& sheet, casting_frame& out ) {

	image::silhouette_window window;
	stock::list < int32_t > labels;
	stock::list < image::silhouette_island > islands;

	window.width = sheet.pixels.width / sheet.columns;
	window.height = sheet.pixels.height / sheet.rows;
	window.x = out.frame % sheet.columns * window.width;
	window.y = out.frame / sheet.columns * window.height;
	image::silhouette_label ( sheet.pixels, window, labels, islands );

	for ( int32_t i = 0; i < islands.count ( ); i++ ) {

		stock::list < stock::vector2 > traced;
		stock::list < stock::vector2 > fitted;
		stock::list < physics::outline_loop > loops;

		image::silhouette_walk ( labels, window, i + 1, islands [ i ].start, traced );

		if ( !casting_fit ( traced, out.tolerance, static_cast < float > ( stock::max ( window.width, window.height ) ), fitted ) )
			continue;

		physics::outlines_split ( fitted, loops );

		for ( const physics::outline_loop& loop : loops ) {

			for ( int32_t corner : loop.corners )
				out.corners.push ( { fitted [ corner ].x / static_cast < float > ( window.width ), 1.0f - fitted [ corner ].y / static_cast < float > ( window.height ) } );

			out.counts.push ( loop.corners.count ( ) );

		}

	}

}

bool play::casting_shape ( const char* picture, int32_t columns, int32_t rows, int32_t frame, float tolerance, stock::list < stock::vector2 >& corners, stock::list < int32_t >& counts ) {

	corners.clear ( );
	counts.clear ( );

	if ( !picture || !picture [ 0 ] )
		return false;

	stock::spin_hold held ( casting_now.guard );
	casting_sheet* sheet = casting_open ( picture, columns, rows );

	if ( !sheet->usable )
		return false;

	for ( const casting_frame& one : sheet->frames ) {

		if ( one.frame != frame || one.tolerance != tolerance )
			continue;

		corners = one.corners;
		counts = one.counts;

		return !counts.empty ( );

	}

	if ( sheet->frames.count ( ) >= CASTING_FRAMES_MOST )
		sheet->frames.clear ( );

	casting_frame& made = sheet->frames.emplace ( );

	made.frame = frame;
	made.tolerance = tolerance;
	casting_trace ( *sheet, made );
	corners = made.corners;
	counts = made.counts;

	return !counts.empty ( );

}

bool play::casting_sprite ( const world::world& in, world::entity one, const world::placed_transform& placed, stock::list < stock::vector2 >& corners, stock::list < int32_t >& counts ) {

	lathe::shadow_2d shadow;
	lathe::sprite_2d sprite;
	world::store_handle picture;

	corners.clear ( );
	counts.clear ( );

	if ( !world::world_has ( in, one, in.types.shadow_2d ) || !world::world_has ( in, one, in.types.sprite_2d ) )
		return false;

	stock::bytes_copy ( &shadow, world::world_read ( in, one, in.types.shadow_2d ), sizeof ( shadow ) );
	stock::bytes_copy ( &sprite, world::world_read ( in, one, in.types.sprite_2d ), sizeof ( sprite ) );
	stock::bytes_copy ( &picture, &sprite.picture, sizeof ( picture ) );

	int32_t columns = static_cast < int32_t > ( stock::clamp < uint32_t > ( sprite.columns, 1u, TYPES_SPRITE_SHEET_MOST ) );
	int32_t rows = static_cast < int32_t > ( stock::clamp < uint32_t > ( sprite.rows, 1u, TYPES_SPRITE_SHEET_MOST ) );
	int32_t frame = static_cast < int32_t > ( sprite.frame % static_cast < uint32_t > ( columns * rows ) );
	float tolerance = stock::is_finite ( shadow.tolerance ) ? stock::clamp ( shadow.tolerance, CASTING_TOLERANCE_LEAST, CASTING_TOLERANCE_MOST ) : 1.0f;

	if ( shadow.from != lathe::SHADOW_2D_SPRITE || !casting_shape ( world::store_text ( in.data, picture ), columns, rows, frame, tolerance, corners, counts ) )
		return false;

	float wide = stock::abs ( sprite.size.x ) * placed.scale.x;
	float high = stock::abs ( sprite.size.y ) * placed.scale.y;
	bool mirrored = ( sprite.flip_x != sprite.flip_y ) == ( wide * high > 0.0f );

	for ( stock::vector2& corner : corners ) {

		float across = sprite.flip_x ? 1.0f - corner.x : corner.x;
		float up = sprite.flip_y ? 1.0f - corner.y : corner.y;

		corner = { ( across - sprite.pivot.x ) * wide, ( up - sprite.pivot.y ) * high };

	}

	for ( int32_t c = 0, first = 0; c < counts.count ( ); first += counts [ c ], c++ )
		for ( int32_t i = 0; !mirrored && i < counts [ c ] / 2; i++ )
			stock::swap ( corners [ first + i ], corners [ first + counts [ c ] - 1 - i ] );

	return true;

}

void play::casting_shadow ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& out ) {

	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	if ( !casting_sprite ( in, one, placed, corners, counts ) )
		return;

	for ( int32_t c = 0, first = 0; c < counts.count ( ) && out.count ( ) < SHADOWING_CASTERS_MOST; first += counts [ c ], c++ )
		shadowing_corners ( placed, frame, corners.data ( ) + first, counts [ c ], points, out );

}

bool play::casting_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	out.clear ( );

	if ( in.types.shadow_2d < 0 )
		return false;

	world::placed_transform placed = drawing_place ( in, one );
	float turn = drawing_turn ( placed.rotation );
	float c = stock::cos ( turn );
	float s = stock::sin ( turn );

	if ( !casting_sprite ( in, one, placed, corners, counts ) )
		return false;

	stock::list < stock::vector2 > sides;

	for ( int32_t k = 0, first = 0; k < counts.count ( ); first += counts [ k ], k++ ) {

		for ( int32_t i = 0; i < counts [ k ]; i++ ) {

			sides.push ( corners [ first + i ] );
			sides.push ( corners [ first + ( i + 1 ) % counts [ k ] ] );

		}

	}

	for ( int32_t i = 0; i < sides.count ( ); i += 2 ) {

		stock::vector2 from = sides [ i ];
		stock::vector2 to = sides [ i + 1 ];
		bool shared = false;

		for ( int32_t k = 0; k < sides.count ( ) && !shared; k += 2 )
			shared = sides [ k ].x == to.x && sides [ k ].y == to.y && sides [ k + 1 ].x == from.x && sides [ k + 1 ].y == from.y;

		if ( !shared ) {

			out.push ( { placed.position.x + static_cast < double > ( from.x * c - from.y * s ), placed.position.y + static_cast < double > ( from.x * s + from.y * c ), placed.position.z } );
			out.push ( { placed.position.x + static_cast < double > ( to.x * c - to.y * s ), placed.position.y + static_cast < double > ( to.x * s + to.y * c ), placed.position.z } );

		}

	}

	return true;

}

void play::casting_forget ( const stock::text& full ) {

	stock::spin_hold held ( casting_now.guard );

	for ( int32_t i = casting_now.open ? casting_now.open->sheets.count ( ) - 1 : -1; i >= 0; i-- ) {

		if ( casting_now.open->sheets [ i ]->full != full )
			continue;

		stock::destroy ( casting_now.open->sheets [ i ] );
		casting_now.open->sheets.remove_fast ( i );

	}

}

void play::casting_close ( ) {

	stock::spin_hold held ( casting_now.guard );

	if ( !casting_now.open )
		return;

	for ( casting_sheet* one : casting_now.open->sheets )
		stock::destroy ( one );

	stock::destroy ( casting_now.open );
	casting_now.open = nullptr;

}