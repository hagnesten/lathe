#include "workshop/handling/handling.h"
#include "gpu/formats/formats.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

bool workshop::handling_screen ( const handle_view& view, const double* at, float& sx, float& sy ) {

	const float point [ 4 ] = { static_cast < float > ( at [ 0 ] - view.eye [ 0 ] ), static_cast < float > ( at [ 1 ] - view.eye [ 1 ] ), static_cast < float > ( at [ 2 ] - view.eye [ 2 ] ), 1.0f };
	float clip [ 4 ] = { };

	for ( int32_t row = 0; row < 4; row++ )
		for ( int32_t column = 0; column < 4; column++ )
			clip [ row ] += view.view_projection [ column * 4 + row ] * point [ column ];

	if ( clip [ 3 ] <= HANDLING_FLAT )
		return false;

	sx = view.x + ( clip [ 0 ] / clip [ 3 ] * 0.5f + 0.5f ) * view.width;
	sy = view.y + ( 0.5f - clip [ 1 ] / clip [ 3 ] * 0.5f ) * view.height;

	return true;

}

float workshop::handling_arm ( const handle_view& view, const double* at ) {

	stock::vector3 offset = { static_cast < float > ( at [ 0 ] - view.eye [ 0 ] ), static_cast < float > ( at [ 1 ] - view.eye [ 1 ] ), static_cast < float > ( at [ 2 ] - view.eye [ 2 ] ) };
	float depth = stock::max ( stock::dot ( offset, view.forward ), HANDLING_NEAREST );

	return HANDLING_ARM * 2.0f * view.spread * depth / stock::max ( view.height, 1.0f );

}

void workshop::handling_ray ( const handle_view& view, float px, float py, double* from, stock::vector3& toward ) {

	float across = view.width > 0.0f ? ( px - view.x ) / view.width * 2.0f - 1.0f : 0.0f;
	float up = view.height > 0.0f ? 1.0f - ( py - view.y ) / view.height * 2.0f : 0.0f;
	float wide = view.spread * ( view.height > 0.0f ? view.width / view.height : 1.0f );

	for ( int32_t i = 0; i < 3; i++ )
		from [ i ] = view.eye [ i ];

	toward = stock::normalize ( view.forward + view.right * ( across * wide ) + view.above * ( up * view.spread ) );

}

float workshop::handling_segment ( float px, float py, float ax, float ay, float bx, float by ) {

	float dx = bx - ax;
	float dy = by - ay;
	float span = dx * dx + dy * dy;
	float along = span > 0.0f ? stock::clamp ( ( ( px - ax ) * dx + ( py - ay ) * dy ) / span, 0.0f, 1.0f ) : 0.0f;
	float ex = ax + dx * along - px;
	float ey = ay + dy * along - py;

	return stock::sqrt ( ex * ex + ey * ey );

}

stock::vector3 workshop::handling_axis ( int32_t index, const stock::quaternion& turn ) {

	const stock::vector3 axes [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

	return stock::rotate ( turn, axes [ ( ( index % 3 ) + 3 ) % 3 ] );

}

int32_t workshop::handling_index ( handle_part part ) {

	part = handling_line ( part );

	if ( part == handle_part::X || part == handle_part::YZ )
		return 0;

	if ( part == handle_part::Y || part == handle_part::ZX )
		return 1;

	if ( part == handle_part::Z || part == handle_part::XY )
		return 2;

	return -1;

}

stock::quaternion workshop::handling_frame ( handle_tool tool, bool own, const stock::quaternion& ground, const world::placed_transform& placed ) {

	return own || tool == handle_tool::SIZE || tool == handle_tool::SIDES ? placed.rotation : ground;

}

bool workshop::handling_along ( handle_part part, int32_t axis ) {

	part = handling_line ( part );

	if ( part == handle_part::ALL )
		return true;

	bool single = part == handle_part::X || part == handle_part::Y || part == handle_part::Z;

	return part != handle_part::NONE && ( handling_index ( part ) == axis ) == single;

}

workshop::handle_part workshop::handling_line ( handle_part part ) {

	if ( part == handle_part::X_BACK )
		return handle_part::X;

	if ( part == handle_part::Y_BACK )
		return handle_part::Y;

	return part == handle_part::Z_BACK ? handle_part::Z : part;

}

void workshop::handling_face ( const world::placed_transform& placed, const handle_box& box, handle_part part, double* out ) {

	const double center [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	stock::vector3 middle = ( box.low + box.high ) * 0.5f;
	stock::vector3 far = handling_line ( part ) == part ? box.high : box.low;
	int32_t index = handling_index ( part );
	stock::vector3 local = { index == 0 ? far.x : middle.x, index == 1 ? far.y : middle.y, index == 2 ? far.z : middle.z };

	handling_offset ( center, stock::rotate ( placed.rotation, { local.x * placed.scale.x, local.y * placed.scale.y, local.z * placed.scale.z } ), 1.0f, out );

}

workshop::handle_part workshop::handling_sides_hit ( const handle_view& view, const world::placed_transform& placed, const handle_box& box, float px, float py ) {

	const handle_part parts [ 6 ] = { handle_part::X, handle_part::Y, handle_part::Z, handle_part::X_BACK, handle_part::Y_BACK, handle_part::Z_BACK };
	handle_part best = handle_part::NONE;
	float nearest = HANDLING_REACH + 2.0f;

	for ( handle_part part : parts ) {

		double at [ 3 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		handling_face ( placed, box, part, at );

		if ( !handling_screen ( view, at, sx, sy ) )
			continue;

		float gap = stock::max ( stock::abs ( sx - px ), stock::abs ( sy - py ) );

		if ( gap < nearest ) {

			nearest = gap;
			best = part;

		}

	}

	return best;

}

bool workshop::handling_sides_faces ( const handle_view& view, const world::placed_transform& placed, const handle_box& box, handle_part part, handle_part across ) {

	double at [ 3 ] = { };
	double other [ 3 ] = { };
	double facing = 0.0;

	handling_face ( placed, box, part, at );
	handling_face ( placed, box, across, other );

	for ( int32_t a = 0; a < 3; a++ )
		facing += ( at [ a ] - other [ a ] ) * ( view.eye [ a ] - at [ a ] );

	return facing > 0.0;

}

float workshop::handling_sides_knob ( const handle_view& view, const world::placed_transform& placed, const handle_box& box ) {

	const handle_part parts [ 3 ] [ 2 ] = { { handle_part::X, handle_part::X_BACK }, { handle_part::Y, handle_part::Y_BACK }, { handle_part::Z, handle_part::Z_BACK } };
	float longest = 0.0f;

	for ( int32_t a = 0; a < 3; a++ ) {

		double at [ 2 ] [ 3 ] = { };
		float sx [ 2 ] = { };
		float sy [ 2 ] = { };

		handling_face ( placed, box, parts [ a ] [ 0 ], at [ 0 ] );
		handling_face ( placed, box, parts [ a ] [ 1 ], at [ 1 ] );

		if ( !handling_screen ( view, at [ 0 ], sx [ 0 ], sy [ 0 ] ) || !handling_screen ( view, at [ 1 ], sx [ 1 ], sy [ 1 ] ) )
			return HANDLING_SIDE_KNOB;

		longest = stock::max ( longest, stock::sqrt ( ( sx [ 1 ] - sx [ 0 ] ) * ( sx [ 1 ] - sx [ 0 ] ) + ( sy [ 1 ] - sy [ 0 ] ) * ( sy [ 1 ] - sy [ 0 ] ) ) );

	}

	return stock::clamp ( longest * HANDLING_SIDE_PART, HANDLING_SIDE_LEAST, HANDLING_SIDE_KNOB );

}

void workshop::handling_sides_draw ( const handle_view& view, const world::placed_transform& placed, const handle_box& box, handle_part hot, stock::list < graphics::mesh_item >& items ) {

	const handle_part parts [ 6 ] = { handle_part::X, handle_part::Y, handle_part::Z, handle_part::X_BACK, handle_part::Y_BACK, handle_part::Z_BACK };
	float knob = handling_sides_knob ( view, placed, box ) / HANDLING_ARM;

	for ( int32_t i = 0; i < 6; i++ ) {

		handle_part part = parts [ i ];
		bool shown = part == hot || handling_sides_faces ( view, placed, box, part, parts [ ( i + 3 ) % 6 ] );
		double at [ 3 ] = { };
		float color [ 4 ] = { };

		handling_face ( placed, box, part, at );
		handling_color ( part, hot, shown ? 1.0f : HANDLING_SIDE_BEHIND, color );
		handling_block ( view.eye, at, placed.rotation, handling_arm ( view, at ) * knob, color, graphics::solid::CUBE, items );

	}

}

stock::vector3 workshop::handling_held ( handle_part part, const stock::quaternion& frame, stock::vector3 shift ) {

	stock::vector3 made;

	for ( int32_t a = 0; a < 3; a++ )
		if ( handling_along ( part, a ) )
			made = made + handling_axis ( a, frame ) * stock::dot ( shift, handling_axis ( a, frame ) );

	return made;

}

void workshop::handling_offset ( const double* center, stock::vector3 way, float amount, double* out ) {

	out [ 0 ] = center [ 0 ] + static_cast < double > ( way.x * amount );
	out [ 1 ] = center [ 1 ] + static_cast < double > ( way.y * amount );
	out [ 2 ] = center [ 2 ] + static_cast < double > ( way.z * amount );

}

float workshop::handling_side ( const handle_view& view, const double* center, stock::vector3 axis ) {

	stock::vector3 toward = { static_cast < float > ( view.eye [ 0 ] - center [ 0 ] ), static_cast < float > ( view.eye [ 1 ] - center [ 1 ] ), static_cast < float > ( view.eye [ 2 ] - center [ 2 ] ) };

	return stock::dot ( axis, toward ) >= 0.0f ? 1.0f : -1.0f;

}

workshop::handle_part workshop::handling_hit ( const handle_view& view, handle_tool tool, bool own, const stock::quaternion& ground, const world::placed_transform& placed, float px, float py ) {

	double center [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	float arm = handling_arm ( view, center );
	stock::quaternion turn = handling_frame ( tool, own, ground, placed );
	handle_part best = handle_part::NONE;
	float nearest = HANDLING_REACH;
	float cx = 0.0f;
	float cy = 0.0f;

	if ( !handling_screen ( view, center, cx, cy ) )
		return handle_part::NONE;

	if ( tool != handle_tool::TURN && stock::abs ( px - cx ) <= HANDLING_REACH && stock::abs ( py - cy ) <= HANDLING_REACH )
		return handle_part::ALL;

	for ( int32_t a = 0; a < 3; a++ ) {

		handle_part part = static_cast < handle_part > ( static_cast < int32_t > ( handle_part::X ) + a );

		if ( tool == handle_tool::TURN ) {

			stock::list < float > points;

			handling_ring ( view, turn, center, a, arm, nullptr, nullptr, &points );

			for ( int32_t i = 0; i + 3 < points.count ( ); i += 4 ) {

				float gap = handling_segment ( px, py, points [ i ], points [ i + 1 ], points [ i + 2 ], points [ i + 3 ] );

				if ( gap < nearest ) {

					nearest = gap;
					best = part;

				}

			}

			continue;

		}

		stock::vector3 axis = handling_axis ( a, turn );
		double start [ 3 ] = { };
		double end [ 3 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;
		float ex = 0.0f;
		float ey = 0.0f;

		handling_offset ( center, axis, arm * HANDLING_GAP, start );
		handling_offset ( center, axis, arm * ( tool == handle_tool::MOVE ? 1.0f + HANDLING_TIP : 1.0f + HANDLING_KNOB * 0.5f ), end );

		if ( !handling_screen ( view, start, sx, sy ) || !handling_screen ( view, end, ex, ey ) )
			continue;

		float gap = handling_segment ( px, py, sx, sy, ex, ey );

		if ( gap < nearest ) {

			nearest = gap;
			best = part;

		}

	}

	if ( best != handle_part::NONE || tool != handle_tool::MOVE )
		return best;

	const float steps [ 4 ] [ 2 ] = { { HANDLING_SQUARE_AT, HANDLING_SQUARE_AT }, { HANDLING_SQUARE_AT + HANDLING_SQUARE, HANDLING_SQUARE_AT }, { HANDLING_SQUARE_AT + HANDLING_SQUARE, HANDLING_SQUARE_AT + HANDLING_SQUARE }, { HANDLING_SQUARE_AT, HANDLING_SQUARE_AT + HANDLING_SQUARE } };

	for ( int32_t n = 0; n < 3; n++ ) {

		stock::vector3 one = handling_axis ( n + 1, turn );
		stock::vector3 two = handling_axis ( n + 2, turn );
		float xs [ 4 ] = { };
		float ys [ 4 ] = { };
		bool seen = true;

		one = one * handling_side ( view, center, one );
		two = two * handling_side ( view, center, two );

		for ( int32_t c = 0; c < 4; c++ ) {

			double corner [ 3 ] = { };

			handling_offset ( center, one * steps [ c ] [ 0 ] + two * steps [ c ] [ 1 ], arm, corner );
			seen = seen && handling_screen ( view, corner, xs [ c ], ys [ c ] );

		}

		if ( seen && handling_inside ( xs, ys, px, py ) )
			return static_cast < handle_part > ( static_cast < int32_t > ( handle_part::YZ ) + n );

	}

	return handle_part::NONE;

}

bool workshop::handling_inside ( const float* xs, const float* ys, float px, float py ) {

	int32_t ahead = 0;
	int32_t behind = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t j = ( i + 1 ) % 4;
		float turn = ( xs [ j ] - xs [ i ] ) * ( py - ys [ i ] ) - ( ys [ j ] - ys [ i ] ) * ( px - xs [ i ] );

		if ( turn > 0.0f )
			ahead++;
		else if ( turn < 0.0f )
			behind++;

	}

	return ahead + behind > 0 && ( ahead == 0 || behind == 0 );

}

bool workshop::handling_point ( const handle_view& view, handle_part part, const stock::quaternion& frame, const double* center, float px, float py, double* out ) {

	double from [ 3 ] = { };
	stock::vector3 toward;

	handling_ray ( view, px, py, from, toward );

	stock::vector3 reach = { static_cast < float > ( center [ 0 ] - from [ 0 ] ), static_cast < float > ( center [ 1 ] - from [ 1 ] ), static_cast < float > ( center [ 2 ] - from [ 2 ] ) };
	int32_t index = handling_index ( part );

	if ( part == handle_part::X || part == handle_part::Y || part == handle_part::Z ) {

		stock::vector3 axis = handling_axis ( index, frame );
		float both = stock::dot ( axis, toward );
		float flat = 1.0f - both * both;

		if ( flat < 1.0e-4f )
			return false;

		float along = ( both * stock::dot ( toward, reach ) - stock::dot ( axis, reach ) ) / flat;

		handling_offset ( center, axis, along, out );

		return true;

	}

	stock::vector3 normal = part == handle_part::ALL ? view.forward : handling_axis ( index, frame );
	float facing = stock::dot ( normal, toward );

	if ( stock::abs ( facing ) < 1.0e-4f )
		return false;

	float distance = stock::dot ( normal, reach ) / facing;

	if ( distance <= 0.0f )
		return false;

	handling_offset ( from, toward, distance, out );

	return true;

}

float workshop::handling_angle ( const handle_view& view, const double* center, float px, float py ) {

	float cx = 0.0f;
	float cy = 0.0f;

	if ( !handling_screen ( view, center, cx, cy ) )
		return 0.0f;

	return stock::atan2 ( py - cy, px - cx );

}

void workshop::handling_color ( handle_part part, handle_part hot, float alpha, float* out ) {

	const float tones [ 4 ] [ 3 ] = { { 0.88f, 0.3f, 0.27f }, { 0.47f, 0.78f, 0.26f }, { 0.27f, 0.52f, 0.95f }, { 0.86f, 0.87f, 0.9f } };
	const float lit [ 3 ] = { 1.0f, 0.8f, 0.22f };
	int32_t index = handling_index ( part );
	const float* tone = part == hot ? lit : tones [ index < 0 ? 3 : index ];

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = tone [ i ];

	out [ 3 ] = alpha;

}

void workshop::handling_draw ( const handle_view& view, handle_tool tool, bool own, const stock::quaternion& ground, const world::placed_transform& placed, handle_part hot, stock::list < graphics::mesh_item >& items, stock::list < graphics::mesh_line >& lines ) {

	double center [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	float arm = handling_arm ( view, center );
	stock::quaternion turn = handling_frame ( tool, own, ground, placed );
	float color [ 4 ] = { };

	if ( tool == handle_tool::TURN ) {

		handling_rim ( view, center, arm, lines );

		for ( int32_t a = 0; a < 3; a++ ) {

			handling_color ( static_cast < handle_part > ( static_cast < int32_t > ( handle_part::X ) + a ), hot, 1.0f, color );
			handling_ring ( view, turn, center, a, arm, color, &items, nullptr );

		}

		return;

	}

	for ( int32_t a = 0; a < 3; a++ ) {

		stock::vector3 axis = handling_axis ( a, turn );
		double end [ 3 ] = { };

		handling_color ( static_cast < handle_part > ( static_cast < int32_t > ( handle_part::X ) + a ), hot, 1.0f, color );
		handling_offset ( center, axis, arm, end );
		handling_rod ( view.eye, center, end, arm * HANDLING_ROD, color, graphics::solid::CYLINDER, items );

		if ( tool == handle_tool::MOVE ) {

			double tip [ 3 ] = { };

			handling_offset ( center, axis, arm * ( 1.0f + HANDLING_TIP ), tip );
			handling_rod ( view.eye, end, tip, arm * HANDLING_TIP_WIDTH, color, graphics::solid::CONE, items );

		} else {

			handling_block ( view.eye, end, turn, arm * HANDLING_KNOB, color, graphics::solid::CUBE, items );

		}

	}

	handling_color ( handle_part::ALL, hot, 1.0f, color );
	handling_block ( view.eye, center, turn, arm * ( tool == handle_tool::SIZE ? HANDLING_KNOB * 1.25f : HANDLING_MIDDLE ), color, graphics::solid::CUBE, items );

	if ( tool != handle_tool::MOVE )
		return;

	for ( int32_t n = 0; n < 3; n++ ) {

		handle_part part = static_cast < handle_part > ( static_cast < int32_t > ( handle_part::YZ ) + n );
		stock::vector3 one = handling_axis ( n + 1, turn );
		stock::vector3 two = handling_axis ( n + 2, turn );
		double middle [ 3 ] = { };

		one = one * handling_side ( view, center, one );
		two = two * handling_side ( view, center, two );
		handling_color ( part, hot, part == hot ? 0.8f : 0.45f, color );
		handling_offset ( center, one + two, arm * ( HANDLING_SQUARE_AT + HANDLING_SQUARE * 0.5f ), middle );
		handling_block ( view.eye, middle, stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, handling_axis ( n, turn ) ), arm * HANDLING_SQUARE, color, graphics::solid::PLANE, items );

	}

}

void workshop::handling_rod ( const double* eye, const double* from, const double* to, float width, const float* color, graphics::solid shape, stock::list < graphics::mesh_item >& out ) {

	stock::vector3 way = { static_cast < float > ( to [ 0 ] - from [ 0 ] ), static_cast < float > ( to [ 1 ] - from [ 1 ] ), static_cast < float > ( to [ 2 ] - from [ 2 ] ) };
	float length = stock::length ( way );

	if ( length <= HANDLING_FLAT )
		return;

	stock::transform shaped;
	graphics::mesh_item made;

	shaped.position = { static_cast < float > ( ( from [ 0 ] + to [ 0 ] ) * 0.5 - eye [ 0 ] ), static_cast < float > ( ( from [ 1 ] + to [ 1 ] ) * 0.5 - eye [ 1 ] ), static_cast < float > ( ( from [ 2 ] + to [ 2 ] ) * 0.5 - eye [ 2 ] ) };
	shaped.rotation = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, way / length );
	shaped.scale = { width, length, width };

	stock::matrix4 model = stock::transform_matrix ( shaped );

	stock::bytes_copy ( made.model, &model, 64 );
	gpu::format_srgb_light ( color, made.color );
	made.shape = shape;
	out.push ( made );

}

void workshop::handling_block ( const double* eye, const double* at, const stock::quaternion& turn, float size, const float* color, graphics::solid shape, stock::list < graphics::mesh_item >& out ) {

	stock::transform shaped;
	graphics::mesh_item made;

	shaped.position = { static_cast < float > ( at [ 0 ] - eye [ 0 ] ), static_cast < float > ( at [ 1 ] - eye [ 1 ] ), static_cast < float > ( at [ 2 ] - eye [ 2 ] ) };
	shaped.rotation = turn;
	shaped.scale = { size, size, size };

	stock::matrix4 model = stock::transform_matrix ( shaped );

	stock::bytes_copy ( made.model, &model, 64 );
	gpu::format_srgb_light ( color, made.color );
	made.shape = shape;
	out.push ( made );

}

void workshop::handling_ring ( const handle_view& view, const stock::quaternion& frame, const double* center, int32_t index, float arm, const float* color, stock::list < graphics::mesh_item >* items, stock::list < float >* screen ) {

	stock::vector3 one = handling_axis ( index + 1, frame );
	stock::vector3 two = handling_axis ( index + 2, frame );
	stock::vector3 toward = stock::normalize ( stock::vector3 { static_cast < float > ( view.eye [ 0 ] - center [ 0 ] ), static_cast < float > ( view.eye [ 1 ] - center [ 1 ] ), static_cast < float > ( view.eye [ 2 ] - center [ 2 ] ) } );
	stock::vector3 last;
	double before [ 3 ] = { };

	for ( int32_t s = 0; s <= HANDLING_RING_STEPS; s++ ) {

		float angle = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( HANDLING_RING_STEPS );
		stock::vector3 round = one * stock::cos ( angle ) + two * stock::sin ( angle );
		double point [ 3 ] = { };

		handling_offset ( center, round, arm, point );

		if ( s > 0 && stock::dot ( stock::normalize ( round + last ), toward ) >= -0.05f ) {

			if ( items && color )
				handling_rod ( view.eye, before, point, arm * HANDLING_ROD, color, graphics::solid::CYLINDER, *items );

			float ax = 0.0f;
			float ay = 0.0f;
			float bx = 0.0f;
			float by = 0.0f;

			if ( screen && handling_screen ( view, before, ax, ay ) && handling_screen ( view, point, bx, by ) ) {

				screen->push ( ax );
				screen->push ( ay );
				screen->push ( bx );
				screen->push ( by );

			}

		}

		for ( int32_t i = 0; i < 3; i++ )
			before [ i ] = point [ i ];

		last = round;

	}

}

void workshop::handling_rim ( const handle_view& view, const double* center, float arm, stock::list < graphics::mesh_line >& lines ) {

	const float rim [ 4 ] = { 0.62f, 0.64f, 0.68f, 0.6f };
	double before [ 3 ] = { };

	for ( int32_t s = 0; s <= HANDLING_RING_STEPS; s++ ) {

		float angle = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( HANDLING_RING_STEPS );
		double point [ 3 ] = { };

		handling_offset ( center, view.right * stock::cos ( angle ) + view.above * stock::sin ( angle ), arm, point );

		if ( s > 0 ) {

			graphics::mesh_line made;

			for ( int32_t i = 0; i < 3; i++ ) {

				made.from [ i ] = static_cast < float > ( before [ i ] - view.eye [ i ] );
				made.to [ i ] = static_cast < float > ( point [ i ] - view.eye [ i ] );

			}

			stock::bytes_copy ( made.color, rim, 16 );
			lines.push ( made );

		}

		for ( int32_t i = 0; i < 3; i++ )
			before [ i ] = point [ i ];

	}

}