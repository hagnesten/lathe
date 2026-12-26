#include "play/sketch_looks/sketch_looks.h"
#include "fonts/text/layout/layout.h"
#include "gpu/formats/formats.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

bool play::sketch_looks_takes ( sketch_part part, const sketch_mark& mark ) {

	return part == sketch_part::EVERY || mark.flat == ( part == sketch_part::FLAT );

}

void play::sketch_looks_color ( const sketches_state& state, const sketch_mark& mark, float* out ) {

	stock::bytes_copy ( out, mark.color [ 3 ] > 0.0f ? mark.color : state.names [ mark.name ].color, sizeof ( mark.color ) );

}

play::sketch_part play::sketch_looks_part ( world::world& in, bool flat ) {

	drawing_seat seats [ DRAWING_EYES_MOST ];
	bool both = drawing_seats ( in, in.types.camera_2d, seats ) > 0 && drawing_seats ( in, in.types.camera_3d, seats ) > 0;

	return !both ? sketch_part::EVERY : flat ? sketch_part::FLAT : sketch_part::SOLID;

}

void play::sketch_looks_outline ( const sketch_mark& mark, bool flat, stock::vector3d eye, stock::list < stock::vector3d >& out ) {

	out.clear ( );

	if ( mark.kind == lathe::sketch_kind::LINE || mark.kind == lathe::sketch_kind::ARROW ) {

		out.push ( mark.from );
		out.push ( mark.to );

		if ( mark.kind == lathe::sketch_kind::ARROW && !flat )
			sketch_looks_head ( mark, eye, out );

		return;

	}

	stock::vector3 half = stock::rough ( mark.to ) * ( mark.kind == lathe::sketch_kind::BOX ? 0.5f : 1.0f );

	if ( mark.kind == lathe::sketch_kind::BOX ) {

		for ( int32_t i = 0; i < 8; i++ ) {

			for ( int32_t bit = 1; bit < 8; bit <<= 1 ) {

				if ( ( i & bit ) || ( flat && ( ( i | bit ) & 4 ) ) )
					continue;

				const int32_t corners [ 2 ] = { i, i | bit };

				for ( int32_t corner : corners )
					out.push ( stock::offset ( mark.from, stock::rotate ( mark.turn, { corner & 1 ? half.x : -half.x, corner & 2 ? half.y : -half.y, flat || half.z == 0.0f ? 0.0f : corner & 4 ? half.z : -half.z } ) ) );

			}

		}

	} else if ( mark.kind == lathe::sketch_kind::SPHERE ) {

		for ( int32_t ring = 0; ring < ( flat || mark.flat ? 1 : 3 ); ring++ ) {

			for ( int32_t i = 0; i < SKETCH_LOOKS_STEPS * 2; i++ ) {

				float angle = static_cast < float > ( ( i + 1 ) / 2 ) * 2.0f * stock::pi_float / static_cast < float > ( SKETCH_LOOKS_STEPS );
				float a = stock::cos ( angle ) * half.x;
				float b = stock::sin ( angle ) * half.x;

				out.push ( stock::offset ( mark.from, ring == 0 ? stock::vector3 { a, b, 0.0f } : ring == 1 ? stock::vector3 { a, 0.0f, b } : stock::vector3 { 0.0f, a, b } ) );

			}

		}

	}

}

void play::sketch_looks_head ( const sketch_mark& mark, stock::vector3d eye, stock::list < stock::vector3d >& out ) {

	stock::vector3 along = stock::relative ( mark.to, mark.from );
	float reach = stock::length ( along );

	if ( reach <= 0.0f )
		return;

	stock::vector3 way = along * ( 1.0f / reach );
	stock::vector3 side = stock::normalize ( stock::cross ( way, stock::abs ( way.y ) < 0.9f ? stock::vector3 { 0.0f, 1.0f, 0.0f } : stock::vector3 { 1.0f, 0.0f, 0.0f } ) );
	stock::vector3 up = stock::cross ( side, way );
	float size = stock::min ( reach * SKETCH_LOOKS_HEAD_MOST, stock::length ( stock::relative ( mark.to, eye ) ) * SKETCH_LOOKS_HEAD_FAR );

	const stock::vector3 sides [ 4 ] = { side, side * -1.0f, up, up * -1.0f };

	for ( const stock::vector3& toward : sides ) {

		out.push ( mark.to );
		out.push ( stock::offset ( mark.to, ( toward * 0.4f - way ) * size ) );

	}

}

void play::sketch_looks_solid ( const sketches_state& state, sketch_part part, stock::vector3d eye, graphics::scene_view& out ) {

	const sketches_state& from = sketches_source ( state );
	stock::list < sketch_seen > seen;
	stock::list < stock::vector3d > outline;

	sketches_shown ( from, seen );

	for ( const sketch_seen& one : seen ) {

		if ( !sketch_looks_takes ( part, *one.mark ) )
			continue;

		graphics::mesh_line line;
		float color [ 4 ];

		sketch_looks_color ( from, *one.mark, color );
		gpu::format_srgb_light ( color, line.color );
		sketch_looks_outline ( *one.mark, false, eye, outline );

		for ( int32_t i = 0; i + 1 < outline.count ( ); i += 2 ) {

			stock::vector3 ends [ 2 ] = { stock::relative ( outline [ i ], eye ), stock::relative ( outline [ i + 1 ], eye ) };
			graphics::mesh_line through = line;

			stock::bytes_copy ( line.from, &ends [ 0 ], sizeof ( line.from ) );
			stock::bytes_copy ( line.to, &ends [ 1 ], sizeof ( line.to ) );
			stock::bytes_copy ( through.from, line.from, sizeof ( line.from ) );
			stock::bytes_copy ( through.to, line.to, sizeof ( line.to ) );

			if ( !one.mark->over ) {

				through.color [ 3 ] *= SKETCH_LOOKS_BEHIND;
				out.lines.push ( line );

			}

			out.over_lines.push ( through );

		}

	}

}

bool play::sketch_looks_place ( const sketch_sight& sight, stock::vector3d at, float& x, float& y ) {

	const drawing_frame& frame = sight.frame;

	if ( sight.flat ) {

		x = frame.left + frame.width * 0.5f + static_cast < float > ( ( at.x - frame.x ) * frame.scale );
		y = frame.top + frame.height * 0.5f - static_cast < float > ( ( at.y - frame.y ) * frame.scale );

		return true;

	}

	stock::matrix4 matrix;
	stock::vector3 near = stock::relative ( at, sight.eye );

	stock::bytes_copy ( &matrix, sight.matrix, sizeof ( matrix ) );

	stock::vector4 seen = matrix * stock::vector4 { near.x, near.y, near.z, 1.0f };

	if ( seen.w <= 0.0f || seen.z < 0.0f || seen.z > seen.w )
		return false;

	x = frame.left + frame.width * ( 0.5f + 0.5f * seen.x / seen.w );
	y = frame.top + frame.height * ( 0.5f - 0.5f * seen.y / seen.w );

	return true;

}

void play::sketch_looks_draw ( const sketches_state& state, const sketch_sight& sight, graphics::canvas& paint ) {

	const sketches_state& from = sketches_source ( state );
	stock::list < sketch_seen > seen;
	stock::list < sketch_spot > spots;
	float color [ 4 ];

	sketches_shown ( from, seen );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const sketch_seen& one : seen ) {

			bool noted = one.mark->kind == lathe::sketch_kind::WORDS || one.mark->kind == lathe::sketch_kind::GRAPH;

			if ( noted != ( pass == 1 ) || !sketch_looks_takes ( sight.part, *one.mark ) || ( !noted && !sight.flat ) )
				continue;

			sketch_looks_color ( from, *one.mark, color );

			if ( !noted )
				sketch_looks_flat ( sight, *one.mark, color, paint );
			else if ( one.mark->kind == lathe::sketch_kind::WORDS )
				sketch_looks_words ( sight, one, color, spots, paint );
			else
				sketch_looks_graph ( from, sight, one, color, spots, paint );

		}

	}

}

void play::sketch_looks_flat ( const sketch_sight& sight, const sketch_mark& mark, const float* color, graphics::canvas& paint ) {

	stock::list < stock::vector3d > outline;
	float width = SKETCH_LOOKS_LINE * sight.scale;

	sketch_looks_outline ( mark, true, sight.eye, outline );

	for ( int32_t i = 0; i + 1 < outline.count ( ); i += 2 ) {

		stock::vector2 a;
		stock::vector2 b;

		sketch_looks_place ( sight, outline [ i ], a.x, a.y );
		sketch_looks_place ( sight, outline [ i + 1 ], b.x, b.y );
		graphics::canvas_line ( paint, a.x, a.y, b.x, b.y, width, color );

		stock::vector2 along = b - a;
		float reach = stock::length ( along );

		if ( mark.kind != lathe::sketch_kind::ARROW || reach <= 0.0f )
			continue;

		stock::vector2 back = along * ( stock::min ( SKETCH_LOOKS_HEAD * sight.scale, reach * SKETCH_LOOKS_HEAD_MOST ) / reach );

		graphics::canvas_line ( paint, b.x, b.y, b.x - back.x - back.y * 0.5f, b.y - back.y + back.x * 0.5f, width, color );
		graphics::canvas_line ( paint, b.x, b.y, b.x - back.x + back.y * 0.5f, b.y - back.y - back.x * 0.5f, width, color );

	}

}

float play::sketch_looks_top ( stock::list < sketch_spot >& spots, float x, float y, float height, float gap ) {

	for ( sketch_spot& spot : spots ) {

		if ( stock::abs ( spot.x - x ) > 1.0f || stock::abs ( spot.y - y ) > 1.0f )
			continue;

		spot.top -= height + gap;

		return spot.top;

	}

	spots.push ( { x, y, y - height } );

	return y - height;

}

float play::sketch_looks_letters ( const sketch_sight& sight, const char* words, int32_t count, float size, float x, float y, const float* color, graphics::canvas* paint, float& height ) {

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( *sight.font, words, count, style, laid );
	height = laid.height;

	if ( paint )
		graphics::canvas_text ( *paint, *sight.font, sight.face, size, laid, stock::round ( x ), stock::round ( y ), color );

	return laid.width;

}

void play::sketch_looks_words ( const sketch_sight& sight, const sketch_seen& one, const float* color, stock::list < sketch_spot >& spots, graphics::canvas& paint ) {

	const float plate [ 4 ] = { 0.05f, 0.05f, 0.06f, 0.72f };
	const char* words = one.sheet->letters.data ( ) + one.mark->first;
	float size = SKETCH_LOOKS_TEXT * sight.scale;
	float edge = SKETCH_LOOKS_EDGE * sight.scale;
	float x = 0.0f;
	float y = 0.0f;
	float height = 0.0f;

	if ( !sight.font || one.mark->count <= 0 || !sketch_looks_place ( sight, one.mark->from, x, y ) )
		return;

	float width = sketch_looks_letters ( sight, words, one.mark->count, size, 0.0f, 0.0f, color, nullptr, height ) + edge * 2.0f;

	height += edge;

	float left = stock::round ( x - width * 0.5f );
	float top = stock::round ( sketch_looks_top ( spots, x, y - SKETCH_LOOKS_LIFT * sight.scale, height, SKETCH_LOOKS_GAP * sight.scale ) );

	graphics::canvas_rounded ( paint, left, top, width, height, SKETCH_LOOKS_ROUND * sight.scale, plate );
	sketch_looks_letters ( sight, words, one.mark->count, size, left + edge, top + edge * 0.5f, color, &paint, height );

}

void play::sketch_looks_graph ( const sketches_state& state, const sketch_sight& sight, const sketch_seen& one, const float* color, stock::list < sketch_spot >& spots, graphics::canvas& paint ) {

	const float plate [ 4 ] = { 0.05f, 0.05f, 0.06f, 0.78f };
	const float rule [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.16f };
	const float dim [ 4 ] = { 0.72f, 0.73f, 0.76f, 1.0f };
	const float* values = one.sheet->numbers.data ( ) + one.mark->first;
	int32_t count = one.mark->count;
	float edge = SKETCH_LOOKS_EDGE * sight.scale;
	float x = 0.0f;
	float y = 0.0f;
	float line = 0.0f;
	float least = one.mark->least;
	float most = one.mark->most;

	if ( !sight.font || count <= 0 || !sketch_looks_place ( sight, one.mark->from, x, y ) )
		return;

	if ( least >= most ) {

		least = stock::float_most;
		most = -stock::float_most;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( !stock::is_finite ( values [ i ] ) )
				continue;

			least = stock::min ( least, values [ i ] );
			most = stock::max ( most, values [ i ] );

		}

		if ( least >= most ) {

			float middle = least == most ? least : 0.0f;

			least = middle - 0.5f;
			most = middle + 0.5f;

		}

	}

	stock::writer high;
	stock::writer low;
	stock::writer last;
	const stock::text& name = state.names [ one.mark->name ].name;
	float size = SKETCH_LOOKS_SMALL * sight.scale;

	int32_t decimals = most - least >= 100.0f ? 0 : most - least >= 1.0f ? 2 : 4;

	high.fixed ( most, decimals );
	low.fixed ( least, decimals );
	last.fixed ( values [ count - 1 ], decimals );

	float right = stock::max ( sketch_looks_letters ( sight, high.get ( ), high.size ( ), size, 0.0f, 0.0f, dim, nullptr, line ), sketch_looks_letters ( sight, low.get ( ), low.size ( ), size, 0.0f, 0.0f, dim, nullptr, line ) );
	float said = sketch_looks_letters ( sight, last.get ( ), last.size ( ), size, 0.0f, 0.0f, dim, nullptr, line );
	float named = sketch_looks_letters ( sight, name.get ( ), name.size ( ), size, 0.0f, 0.0f, color, nullptr, line );
	float wide = SKETCH_LOOKS_WIDE * sight.scale;
	float tall = SKETCH_LOOKS_TALL * sight.scale;
	float width = stock::max ( wide + edge + right, named + edge * 2.0f + said ) + edge * 2.0f;
	float height = line + tall + edge * 3.0f;
	float left = stock::round ( x - width * 0.5f );
	float top = stock::round ( sketch_looks_top ( spots, x, y - SKETCH_LOOKS_LIFT * sight.scale, height, SKETCH_LOOKS_GAP * sight.scale ) );
	float bottom = top + height - edge;
	float share = tall / ( most - least );

	wide = width - edge * 3.0f - right;
	graphics::canvas_rounded ( paint, left, top, width, height, SKETCH_LOOKS_ROUND * sight.scale, plate );
	sketch_looks_letters ( sight, name.get ( ), name.size ( ), size, left + edge, top + edge, color, &paint, line );
	sketch_looks_letters ( sight, last.get ( ), last.size ( ), size, left + width - edge - said, top + edge, color, &paint, line );
	sketch_looks_letters ( sight, high.get ( ), high.size ( ), size, left + edge * 2.0f + wide, bottom - tall, dim, &paint, line );
	sketch_looks_letters ( sight, low.get ( ), low.size ( ), size, left + edge * 2.0f + wide, bottom - line, dim, &paint, line );

	const float levels [ 3 ] = { least, most, 0.0f };

	for ( float level : levels )
		if ( level >= least && level <= most )
			graphics::canvas_line ( paint, left + edge, bottom - ( level - least ) * share, left + edge + wide, bottom - ( level - least ) * share, 1.0f, rule );

	for ( int32_t i = 1; i < count; i++ ) {

		if ( !stock::is_finite ( values [ i - 1 ] ) || !stock::is_finite ( values [ i ] ) )
			continue;

		float ends [ 4 ];

		for ( int32_t e = 0; e < 2; e++ ) {

			ends [ e * 2 ] = left + edge + wide * static_cast < float > ( i - 1 + e ) / static_cast < float > ( count - 1 );
			ends [ e * 2 + 1 ] = bottom - ( stock::clamp ( values [ i - 1 + e ], least, most ) - least ) * share;

		}

		graphics::canvas_line ( paint, ends [ 0 ], ends [ 1 ], ends [ 2 ], ends [ 3 ], SKETCH_LOOKS_LINE * sight.scale, color );

	}

}

void play::sketch_looks_show ( const sketches_state& state, world::world& in, const fonts::face* font, uint32_t face, float width, float height, graphics::canvas& paint ) {

	if ( sketches_source ( state ).pages.empty ( ) )
		return;

	drawing_seat seats [ DRAWING_EYES_MOST ];
	sketch_sight sight;
	int32_t solid = drawing_seats ( in, in.types.camera_3d, seats );

	sight.font = font;
	sight.face = face;
	sight.scale = stock::max ( height / SKETCH_LOOKS_SCREEN, 1.0f );
	sight.flat = false;
	sight.part = sketch_looks_part ( in, false );

	for ( int32_t i = 0; i < solid; i++ ) {

		drawing_eye eye;
		drawing_box box;

		if ( seats [ i ].whole )
			drawing_find_eye ( in, eye );
		else
			drawing_eye_read ( in, seats [ i ], eye );

		if ( !drawing_part ( { eye.part [ 0 ], eye.part [ 1 ], eye.part [ 2 ], eye.part [ 3 ] }, width, height, box ) )
			continue;

		sight.eye = eye.place;
		sight.frame.left = box.left;
		sight.frame.top = box.top;
		sight.frame.width = box.width;
		sight.frame.height = box.height;
		drawing_eye_matrix ( eye, box.width / box.height, sight.matrix );
		graphics::canvas_clip_push ( paint, box.left, box.top, box.width, box.height );
		sketch_looks_draw ( state, sight, paint );
		graphics::canvas_clip_pop ( paint );

	}

	int32_t flat = drawing_seats ( in, in.types.camera_2d, seats );

	if ( flat == 0 && solid > 0 )
		return;

	sight.flat = true;
	sight.part = sketch_looks_part ( in, true );

	if ( flat == 0 || seats [ 0 ].whole ) {

		sight.frame = drawing_frame_of ( drawing_find_camera ( in, width, height ), width, height );
		sketch_looks_draw ( state, sight, paint );

	}

	for ( int32_t i = flat > 0 && seats [ 0 ].whole ? 1 : 0; i < flat; i++ ) {

		lathe::camera_2d lens;
		drawing_box box;

		if ( !world::cells_read ( in, seats [ i ].one, in.types.camera_2d, lens ) || !drawing_part ( lens.view, width, height, box ) )
			continue;

		sight.frame = drawing_frame_of ( drawing_camera_read ( in, seats [ i ].one, box.width, box.height ), box.width, box.height );
		sight.frame.left = box.left;
		sight.frame.top = box.top;
		graphics::canvas_clip_push ( paint, box.left, box.top, box.width, box.height );
		sketch_looks_draw ( state, sight, paint );
		graphics::canvas_clip_pop ( paint );

	}

}