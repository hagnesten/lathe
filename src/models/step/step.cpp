#include "models/step/step.h"
#include "models/forms/sewing/sewing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* const models::step_bodies [ STEP_BODIES_COUNT ] = { "MANIFOLD_SOLID_BREP", "BREP_WITH_VOIDS", "FACETED_BREP", "SHELL_BASED_SURFACE_MODEL", "TESSELLATED_SOLID", "TESSELLATED_SHELL" };

bool models::step_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return step_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool models::step_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	step_scene in;
	stock::list < int32_t > tops;

	out = model ( );

	if ( !records_read ( bytes, size, in.file, why ) )
		return false;

	step_units ( in );
	step_looks ( in );
	step_hiding ( in );
	step_products ( in );

	for ( int32_t i = 0; i < in.file.parts.count ( ); i++ ) {

		if ( !records_is ( in.file, i, "SHAPE_DEFINITION_REPRESENTATION" ) )
			continue;

		int32_t shape = records_link_at ( in.file, i, 1 );

		if ( shape != RECORDS_NONE && step_product ( in, i ) != RECORDS_NONE && !in.used.has ( shape ) ) {

			in.used.set ( shape, true );
			tops.push ( shape );

		}

	}

	for ( int32_t shape : tops )
		if ( !step_place ( in, shape, stock::text ( ), -1, form_frame ( ), 0 ) ) {

			why = in.why;

			return false;

		}

	if ( in.faces == 0 && in.missed == 0 )
		for ( int32_t i = 0; i < in.file.parts.count ( ); i++ ) {

			for ( const char* kind : step_bodies )
				if ( records_is ( in.file, i, kind ) ) {

					form_piece piece;
					form_shape shape;

					piece.name = records_text ( in.file, records_value ( in.file, i, 0 ) );
					piece.shape = in.weave.shapes.count ( );
					step_reach ( in, i );

					if ( in.weave.pieces.count ( ) >= FORM_PIECES_MOST || !step_solid ( in, i, step_look ( in, i, FORM_NO_LOOK ), shape ) ) {

						why = stock::text ( "the file holds more than Lathe takes" );

						return false;

					}

					in.sheets += form_sheets ( shape, 0, 0 );
					in.weave.shapes.push ( stock::move ( shape ) );
					in.weave.pieces.push ( piece );

				}

		}

	if ( in.faces == 0 ) {

		why = step_said ( in );

		return false;

	}

	if ( in.weave.looks.empty ( ) ) {

		float gray [ 4 ] = { 0.6f, 0.6f, 0.6f, 1.0f };

		form_look ( in.weave, stock::text ( "Plain" ), gray );

	}

	if ( form_build ( in.weave, out, why ) ) {

		out.remark = form_told ( in.sheets, in.missed, 0 );

		return gather_finish ( out, why );

	}

	out = model ( );

	return false;

}

stock::text models::step_said ( const step_scene& in ) {

	if ( in.missed > 0 )
		return stock::writer ( ).add ( "none of its " ).number ( in.missed ).add ( in.missed == 1 ? " face could be built" : " faces could be built" ).take ( );

	return stock::text ( "it holds no solids or surfaces, only lines or notes" );

}

double models::step_size ( const step_scene& in, int32_t unit, int32_t depth ) {

	const record_file& file = in.file;
	int32_t plain = records_side ( file, unit, "SI_UNIT" );
	int32_t turned = records_side ( file, unit, "CONVERSION_BASED_UNIT" );

	if ( turned != RECORDS_NONE && depth < STEP_DEPTH_MOST ) {

		int32_t measure = records_link_at ( file, turned, 1 );

		return records_real_at ( file, measure, 0, 1.0 ) * step_size ( in, records_link_at ( file, measure, 1 ), depth + 1 );

	}

	if ( plain == RECORDS_NONE )
		return 1.0;

	const char* names [ 12 ] = { "MILLI", "CENTI", "DECI", "KILO", "MICRO", "NANO", "DECA", "HECTO", "MEGA", "GIGA", "PICO", "TERA" };
	double sizes [ 12 ] = { 0.001, 0.01, 0.1, 1000.0, 1.0e-6, 1.0e-9, 10.0, 100.0, 1.0e6, 1.0e9, 1.0e-12, 1.0e12 };
	int32_t count = 0;

	for ( int32_t at = file.parts [ plain ].values; at != RECORDS_NONE; at = file.values [ at ].next )
		count++;

	int32_t prefix = records_value ( file, plain, count > 2 ? count - 2 : 0 );

	for ( int32_t i = 0; i < 12; i++ )
		if ( records_chosen ( file, prefix, names [ i ] ) )
			return sizes [ i ];

	return 1.0;

}

void models::step_units ( step_scene& in ) {

	const record_file& file = in.file;
	bool length = false;
	bool angle = false;

	in.weave.unit = 0.001;

	for ( int32_t i = 0; i < file.parts.count ( ) && !( length && angle ); i++ ) {

		if ( !records_is ( file, i, "GLOBAL_UNIT_ASSIGNED_CONTEXT" ) )
			continue;

		for ( int32_t at = records_inside ( file, records_value ( file, i, 0 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			int32_t unit = records_link ( file, at );

			if ( !length && records_side ( file, unit, "LENGTH_UNIT" ) != RECORDS_NONE ) {

				double size = step_size ( in, unit, 0 );

				length = size > 1.0e-12 && size < 1.0e12;
				in.weave.unit = length ? size : 0.001;

			} else if ( !angle && records_side ( file, unit, "PLANE_ANGLE_UNIT" ) != RECORDS_NONE ) {

				double size = step_size ( in, unit, 0 );

				angle = size > 1.0e-6 && size < 100.0;
				in.degree = angle ? size : 1.0;

			}

		}

	}

}

bool models::step_named_color ( const stock::text& name, float* out ) {

	const char* names [ 8 ] = { "red", "green", "blue", "yellow", "magenta", "cyan", "black", "white" };
	const uint8_t colors [ 8 ] = { 1, 2, 4, 3, 5, 6, 0, 7 };

	for ( int32_t i = 0; i < 8; i++ )
		if ( stock::equal_folded ( name.get ( ), names [ i ] ) ) {

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = colors [ i ] >> k & 1 ? 1.0f : 0.0f;

			return true;

		}

	return false;

}

bool models::step_color ( const step_scene& in, int32_t value, int32_t depth, int32_t& budget, float* out ) {

	const record_file& file = in.file;
	bool found = false;

	for ( ; value != RECORDS_NONE && budget > 0; value = file.values [ value ].next ) {

		budget--;

		if ( file.values [ value ].inside != RECORDS_NONE && depth < STEP_DEPTH_MOST )
			found = step_color ( in, file.values [ value ].inside, depth + 1, budget, out ) || found;

		int32_t part = records_link ( file, value );

		if ( part == RECORDS_NONE || depth >= STEP_DEPTH_MOST )
			continue;

		if ( records_is ( file, part, "COLOUR_RGB" ) ) {

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = stock::clamp ( static_cast < float > ( records_real_at ( file, part, k + 1, 0.5 ) ), 0.0f, 1.0f );

			found = true;

		} else if ( records_is ( file, part, "DRAUGHTING_PRE_DEFINED_COLOUR" ) || records_is ( file, part, "PRE_DEFINED_COLOUR" ) ) {

			found = step_named_color ( records_text ( file, records_value ( file, part, 0 ) ), out ) || found;

		} else if ( records_is ( file, part, "SURFACE_STYLE_TRANSPARENT" ) ) {

			out [ 3 ] = stock::clamp ( 1.0f - static_cast < float > ( records_real_at ( file, part, 0, 0.0 ) ), 0.0f, 1.0f );

		} else if ( !records_is ( file, part, "CURVE_STYLE" ) && !records_is ( file, part, "SURFACE_STYLE_BOUNDARY" ) && !records_is ( file, part, "SURFACE_STYLE_PARAMETER_LINE" ) ) {

			found = step_color ( in, file.parts [ part ].values, depth + 1, budget, out ) || found;

		}

	}

	return found;

}

void models::step_looks ( step_scene& in ) {

	const record_file& file = in.file;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( !records_is ( file, i, "STYLED_ITEM" ) && !records_is ( file, i, "OVER_RIDING_STYLED_ITEM" ) )
			continue;

		int32_t item = records_link_at ( file, i, 2 );
		int32_t styles = records_inside ( file, records_value ( file, i, 1 ) );
		int32_t budget = STEP_STYLE_LOOKS;
		float color [ 4 ] = { 0.6f, 0.6f, 0.6f, 1.0f };

		if ( item == RECORDS_NONE || !step_color ( in, styles, 0, budget, color ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			color [ k ] = static_cast < float > ( stock::round ( color [ k ] * 255.0f ) ) / 255.0f;

		in.looks.set ( item, form_look ( in.weave, stock::text ( ), color ) );

	}

}

int32_t models::step_look ( const step_scene& in, int32_t part, int32_t fallback ) {

	const int32_t* found = in.looks.find ( part );

	return found ? *found : fallback;

}

bool models::step_point ( const step_scene& in, int32_t part, form_point& out ) {

	const record_file& file = in.file;

	if ( records_is ( file, part, "VERTEX_POINT" ) )
		part = records_link_at ( file, part, 1 );

	if ( !records_is ( file, part, "CARTESIAN_POINT" ) && !records_is ( file, part, "DIRECTION" ) )
		return false;

	int32_t at = records_inside ( file, records_value ( file, part, 1 ) );
	double* parts [ 3 ] = { &out.x, &out.y, &out.z };

	for ( double* one : parts ) {

		*one = records_real ( file, at, 0.0 );
		at = at != RECORDS_NONE ? file.values [ at ].next : at;

	}

	return form_finite ( out );

}

models::form_frame models::step_frame ( const step_scene& in, int32_t part ) {

	form_point origin;
	form_point up = { 0.0, 0.0, 1.0 };
	form_point ahead = { 1.0, 0.0, 0.0 };

	step_point ( in, records_link_at ( in.file, part, 1 ), origin );
	step_point ( in, records_link_at ( in.file, part, 2 ), up );
	step_point ( in, records_link_at ( in.file, part, 3 ), ahead );

	return form_axes ( origin, up, ahead );

}

bool models::step_knots ( const step_scene& in, int32_t counts, int32_t values, stock::list < double >& out ) {

	const record_file& file = in.file;
	int32_t many = records_inside ( file, counts );
	int32_t knot = records_inside ( file, values );

	for ( ; many != RECORDS_NONE && knot != RECORDS_NONE; many = file.values [ many ].next, knot = file.values [ knot ].next ) {

		double times = records_real ( file, many, 0.0 );

		if ( times < 1.0 || times > FORM_DEGREE_MOST + 1 || out.count ( ) + times > STEP_KNOTS_MOST )
			return false;

		for ( int32_t i = 0; i < static_cast < int32_t > ( times ); i++ )
			out.push ( records_real ( file, knot, 0.0 ) );

	}

	return !out.empty ( );

}

bool models::step_curve_spline ( const step_scene& in, int32_t part, form_curve& out ) {

	const record_file& file = in.file;
	bool sides = file.parts [ part ].next != RECORDS_NONE || records_side ( file, part, "B_SPLINE_CURVE" ) != RECORDS_NONE;
	int32_t shape = sides ? records_side ( file, part, "B_SPLINE_CURVE" ) : part;
	int32_t knots = sides ? records_side ( file, part, "B_SPLINE_CURVE_WITH_KNOTS" ) : part;
	int32_t weights = records_side ( file, part, "RATIONAL_B_SPLINE_CURVE" );
	int32_t shift = sides ? 0 : 1;

	out.kind = form_curve_kind::SPLINE;
	out.spline.degree = static_cast < int32_t > ( stock::clamp ( records_real_at ( file, shape, shift, 0.0 ), 0.0, 1000.0 ) );

	for ( int32_t at = records_inside ( file, records_value ( file, shape, shift + 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

		form_point pole;

		if ( out.spline.poles.count ( ) >= FORM_POLES_MOST || !step_point ( in, records_link ( file, at ), pole ) )
			return false;

		out.spline.poles.push ( pole );

	}

	if ( knots != RECORDS_NONE && ( sides || records_is ( file, part, "B_SPLINE_CURVE_WITH_KNOTS" ) ) ) {

		if ( !step_knots ( in, records_value ( file, knots, sides ? 0 : 6 ), records_value ( file, knots, sides ? 1 : 7 ), out.spline.knots ) )
			return false;

	} else {

		bool pieces = records_is ( file, part, "BEZIER_CURVE" ) || records_side ( file, part, "BEZIER_CURVE" ) != RECORDS_NONE;
		int32_t degree = out.spline.degree;

		for ( int32_t i = 0; degree > 0 && i < out.spline.poles.count ( ) + degree + 1; i++ )
			out.spline.knots.push ( pieces ? i == 0 ? 0.0 : ( i - 1 ) / degree : i - degree );

		if ( pieces && !out.spline.knots.empty ( ) )
			out.spline.knots [ out.spline.knots.count ( ) - 1 ] = out.spline.knots [ out.spline.knots.count ( ) - 2 ];

	}

	if ( weights != RECORDS_NONE )
		for ( int32_t at = records_inside ( file, records_value ( file, weights, 0 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			out.spline.weights.push ( records_real ( file, at, 1.0 ) );

	if ( !form_curve_fine ( out ) )
		return false;

	double first = 0.0;
	double last = 0.0;

	form_curve_range ( out, first, last );
	out.closed = form_apart ( form_curve_at ( out, first ), form_curve_at ( out, last ) ) <= in.reach * 0.01;

	return true;

}

bool models::step_curve ( const step_scene& in, int32_t part, int32_t depth, form_curve& out ) {

	const record_file& file = in.file;

	if ( part == RECORDS_NONE || depth >= STEP_DEPTH_MOST )
		return false;

	if ( records_is ( file, part, "LINE" ) ) {

		int32_t way = records_link_at ( file, part, 2 );

		step_point ( in, records_link_at ( file, part, 1 ), out.frame.origin );
		step_point ( in, records_link_at ( file, way, 1 ), out.frame.along );
		out.frame.along = form_unit ( out.frame.along );
		out.wide = records_real_at ( file, way, 2, 1.0 );

		return form_curve_fine ( out ) && out.wide != 0.0;

	}

	if ( records_is ( file, part, "SURFACE_CURVE" ) || records_is ( file, part, "SEAM_CURVE" ) || records_is ( file, part, "INTERSECTION_CURVE" ) )
		return step_curve ( in, records_link_at ( file, part, 1 ), depth + 1, out );

	if ( records_is ( file, part, "TRIMMED_CURVE" ) )
		return step_curve ( in, records_link_at ( file, part, 1 ), depth + 1, out );

	if ( records_is ( file, part, "POLYLINE" ) ) {

		out.kind = form_curve_kind::CHAIN;

		for ( int32_t at = records_inside ( file, records_value ( file, part, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			form_point one;

			if ( out.spline.poles.count ( ) >= FORM_POLES_MOST || !step_point ( in, records_link ( file, at ), one ) )
				return false;

			out.spline.poles.push ( one );

		}

		if ( !form_curve_fine ( out ) )
			return false;

		out.closed = form_apart ( out.spline.poles [ 0 ], out.spline.poles [ out.spline.poles.count ( ) - 1 ] ) <= in.reach * 0.01;

		return true;

	}

	bool circle = records_is ( file, part, "CIRCLE" );

	if ( circle || records_is ( file, part, "ELLIPSE" ) || records_is ( file, part, "HYPERBOLA" ) || records_is ( file, part, "PARABOLA" ) ) {

		out.kind = circle || records_is ( file, part, "ELLIPSE" ) ? form_curve_kind::ELLIPSE : records_is ( file, part, "PARABOLA" ) ? form_curve_kind::PARABOLA : form_curve_kind::HYPERBOLA;
		out.frame = step_frame ( in, records_link_at ( file, part, 1 ) );
		out.wide = records_real_at ( file, part, 2, 0.0 );
		out.tall = circle || out.kind == form_curve_kind::PARABOLA ? out.wide : records_real_at ( file, part, 3, 0.0 );

		return form_curve_fine ( out );

	}

	const char* kinds [ 5 ] = { "B_SPLINE_CURVE_WITH_KNOTS", "B_SPLINE_CURVE", "UNIFORM_CURVE", "QUASI_UNIFORM_CURVE", "BEZIER_CURVE" };

	for ( const char* kind : kinds )
		if ( records_side ( file, part, kind ) != RECORDS_NONE )
			return step_curve_spline ( in, part, out );

	return false;

}

bool models::step_surface_spline ( const step_scene& in, int32_t part, form_surface& out ) {

	const record_file& file = in.file;
	bool sides = records_side ( file, part, "B_SPLINE_SURFACE" ) != RECORDS_NONE && file.parts [ part ].next != RECORDS_NONE;
	int32_t shape = sides ? records_side ( file, part, "B_SPLINE_SURFACE" ) : part;
	int32_t knots = sides ? records_side ( file, part, "B_SPLINE_SURFACE_WITH_KNOTS" ) : part;
	int32_t weights = records_side ( file, part, "RATIONAL_B_SPLINE_SURFACE" );
	int32_t shift = sides ? 0 : 1;

	out.kind = form_surface_kind::SPLINE;

	for ( int32_t side = 0; side < 2; side++ )
		out.degrees [ side ] = static_cast < int32_t > ( stock::clamp ( records_real_at ( file, shape, shift + side, 0.0 ), 0.0, 1000.0 ) );

	for ( int32_t row = records_inside ( file, records_value ( file, shape, shift + 2 ) ); row != RECORDS_NONE; row = file.values [ row ].next ) {

		int32_t before = out.poles.count ( );

		for ( int32_t at = records_inside ( file, row ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			form_point pole;

			if ( out.poles.count ( ) >= FORM_POLES_MOST || !step_point ( in, records_link ( file, at ), pole ) )
				return false;

			out.poles.push ( pole );

		}

		if ( out.counts [ 0 ] > 0 && out.poles.count ( ) - before != out.counts [ 1 ] )
			return false;

		out.counts [ 0 ]++;
		out.counts [ 1 ] = out.poles.count ( ) - before;

	}

	if ( knots != RECORDS_NONE && ( sides || records_is ( file, part, "B_SPLINE_SURFACE_WITH_KNOTS" ) ) ) {

		int32_t first = sides ? 0 : 8;

		if ( !step_knots ( in, records_value ( file, knots, first ), records_value ( file, knots, first + 2 ), out.knots [ 0 ] ) || !step_knots ( in, records_value ( file, knots, first + 1 ), records_value ( file, knots, first + 3 ), out.knots [ 1 ] ) )
			return false;

	} else {

		return false;

	}

	if ( weights != RECORDS_NONE )
		for ( int32_t row = records_inside ( file, records_value ( file, weights, 0 ) ); row != RECORDS_NONE; row = file.values [ row ].next )
			for ( int32_t at = records_inside ( file, row ); at != RECORDS_NONE; at = file.values [ at ].next )
				out.weights.push ( records_real ( file, at, 1.0 ) );

	return true;

}

bool models::step_surface ( const step_scene& in, int32_t part, int32_t depth, form_surface& out ) {

	const record_file& file = in.file;

	if ( part == RECORDS_NONE || depth >= STEP_DEPTH_MOST )
		return false;

	if ( records_is ( file, part, "RECTANGULAR_TRIMMED_SURFACE" ) || records_is ( file, part, "CURVE_BOUNDED_SURFACE" ) )
		return step_surface ( in, records_link_at ( file, part, 1 ), depth + 1, out );

	if ( records_side ( file, part, "B_SPLINE_SURFACE_WITH_KNOTS" ) != RECORDS_NONE )
		return step_surface_spline ( in, part, out ) && form_surface_ready ( out );

	if ( records_is ( file, part, "SURFACE_OF_LINEAR_EXTRUSION" ) ) {

		int32_t way = records_link_at ( file, part, 2 );

		out.kind = form_surface_kind::DRAWN;
		step_point ( in, records_link_at ( file, way, 1 ), out.draw );
		out.draw = form_unit ( out.draw );

		return step_curve ( in, records_link_at ( file, part, 1 ), depth + 1, out.curve ) && form_surface_ready ( out );

	}

	if ( records_is ( file, part, "SURFACE_OF_REVOLUTION" ) ) {

		out.kind = form_surface_kind::SPUN;
		out.frame = step_frame ( in, records_link_at ( file, part, 2 ) );

		return step_curve ( in, records_link_at ( file, part, 1 ), depth + 1, out.curve ) && form_surface_ready ( out );

	}

	const char* kinds [ 6 ] = { "PLANE", "CYLINDRICAL_SURFACE", "CONICAL_SURFACE", "SPHERICAL_SURFACE", "TOROIDAL_SURFACE", "DEGENERATE_TOROIDAL_SURFACE" };
	form_surface_kind made [ 6 ] = { form_surface_kind::PLANE, form_surface_kind::CYLINDER, form_surface_kind::CONE, form_surface_kind::SPHERE, form_surface_kind::TORUS, form_surface_kind::TORUS };

	for ( int32_t i = 0; i < 6; i++ )
		if ( records_is ( file, part, kinds [ i ] ) ) {

			out.kind = made [ i ];
			out.frame = step_frame ( in, records_link_at ( file, part, 1 ) );
			out.wide = i == 0 ? 1.0 : records_real_at ( file, part, 2, 0.0 );
			out.tall = i == 2 ? records_real_at ( file, part, 3, 0.0 ) * in.degree : i >= 4 ? records_real_at ( file, part, 3, 0.0 ) : 0.0;

			return form_surface_ready ( out );

		}

	return false;

}

bool models::step_edge_walk ( step_scene& in, int32_t part, step_edge& out ) {

	const record_file& file = in.file;
	const step_edge* known = in.edges.find ( part );
	form_curve curve;
	form_point ends [ 2 ];

	if ( known ) {

		out = *known;

		return out.count > 0;

	}

	in.edges.set ( part, step_edge ( ) );

	if ( !records_is ( file, part, "EDGE_CURVE" ) || !step_point ( in, records_link_at ( file, part, 1 ), ends [ 0 ] ) || !step_point ( in, records_link_at ( file, part, 2 ), ends [ 1 ] ) )
		return false;

	out.first = in.walked.count ( );

	if ( step_curve ( in, records_link_at ( file, part, 3 ), 0, curve ) ) {

		bool along = !records_chosen ( file, records_value ( file, part, 4 ), "F" );
		double turn = form_curve_turn ( curve );
		double first = form_curve_find ( curve, along ? ends [ 0 ] : ends [ 1 ] );
		double last = form_curve_find ( curve, along ? ends [ 1 ] : ends [ 0 ] );
		bool whole = form_apart ( ends [ 0 ], ends [ 1 ] ) <= in.reach * 0.01;

		if ( whole && turn > 0.0 )
			last = first + turn;
		else if ( turn > 0.0 && last <= first )
			last += turn * ( stock::floor ( ( first - last ) / turn ) + 1.0 );

		form_curve_walk ( curve, along ? first : last, along ? last : first, in.reach, in.walked );

		if ( in.walked.count ( ) - out.first >= 2 ) {

			in.walked [ out.first ] = ends [ 0 ];
			in.walked [ in.walked.count ( ) - 1 ] = ends [ 1 ];

		}

	} else {

		in.walked.push ( ends [ 0 ] );
		in.walked.push ( ends [ 1 ] );

	}

	out.count = in.walked.count ( ) - out.first;

	if ( in.walked.count ( ) > FORM_CORNERS_MOST )
		return false;

	in.edges.set ( part, out );

	return true;

}

bool models::step_ring ( step_scene& in, int32_t loop, form_ring& out ) {

	const record_file& file = in.file;

	if ( records_is ( file, loop, "POLY_LOOP" ) ) {

		for ( int32_t at = records_inside ( file, records_value ( file, loop, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			form_point one;

			if ( out.points.count ( ) >= FORM_RING_MOST || !step_point ( in, records_link ( file, at ), one ) )
				return false;

			out.points.push ( one );

		}

		return true;

	}

	if ( !records_is ( file, loop, "EDGE_LOOP" ) )
		return records_is ( file, loop, "VERTEX_LOOP" );

	for ( int32_t at = records_inside ( file, records_value ( file, loop, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

		int32_t turned = records_link ( file, at );
		bool along = !records_chosen ( file, records_value ( file, turned, 4 ), "F" );
		step_edge edge;

		if ( !step_edge_walk ( in, records_is ( file, turned, "ORIENTED_EDGE" ) ? records_link_at ( file, turned, 3 ) : turned, edge ) )
			return false;

		if ( out.points.count ( ) + edge.count > FORM_RING_MOST )
			return false;

		for ( int32_t i = 0; i + 1 < edge.count; i++ )
			out.points.push ( in.walked [ along ? edge.first + i : edge.first + edge.count - 1 - i ] );

	}

	return true;

}

bool models::step_face ( step_scene& in, int32_t face, int32_t look, bool turned, form_shape& shape ) {

	const record_file& file = in.file;
	stock::list < form_ring > rings;
	form_surface surface;
	form_mesh mesh;
	int32_t bounds = records_value ( file, face, 1 );
	bool fine = true;

	look = step_look ( in, face, look );

	if ( records_is ( file, face, "ORIENTED_FACE" ) ) {

		turned = turned != records_chosen ( file, records_value ( file, face, 3 ), "F" );
		face = records_link_at ( file, face, 2 );
		look = step_look ( in, face, look );
		bounds = records_value ( file, face, 1 );

	}

	bool flat = records_is ( file, face, "FACE" );

	for ( int32_t at = records_inside ( file, bounds ); at != RECORDS_NONE && fine; at = file.values [ at ].next ) {

		int32_t bound = records_link ( file, at );
		form_ring ring;

		fine = step_ring ( in, records_link_at ( file, bound, 1 ), ring );

		if ( records_chosen ( file, records_value ( file, bound, 2 ), "F" ) )
			for ( int32_t i = 0, j = ring.points.count ( ) - 1; i < j; i++, j-- )
				stock::swap ( ring.points [ i ], ring.points [ j ] );

		if ( fine && !ring.points.empty ( ) )
			rings.push ( stock::move ( ring ) );

	}

	if ( fine && flat )
		fine = form_face_flat ( rings, mesh );
	else if ( fine )
		fine = step_surface ( in, records_link_at ( file, face, 2 ), 0, surface ) ? form_face ( surface, rings, turned == !records_chosen ( file, records_value ( file, face, 3 ), "F" ), records_chosen ( file, records_value ( file, face, 3 ), "F" ) ? -1 : 1, in.reach, mesh ) : form_face_flat ( rings, mesh );

	if ( !fine ) {

		in.missed++;

		return true;

	}

	in.faces++;

	return form_shape_add ( in.weave, shape, mesh, look );

}

bool models::step_mesh ( step_scene& in, int32_t part, int32_t look, form_shape& shape ) {

	const record_file& file = in.file;
	bool strips = records_is ( file, part, "COMPLEX_TRIANGULATED_FACE" ) || records_is ( file, part, "COMPLEX_TRIANGULATED_SURFACE_SET" );
	bool face = records_is ( file, part, "TRIANGULATED_FACE" ) || records_is ( file, part, "COMPLEX_TRIANGULATED_FACE" );
	int32_t held = records_link_at ( file, part, 1 );
	stock::list < form_point > points;
	stock::list < form_point > normals;
	stock::list < int32_t > picks;
	stock::list < int32_t > corners;
	form_mesh mesh;

	if ( !face && !strips && !records_is ( file, part, "TRIANGULATED_SURFACE_SET" ) )
		return true;

	look = step_look ( in, part, look );

	for ( int32_t k = 0; k < 2; k++ )
		for ( int32_t row = records_inside ( file, k == 0 ? records_value ( file, held, 2 ) : records_value ( file, part, 3 ) ); row != RECORDS_NONE; row = file.values [ row ].next ) {

			int32_t x = records_inside ( file, row );
			int32_t y = x != RECORDS_NONE ? file.values [ x ].next : RECORDS_NONE;
			int32_t z = y != RECORDS_NONE ? file.values [ y ].next : RECORDS_NONE;

			( k == 0 ? points : normals ).push ( { records_real ( file, x, 0.0 ), records_real ( file, y, 0.0 ), records_real ( file, z, 0.0 ) } );

		}

	for ( int32_t at = records_inside ( file, records_value ( file, part, face ? 5 : 4 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
		picks.push ( static_cast < int32_t > ( stock::clamp ( records_real ( file, at, 0.0 ), 0.0, 2.0e9 ) ) );

	for ( int32_t list = 0; list < ( strips ? 2 : 1 ); list++ )
		for ( int32_t row = records_inside ( file, records_value ( file, part, ( face ? 6 : 5 ) + list ) ); row != RECORDS_NONE; row = file.values [ row ].next ) {

			int32_t recent [ 2 ] = { 0, 0 };
			int32_t many = 0;

			for ( int32_t at = records_inside ( file, row ); at != RECORDS_NONE; at = file.values [ at ].next, many++ ) {

				int32_t one = static_cast < int32_t > ( stock::clamp ( records_real ( file, at, 0.0 ), 0.0, 2.0e9 ) );

				if ( many >= 2 && ( strips || many == 2 ) ) {

					bool over = strips && list == 0 && ( many & 1 );

					corners.push ( recent [ over ? 1 : 0 ] );
					corners.push ( recent [ over ? 0 : 1 ] );
					corners.push ( one );

				}

				if ( many < 2 ) {

					recent [ many ] = one;

				} else {

					recent [ 0 ] = strips && list == 1 ? recent [ 0 ] : recent [ 1 ];
					recent [ 1 ] = one;

				}

			}

		}

	for ( int32_t i = 0; i + 2 < corners.count ( ); i += 3 ) {

		int32_t own [ 3 ] = { corners [ i ], corners [ i + 1 ], corners [ i + 2 ] };
		int32_t places [ 3 ] = { };
		bool fine = true;

		for ( int32_t k = 0; k < 3; k++ ) {

			places [ k ] = picks.empty ( ) ? own [ k ] : own [ k ] >= 1 && own [ k ] <= picks.count ( ) ? picks [ own [ k ] - 1 ] : 0;
			fine = fine && places [ k ] >= 1 && places [ k ] <= points.count ( ) && form_finite ( points [ places [ k ] - 1 ] );

		}

		if ( !fine )
			continue;

		form_point flat = form_unit ( form_cross ( form_add ( points [ places [ 1 ] - 1 ], points [ places [ 0 ] - 1 ], -1.0 ), form_add ( points [ places [ 2 ] - 1 ], points [ places [ 0 ] - 1 ], -1.0 ) ) );

		if ( mesh.corners.count ( ) > FORM_CORNERS_MOST )
			return false;

		for ( int32_t k = 0; k < 3; k++ ) {

			form_corner corner;

			corner.point = points [ places [ k ] - 1 ];
			corner.normal = normals.count ( ) == 1 ? form_unit ( normals [ 0 ] ) : own [ k ] >= 1 && own [ k ] <= normals.count ( ) ? form_unit ( normals [ own [ k ] - 1 ] ) : flat;
			mesh.triangles.push ( mesh.corners.count ( ) );
			mesh.corners.push ( corner );

		}

	}

	if ( mesh.triangles.empty ( ) ) {

		in.missed++;

		return true;

	}

	in.faces++;

	return form_shape_add ( in.weave, shape, mesh, look );

}

bool models::step_shell ( step_scene& in, int32_t shell, int32_t look, bool turned, int32_t depth, form_shape& shape ) {

	const record_file& file = in.file;

	if ( shell == RECORDS_NONE || depth >= STEP_DEPTH_MOST )
		return true;

	look = step_look ( in, shell, look );

	if ( records_is ( file, shell, "ORIENTED_CLOSED_SHELL" ) || records_is ( file, shell, "ORIENTED_OPEN_SHELL" ) )
		return step_shell ( in, records_link_at ( file, shell, 2 ), look, turned != records_chosen ( file, records_value ( file, shell, 3 ), "F" ), depth + 1, shape );

	for ( int32_t at = records_inside ( file, records_value ( file, shell, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

		int32_t face = records_link ( file, at );

		if ( face != RECORDS_NONE && !step_face ( in, face, look, turned, shape ) )
			return false;

	}

	return true;

}

bool models::step_holds ( const step_scene& in, int32_t part ) {

	const char* kinds [ 17 ] = { "MANIFOLD_SOLID_BREP", "FACETED_BREP", "BREP_WITH_VOIDS", "SHELL_BASED_SURFACE_MODEL", "FACE_BASED_SURFACE_MODEL", "CLOSED_SHELL", "OPEN_SHELL", "ORIENTED_CLOSED_SHELL", "CONNECTED_FACE_SET", "FACE_BOUND", "FACE_OUTER_BOUND", "FACE_SURFACE", "ADVANCED_FACE", "FACE", "EDGE_CURVE", "ORIENTED_EDGE", "EDGE_LOOP" };

	for ( const char* kind : kinds )
		if ( records_is ( in.file, part, kind ) )
			return true;

	return records_is ( in.file, part, "VERTEX_POINT" ) || records_is ( in.file, part, "POLY_LOOP" );

}

void models::step_reach ( step_scene& in, int32_t part ) {

	const record_file& file = in.file;
	stock::list < int32_t > open;
	stock::table < int32_t, bool > seen;
	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };

	open.push ( part );
	seen.set ( part, true );

	while ( !open.empty ( ) ) {

		int32_t at = open [ open.count ( ) - 1 ];
		form_point point;

		open.pop ( );

		if ( step_point ( in, at, point ) && records_is ( file, at, "CARTESIAN_POINT" ) ) {

			low = { stock::min ( low.x, point.x ), stock::min ( low.y, point.y ), stock::min ( low.z, point.z ) };
			high = { stock::max ( high.x, point.x ), stock::max ( high.y, point.y ), stock::max ( high.z, point.z ) };

			continue;

		}

		if ( step_holds ( in, at ) )
			for ( int32_t value = file.parts [ at ].values; value != RECORDS_NONE; value = file.values [ value ].next )
				for ( int32_t one = file.values [ value ].kind == record_kind::GROUP ? file.values [ value ].inside : value; one != RECORDS_NONE; one = file.values [ value ].kind == record_kind::GROUP ? file.values [ one ].next : RECORDS_NONE ) {

					int32_t link = records_link ( file, one );

					if ( link != RECORDS_NONE && !seen.has ( link ) ) {

						seen.set ( link, true );
						open.push ( link );

					}

				}

	}

	in.reach = low.x <= high.x ? stock::max ( form_apart ( low, high ) * FORM_REACH_SHARE, FORM_REACH_LEAST ) : FORM_REACH_LEAST;

}

bool models::step_solid ( step_scene& in, int32_t item, int32_t look, form_shape& shape ) {

	const record_file& file = in.file;

	look = step_look ( in, item, look );

	if ( records_is ( file, item, "MANIFOLD_SOLID_BREP" ) || records_is ( file, item, "FACETED_BREP" ) || records_is ( file, item, "BREP_WITH_VOIDS" ) ) {

		if ( !step_shell ( in, records_link_at ( file, item, 1 ), look, false, 0, shape ) )
			return false;

		if ( records_is ( file, item, "BREP_WITH_VOIDS" ) )
			for ( int32_t at = records_inside ( file, records_value ( file, item, 2 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
				if ( !step_shell ( in, records_link ( file, at ), look, false, 0, shape ) )
					return false;

		return true;

	}

	if ( records_is ( file, item, "SHELL_BASED_SURFACE_MODEL" ) || records_is ( file, item, "FACE_BASED_SURFACE_MODEL" ) ) {

		for ( int32_t at = records_inside ( file, records_value ( file, item, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			if ( !step_shell ( in, records_link ( file, at ), look, false, 0, shape ) )
				return false;

		return true;

	}

	if ( records_is ( file, item, "TESSELLATED_SOLID" ) || records_is ( file, item, "TESSELLATED_SHELL" ) ) {

		for ( int32_t at = records_inside ( file, records_value ( file, item, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			if ( !step_mesh ( in, records_link ( file, at ), look, shape ) )
				return false;

		return true;

	}

	return step_mesh ( in, item, look, shape );

}

void models::step_hide ( step_scene& in, int32_t part, int32_t depth ) {

	const record_file& file = in.file;

	if ( part == RECORDS_NONE || depth >= STEP_DEPTH_MOST || in.hidden.has ( part ) )
		return;

	in.hidden.set ( part, true );

	if ( records_is ( file, part, "STYLED_ITEM" ) || records_is ( file, part, "OVER_RIDING_STYLED_ITEM" ) ) {

		step_hide ( in, records_link_at ( file, part, 2 ), depth + 1 );

		return;

	}

	if ( !records_is ( file, part, "PRESENTATION_LAYER_ASSIGNMENT" ) )
		return;

	for ( int32_t at = records_inside ( file, records_value ( file, part, 2 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
		if ( !records_is ( file, records_link ( file, at ), "PRESENTATION_LAYER_ASSIGNMENT" ) )
			step_hide ( in, records_link ( file, at ), depth + 1 );

}

void models::step_hiding ( step_scene& in ) {

	const record_file& file = in.file;
	bool shown = false;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ )
		if ( records_is ( file, i, "INVISIBILITY" ) )
			for ( int32_t at = records_inside ( file, records_value ( file, i, 0 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
				step_hide ( in, records_link ( file, at ), 0 );

	if ( in.hidden.empty ( ) )
		return;

	for ( int32_t i = 0; i < file.parts.count ( ) && !shown; i++ )
		for ( const char* kind : step_bodies )
			shown = shown || ( records_is ( file, i, kind ) && !in.hidden.has ( i ) );

	if ( !shown )
		in.hidden.clear ( );

}

int32_t models::step_product ( const step_scene& in, int32_t relation ) {

	int32_t made = records_link_at ( in.file, records_link_at ( in.file, relation, 0 ), 2 );

	return records_is ( in.file, made, "PRODUCT_DEFINITION" ) || records_is ( in.file, made, "PRODUCT_DEFINITION_WITH_ASSOCIATED_DOCUMENTS" ) ? made : RECORDS_NONE;

}

void models::step_products ( step_scene& in ) {

	const record_file& file = in.file;
	stock::table < int32_t, int32_t > shapes;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( records_is ( file, i, "SHAPE_DEFINITION_REPRESENTATION" ) ) {

			int32_t made = step_product ( in, i );
			int32_t shape = records_link_at ( file, i, 1 );
			int32_t product = records_link_at ( file, records_link_at ( file, made, 2 ), 2 );

			if ( shape == RECORDS_NONE || made == RECORDS_NONE )
				continue;

			stock::text name = records_text ( file, records_value ( file, product, 1 ) );

			if ( name.empty ( ) )
				name = records_text ( file, records_value ( file, product, 0 ) );

			shapes.set ( made, shape );

			if ( !name.empty ( ) )
				in.names.set ( shape, name );

		}

		bool plain = records_is ( file, i, "SHAPE_REPRESENTATION_RELATIONSHIP" ) && records_value ( file, i, 0 ) != RECORDS_NONE;

		if ( plain ) {

			int32_t ends [ 2 ] = { records_link_at ( file, i, 2 ), records_link_at ( file, i, 3 ) };

			for ( int32_t k = 0; k < 2 && ends [ 0 ] != RECORDS_NONE && ends [ 1 ] != RECORDS_NONE; k++ ) {

				if ( !in.beside.has ( ends [ k ] ) )
					in.beside.set ( ends [ k ], stock::list < int32_t > ( ) );

				in.beside.find ( ends [ k ] )->push ( ends [ 1 - k ] );

			}

		}

	}

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( !records_is ( file, i, "CONTEXT_DEPENDENT_SHAPE_REPRESENTATION" ) )
			continue;

		int32_t relation = records_link_at ( file, i, 0 );
		int32_t ends = records_side ( file, relation, "REPRESENTATION_RELATIONSHIP" );
		int32_t moves = records_side ( file, relation, "REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION" );
		int32_t usage = records_link_at ( file, records_link_at ( file, i, 1 ), 2 );
		int32_t move = records_link_at ( file, moves, 0 );
		int32_t first = records_link_at ( file, ends, 2 );
		int32_t second = records_link_at ( file, ends, 3 );
		const int32_t* outer = shapes.find ( records_link_at ( file, usage, 3 ) );
		const int32_t* inner = shapes.find ( records_link_at ( file, usage, 4 ) );
		step_use made;

		if ( first == RECORDS_NONE || second == RECORDS_NONE || first == second )
			continue;

		bool swapped = outer && inner && *outer == first && *inner == second;
		form_frame from = step_frame ( in, records_link_at ( file, move, swapped ? 3 : 2 ) );
		form_frame to = step_frame ( in, records_link_at ( file, move, swapped ? 2 : 3 ) );
		int32_t parent = swapped ? first : second;

		made.child = swapped ? second : first;
		made.frame = move != RECORDS_NONE ? form_inside ( to, form_undone ( from ) ) : form_frame ( );
		made.name = records_text ( file, records_value ( file, usage, 1 ) );

		if ( !in.uses.has ( parent ) )
			in.uses.set ( parent, stock::list < step_use > ( ) );

		in.uses.find ( parent )->push ( made );
		in.used.set ( made.child, true );

	}

}

bool models::step_place ( step_scene& in, int32_t shape, const stock::text& name, int32_t parent, const form_frame& frame, int32_t depth ) {

	const stock::text* called = in.names.find ( shape );
	form_piece piece;
	int32_t index = in.weave.pieces.count ( );

	if ( depth >= STEP_DEPTH_MOST || index >= FORM_PIECES_MOST ) {

		in.why = stock::text ( depth >= STEP_DEPTH_MOST ? "its assemblies lie inside each other too deeply, or in a circle" : "it places more parts than Lathe takes" );

		return false;

	}

	piece.name = called ? *called : name;

	if ( piece.name.empty ( ) )
		piece.name = stock::writer ( ).add ( "Part " ).number ( index + 1 ).take ( );

	piece.parent = parent;
	piece.frame = frame;
	in.weave.pieces.push ( piece );

	if ( !step_items ( in, shape, index, frame, depth ) )
		return false;

	const stock::list < step_use >* uses = in.uses.find ( shape );

	for ( int32_t i = 0; uses && i < uses->count ( ); i++ ) {

		step_use one = ( *uses ) [ i ];

		if ( !step_place ( in, one.child, one.name, index, form_inside ( frame, one.frame ), depth + 1 ) )
			return false;

	}

	return true;

}

bool models::step_items ( step_scene& in, int32_t shape, int32_t piece, const form_frame& frame, int32_t depth ) {

	const record_file& file = in.file;
	stock::list < int32_t > held;
	const int32_t* known = in.shapes.find ( shape );
	form_shape made;

	if ( depth >= STEP_DEPTH_MOST ) {

		in.why = stock::text ( "its parts lie inside each other too deeply, or in a circle" );

		return false;

	}

	held.push ( shape );

	const stock::list < int32_t >* beside = in.beside.find ( shape );

	for ( int32_t i = 0; beside && i < beside->count ( ); i++ )
		if ( !in.names.has ( ( *beside ) [ i ] ) )
			held.push ( ( *beside ) [ i ] );

	for ( int32_t one : held ) {

		int32_t look = step_look ( in, one, FORM_NO_LOOK );

		for ( int32_t at = records_inside ( file, records_value ( file, one, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			int32_t item = records_link ( file, at );

			if ( item == RECORDS_NONE || in.hidden.has ( item ) )
				continue;

			if ( records_is ( file, item, "MAPPED_ITEM" ) ) {

				int32_t map = records_link_at ( file, item, 1 );
				form_piece copy;

				copy.parent = piece;
				copy.look = step_look ( in, item, look );
				copy.name = records_text ( file, records_value ( file, item, 0 ) );
				copy.frame = form_inside ( frame, form_inside ( step_frame ( in, records_link_at ( file, item, 2 ) ), form_undone ( step_frame ( in, records_link_at ( file, map, 0 ) ) ) ) );

				if ( in.weave.pieces.count ( ) >= FORM_PIECES_MOST ) {

					in.why = stock::text ( "it places more parts than Lathe takes" );

					return false;

				}

				in.weave.pieces.push ( copy );

				if ( records_link_at ( file, map, 1 ) != RECORDS_NONE && !step_items ( in, records_link_at ( file, map, 1 ), in.weave.pieces.count ( ) - 1, copy.frame, depth + 1 ) )
					return false;

				continue;

			}

			if ( known )
				continue;

			int32_t first_point = made.points.count ( );
			int32_t first_triangle = made.triangles.count ( );

			step_reach ( in, item );

			if ( !step_solid ( in, item, look, made ) ) {

				in.why = stock::text ( "it holds more faces than Lathe takes" );

				return false;

			}

			in.sheets += form_sheets ( made, first_point, first_triangle );

		}

	}

	if ( known ) {

		in.weave.pieces [ piece ].shape = *known;

		return true;

	}

	int32_t index = made.triangles.empty ( ) ? -1 : in.weave.shapes.count ( );

	if ( index >= 0 )
		in.weave.shapes.push ( stock::move ( made ) );

	in.shapes.set ( shape, index );
	in.weave.pieces [ piece ].shape = index;

	return true;

}