#include "play/shadowing/shadowing.h"
#include "play/outlining/outlining.h"
#include "play/tiling/tiling.h"
#include "play/drawing/drawing.h"
#include "play/bodies/bodies.h"
#include "world/queries/queries.h"
#include "world/types/types.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void play::shadowing_edges ( world::world& in, stock::list < shadow_edge >& out ) {

	out.clear ( );

	int32_t caster = 0;
	stock::list < tiling_rect > rects;
	const int32_t kinds [ 2 ] = { in.types.tile_map_2d, in.types.collider_2d };

	for ( int32_t k = 0; k < 2; k++ ) {

		if ( kinds [ k ] < 0 )
			continue;

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, kinds [ k ], world::query_access::READ );

		while ( world::query_next ( in, all, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count && out.count ( ) < SHADOWING_EDGES_MOST; r++ ) {

				world::entity one = chunk.ids [ r ];
				world::placed_transform placed = drawing_place ( in, one );

				if ( k == 0 ) {

					tiling_map map;

					if ( !tiling_read ( in, one, map ) || !map.solid )
						continue;

					tiling_solid_rects ( map, rects );

					for ( const tiling_rect& rect : rects ) {

						const double corners [ 4 ] [ 2 ] = { { 0.0, 0.0 }, { 1.0, 0.0 }, { 1.0, 1.0 }, { 0.0, 1.0 } };
						double xs [ 4 ] = { };
						double ys [ 4 ] = { };

						for ( int32_t c = 0; c < 4; c++ )
							tiling_cell_center ( map, placed, rect.x + corners [ c ] [ 0 ] * rect.width, rect.y + corners [ c ] [ 1 ] * rect.height, xs [ c ], ys [ c ] );

						shadowing_shape ( xs, ys, 4, caster++, out );

					}

					continue;

				}

				if ( outlining_used ( in, one ) ) {

					shadowing_outline ( in, one, placed, caster, out );

					continue;

				}

				physics::shape form;

				bodies_shape_2d ( world::world_read ( in, one, in.types.collider_2d ), placed.scale, form );

				if ( form.sensor )
					continue;

				double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
				double c = stock::cos ( turn );
				double s = stock::sin ( turn );
				double xs [ SHADOWING_ROUND_SIDES ] = { };
				double ys [ SHADOWING_ROUND_SIDES ] = { };
				int32_t sides = 4;

				if ( form.kind == physics::shape_kind::SPHERE ) {

					sides = SHADOWING_ROUND_SIDES;

					for ( int32_t i = 0; i < sides; i++ ) {

						double angle = 2.0 * stock::pi * static_cast < double > ( i ) / static_cast < double > ( sides );

						xs [ i ] = form.offset.position.x + form.radius * stock::cos ( angle );
						ys [ i ] = form.offset.position.y + form.radius * stock::sin ( angle );

					}

				} else {

					double half_x = form.kind == physics::shape_kind::CAPSULE ? form.radius : form.half.x;
					double half_y = form.kind == physics::shape_kind::CAPSULE ? form.half_height + form.radius : form.half.y;
					const double signs [ 4 ] [ 2 ] = { { -1.0, -1.0 }, { 1.0, -1.0 }, { 1.0, 1.0 }, { -1.0, 1.0 } };

					for ( int32_t i = 0; i < 4; i++ ) {

						xs [ i ] = form.offset.position.x + signs [ i ] [ 0 ] * half_x;
						ys [ i ] = form.offset.position.y + signs [ i ] [ 1 ] * half_y;

					}

				}

				for ( int32_t i = 0; i < sides; i++ ) {

					double lx = xs [ i ];
					double ly = ys [ i ];

					xs [ i ] = placed.position.x + lx * c - ly * s;
					ys [ i ] = placed.position.y + lx * s + ly * c;

				}

				shadowing_shape ( xs, ys, sides, caster++, out );

			}

		}

	}

}

void play::shadowing_outline ( const world::world& in, world::entity one, const world::placed_transform& placed, int32_t& caster, stock::list < shadow_edge >& out ) {

	const uint8_t* collider = world::world_read ( in, one, in.types.collider_2d );
	stock::list < stock::vector2 > points;
	stock::list < physics::outline_loop > loops;
	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	bool closed = true;

	if ( collider [ __builtin_offsetof ( lathe::collider_2d, sensor ) ] != 0 || !outlining_points ( in, one, placed.scale, points, closed ) )
		return;

	if ( closed )
		physics::outlines_split ( points, loops );

	for ( int32_t i = 0; !closed && i + 1 < points.count ( ); i++ ) {

		physics::outline_loop& made = loops.emplace ( );

		made.corners.push ( i );
		made.corners.push ( i + 1 );

	}

	for ( const physics::outline_loop& loop : loops ) {

		double xs [ LATHE_OUTLINE_POINTS ] = { };
		double ys [ LATHE_OUTLINE_POINTS ] = { };

		for ( int32_t i = 0; i < loop.corners.count ( ); i++ ) {

			stock::vector2 point = points [ loop.corners [ i ] ];

			xs [ i ] = placed.position.x + point.x * c - point.y * s;
			ys [ i ] = placed.position.y + point.x * s + point.y * c;

		}

		shadowing_shape ( xs, ys, loop.corners.count ( ), caster++, out );

	}

}

void play::shadowing_shape ( const double* xs, const double* ys, int32_t count, int32_t caster, stock::list < shadow_edge >& out ) {

	for ( int32_t i = 0; i < count; i++ ) {

		shadow_edge made;

		made.ax = xs [ i ];
		made.ay = ys [ i ];
		made.bx = xs [ ( i + 1 ) % count ];
		made.by = ys [ ( i + 1 ) % count ];
		made.caster = caster;
		out.push ( made );

	}

}

bool play::shadowing_holds ( const stock::list < shadow_edge >& edges, int32_t caster, double x, double y ) {

	int32_t sign = 0;
	bool any = false;

	for ( const shadow_edge& edge : edges ) {

		if ( edge.caster != caster )
			continue;

		double cross = ( edge.bx - edge.ax ) * ( y - edge.ay ) - ( edge.by - edge.ay ) * ( x - edge.ax );
		int32_t side = cross > 0.0 ? 1 : cross < 0.0 ? -1 : 0;

		any = true;

		if ( side == 0 )
			continue;

		if ( sign == 0 )
			sign = side;
		else if ( side != sign )
			return false;

	}

	return any;

}

double play::shadowing_reach ( double cx, double cy, double dx, double dy, const shadow_edge& edge ) {

	double ex = edge.bx - edge.ax;
	double ey = edge.by - edge.ay;
	double denominator = dx * ey - dy * ex;

	if ( stock::abs ( denominator ) < 1e-12 )
		return -1.0;

	double t = ( ( edge.ax - cx ) * ey - ( edge.ay - cy ) * ex ) / denominator;
	double u = ( ( edge.ax - cx ) * dy - ( edge.ay - cy ) * dx ) / denominator;

	if ( t < 0.0 || u < 0.0 || u > 1.0 )
		return -1.0;

	return t;

}

void play::shadowing_polygon ( double cx, double cy, double radius, const stock::list < shadow_edge >& edges, stock::list < double >& out ) {

	out.clear ( );

	double reach = radius * SHADOWING_MARGIN;
	stock::list < shadow_edge > near;
	stock::list < int32_t > skipped;
	stock::list < double > angles;
	const double xs [ 4 ] = { cx - reach, cx + reach, cx + reach, cx - reach };
	const double ys [ 4 ] = { cy - reach, cy - reach, cy + reach, cy + reach };

	shadowing_shape ( xs, ys, 4, -1, near );

	for ( const shadow_edge& edge : edges ) {

		if ( stock::max ( edge.ax, edge.bx ) < cx - reach || stock::min ( edge.ax, edge.bx ) > cx + reach || stock::max ( edge.ay, edge.by ) < cy - reach || stock::min ( edge.ay, edge.by ) > cy + reach )
			continue;

		if ( skipped.find ( edge.caster ) >= 0 )
			continue;

		if ( shadowing_holds ( edges, edge.caster, cx, cy ) ) {

			skipped.push ( edge.caster );

			continue;

		}

		near.push ( edge );

	}

	for ( const shadow_edge& edge : near ) {

		const double ends [ 2 ] [ 2 ] = { { edge.ax, edge.ay }, { edge.bx, edge.by } };

		for ( int32_t e = 0; e < 2; e++ ) {

			double angle = stock::atan2 ( ends [ e ] [ 1 ] - cy, ends [ e ] [ 0 ] - cx );

			angles.push ( angle - SHADOWING_NUDGE );
			angles.push ( angle );
			angles.push ( angle + SHADOWING_NUDGE );

		}

	}

	stock::sort_stable ( angles, [ ] ( double a, double b ) {

		return a < b;

	} );

	for ( double angle : angles ) {

		double dx = stock::cos ( angle );
		double dy = stock::sin ( angle );
		double best = reach * 2.0;

		for ( const shadow_edge& edge : near ) {

			double t = shadowing_reach ( cx, cy, dx, dy, edge );

			if ( t >= 0.0 && t < best )
				best = t;

		}

		double px = cx + dx * best;
		double py = cy + dy * best;
		int32_t count = out.count ( );

		if ( count >= 2 && stock::abs ( out [ count - 2 ] - px ) < 1e-9 && stock::abs ( out [ count - 1 ] - py ) < 1e-9 )
			continue;

		out.push ( px );
		out.push ( py );

	}

}