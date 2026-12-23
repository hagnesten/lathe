#include "models/ifc/ifc.h"
#include "models/forms/sewing/sewing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool models::ifc_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return ifc_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool models::ifc_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	ifc_scene in;
	float gray [ 4 ] = { 0.7f, 0.7f, 0.7f, 1.0f };

	out = model ( );

	if ( !records_read ( bytes, size, in.file, why ) )
		return false;

	form_look ( in.weave, stock::text ( "Plain" ), gray );
	ifc_units ( in );
	ifc_looks ( in );
	ifc_links ( in );

	for ( int32_t round = 0; round < 2; round++ )
		for ( int32_t i = 0; i < in.file.parts.count ( ); i++ ) {

			bool top = records_is ( in.file, i, "IFCPROJECT" );
			bool shown = records_is ( in.file, records_link_at ( in.file, i, 6 ), "IFCPRODUCTDEFINITIONSHAPE" );

			if ( ( round == 0 ? top : shown && !in.placed.has ( i ) ) && !ifc_product ( in, i, -1, 0 ) ) {

				why = in.why;

				return false;

			}

		}

	if ( in.faces == 0 ) {

		why = stock::text ( in.missed > 0 ? "none of its shapes could be built" : "it holds no building parts with a shape" );

		return false;

	}

	if ( form_build ( in.weave, out, why ) ) {

		out.remark = form_told ( in.sheets, in.missed, in.uncut );

		return gather_finish ( out, why );

	}

	out = model ( );

	return false;

}

double models::ifc_size ( const ifc_scene& in, int32_t unit, int32_t depth ) {

	const record_file& file = in.file;

	if ( records_is ( file, unit, "IFCCONVERSIONBASEDUNIT" ) && depth < IFC_DEPTH_MOST ) {

		int32_t measure = records_link_at ( file, unit, 3 );

		return records_real_at ( file, measure, 0, 1.0 ) * ifc_size ( in, records_link_at ( file, measure, 1 ), depth + 1 );

	}

	const char* names [ 8 ] = { "MILLI", "CENTI", "DECI", "KILO", "MICRO", "NANO", "DECA", "HECTO" };
	double sizes [ 8 ] = { 0.001, 0.01, 0.1, 1000.0, 1.0e-6, 1.0e-9, 10.0, 100.0 };

	for ( int32_t i = 0; i < 8 && records_is ( file, unit, "IFCSIUNIT" ); i++ )
		if ( records_chosen ( file, records_value ( file, unit, 2 ), names [ i ] ) )
			return sizes [ i ];

	return 1.0;

}

void models::ifc_units ( ifc_scene& in ) {

	const record_file& file = in.file;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( !records_is ( file, i, "IFCUNITASSIGNMENT" ) )
			continue;

		for ( int32_t at = records_inside ( file, records_value ( file, i, 0 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			int32_t unit = records_link ( file, at );
			double size = ifc_size ( in, unit, 0 );

			if ( !( size > 1.0e-9 && size < 1.0e9 ) )
				continue;

			if ( records_chosen ( file, records_value ( file, unit, 1 ), "LENGTHUNIT" ) )
				in.weave.unit = size;
			else if ( records_chosen ( file, records_value ( file, unit, 1 ), "PLANEANGLEUNIT" ) )
				in.degree = size;

		}

		return;

	}

}

bool models::ifc_color ( const ifc_scene& in, int32_t value, int32_t depth, float* out ) {

	const record_file& file = in.file;

	for ( ; value != RECORDS_NONE; value = file.values [ value ].next ) {

		int32_t part = records_link ( file, value );

		if ( part == RECORDS_NONE )
			continue;

		if ( records_is ( file, part, "IFCSURFACESTYLERENDERING" ) || records_is ( file, part, "IFCSURFACESTYLESHADING" ) ) {

			int32_t color = records_link_at ( file, part, 0 );

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = stock::clamp ( static_cast < float > ( records_real_at ( file, color, k + 1, 0.7 ) ), 0.0f, 1.0f );

			out [ 3 ] = stock::clamp ( 1.0f - static_cast < float > ( records_real_at ( file, part, 1, 0.0 ) ), 0.0f, 1.0f );

			return true;

		}

		if ( depth < 4 && records_is ( file, part, "IFCSURFACESTYLE" ) && ifc_color ( in, records_inside ( file, records_value ( file, part, 2 ) ), depth + 1, out ) )
			return true;

		if ( depth < 4 && records_is ( file, part, "IFCPRESENTATIONSTYLEASSIGNMENT" ) && ifc_color ( in, records_inside ( file, records_value ( file, part, 0 ) ), depth + 1, out ) )
			return true;

	}

	return false;

}

void models::ifc_looks ( ifc_scene& in ) {

	const record_file& file = in.file;
	stock::table < int32_t, int32_t > styles;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		float color [ 4 ] = { 0.7f, 0.7f, 0.7f, 1.0f };

		if ( !records_is ( file, i, "IFCSTYLEDITEM" ) || !ifc_color ( in, records_inside ( file, records_value ( file, i, 1 ) ), 0, color ) )
			continue;

		for ( float& one : color )
			one = static_cast < float > ( stock::round ( one * 255.0f ) ) / 255.0f;

		int32_t look = form_look ( in.weave, stock::text ( ), color );
		int32_t item = records_link_at ( file, i, 0 );

		styles.set ( i, look );

		if ( item != RECORDS_NONE )
			in.looks.set ( item, look );

	}

	for ( int32_t i = 0; i < file.parts.count ( ); i++ )
		if ( records_is ( file, i, "IFCINDEXEDCOLOURMAP" ) && records_link_at ( file, i, 0 ) != RECORDS_NONE )
			in.maps.set ( records_link_at ( file, i, 0 ), i );

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( !records_is ( file, i, "IFCMATERIALDEFINITIONREPRESENTATION" ) )
			continue;

		int32_t material = records_link_at ( file, i, 3 );

		for ( int32_t at = records_inside ( file, records_value ( file, i, 2 ) ); at != RECORDS_NONE && material != RECORDS_NONE; at = file.values [ at ].next ) {

			const int32_t* found = styles.find ( records_link ( file, records_inside ( file, records_value ( file, records_link ( file, at ), 3 ) ) ) );

			if ( found )
				in.coats.set ( material, *found );

		}

	}

	stock::table < int32_t, int32_t > coats;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( !records_is ( file, i, "IFCRELASSOCIATESMATERIAL" ) )
			continue;

		int32_t material = records_link_at ( file, i, 5 );

		for ( int32_t step = 0; step < 4 && material != RECORDS_NONE && !in.coats.has ( material ); step++ ) {

			int32_t first = records_value ( file, material, records_is ( file, material, "IFCMATERIALPROFILESET" ) || records_is ( file, material, "IFCMATERIALCONSTITUENTSET" ) || records_is ( file, material, "IFCMATERIALPROFILE" ) || records_is ( file, material, "IFCMATERIALCONSTITUENT" ) ? 2 : 0 );

			material = records_link ( file, records_inside ( file, first ) != RECORDS_NONE ? records_inside ( file, first ) : first );

		}

		const int32_t* found = in.coats.find ( material );

		for ( int32_t at = records_inside ( file, records_value ( file, i, 4 ) ); at != RECORDS_NONE && found; at = file.values [ at ].next )
			if ( records_link ( file, at ) != RECORDS_NONE )
				coats.set ( records_link ( file, at ), *found );

	}

	in.coats = stock::move ( coats );

}

void models::ifc_link ( stock::table < int32_t, stock::list < int32_t > >& into, int32_t from, int32_t to ) {

	if ( from == RECORDS_NONE || to == RECORDS_NONE )
		return;

	if ( !into.has ( from ) )
		into.set ( from, stock::list < int32_t > ( ) );

	into.find ( from )->push ( to );

}

void models::ifc_links ( ifc_scene& in ) {

	const record_file& file = in.file;

	for ( int32_t i = 0; i < file.parts.count ( ); i++ ) {

		if ( records_is ( file, i, "IFCRELVOIDSELEMENT" ) ) {

			ifc_link ( in.openings, records_link_at ( file, i, 4 ), records_link_at ( file, i, 5 ) );

			continue;

		}

		bool parts = records_is ( file, i, "IFCRELAGGREGATES" ) || records_is ( file, i, "IFCRELNESTS" );

		if ( !parts && !records_is ( file, i, "IFCRELCONTAINEDINSPATIALSTRUCTURE" ) )
			continue;

		for ( int32_t at = records_inside ( file, records_value ( file, i, parts ? 5 : 4 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			ifc_link ( in.inside, records_link_at ( file, i, parts ? 4 : 5 ), records_link ( file, at ) );

	}

}

void models::ifc_colored ( ifc_scene& in, int32_t part, ifc_solid& solid ) {

	const record_file& file = in.file;
	const int32_t* map = in.maps.find ( part );
	stock::list < int32_t > looks;
	stock::list < int32_t > picks;

	if ( !map || solid.faces.count ( ) * 3 != solid.mesh.triangles.count ( ) )
		return;

	for ( int32_t row = records_inside ( file, records_value ( file, records_link_at ( file, *map, 2 ), 0 ) ); row != RECORDS_NONE && looks.count ( ) < IFC_COLORS_MOST; row = file.values [ row ].next ) {

		float color [ 4 ] = { 0.7f, 0.7f, 0.7f, static_cast < float > ( stock::clamp ( records_real_at ( file, *map, 1, 1.0 ), 0.0, 1.0 ) ) };
		int32_t at = records_inside ( file, row );

		for ( int32_t k = 0; k < 3 && at != RECORDS_NONE; k++, at = file.values [ at ].next )
			color [ k ] = static_cast < float > ( stock::clamp ( records_real ( file, at, 0.7 ), 0.0, 1.0 ) );

		for ( float& one : color )
			one = static_cast < float > ( stock::round ( one * 255.0f ) ) / 255.0f;

		looks.push ( form_look ( in.weave, stock::text ( ), color ) );

	}

	for ( int32_t at = records_inside ( file, records_value ( file, *map, 3 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
		picks.push ( static_cast < int32_t > ( stock::clamp ( records_real ( file, at, 0.0 ), 0.0, 2.0e9 ) ) );

	for ( int32_t face : solid.faces ) {

		int32_t pick = face < picks.count ( ) ? picks [ face ] : 0;

		solid.looks.push ( pick >= 1 && pick <= looks.count ( ) ? looks [ pick - 1 ] : solid.look );

	}

}

bool models::ifc_solid_add ( ifc_scene& in, form_shape& shape, const ifc_solid& solid ) {

	stock::table < int32_t, int32_t > places;
	stock::list < ifc_solid > parts;

	if ( solid.looks.count ( ) * 3 != solid.mesh.triangles.count ( ) )
		return form_shape_add ( in.weave, shape, solid.mesh, solid.look );

	for ( int32_t i = 0; i < solid.looks.count ( ); i++ ) {

		const int32_t* place = places.find ( solid.looks [ i ] );

		if ( !place ) {

			ifc_solid fresh;

			fresh.look = solid.looks [ i ];
			places.set ( fresh.look, parts.count ( ) );
			parts.push ( stock::move ( fresh ) );
			place = places.find ( solid.looks [ i ] );

		}

		form_mesh& mesh = parts [ *place ].mesh;

		for ( int32_t k = 0; k < 3; k++ ) {

			mesh.triangles.push ( mesh.corners.count ( ) );
			mesh.corners.push ( solid.mesh.corners [ solid.mesh.triangles [ i * 3 + k ] ] );

		}

	}

	for ( const ifc_solid& one : parts )
		if ( !form_shape_add ( in.weave, shape, one.mesh, one.look ) )
			return false;

	return true;

}

int32_t models::ifc_look ( const ifc_scene& in, int32_t part, int32_t fallback ) {

	const int32_t* found = in.looks.find ( part );

	return found ? *found : fallback;

}

bool models::ifc_point ( const ifc_scene& in, int32_t part, form_point& out ) {

	const record_file& file = in.file;

	if ( !records_is ( file, part, "IFCCARTESIANPOINT" ) && !records_is ( file, part, "IFCDIRECTION" ) )
		return false;

	int32_t at = records_inside ( file, records_value ( file, part, 0 ) );
	double* parts [ 3 ] = { &out.x, &out.y, &out.z };

	for ( double* one : parts ) {

		*one = records_real ( file, at, 0.0 );
		at = at != RECORDS_NONE ? file.values [ at ].next : at;

	}

	return form_finite ( out );

}

models::form_frame models::ifc_frame ( const ifc_scene& in, int32_t part ) {

	form_point origin;
	form_point up = { 0.0, 0.0, 1.0 };
	form_point ahead = { 1.0, 0.0, 0.0 };
	bool flat = records_is ( in.file, part, "IFCAXIS2PLACEMENT2D" );

	if ( part == RECORDS_NONE )
		return form_frame ( );

	ifc_point ( in, records_link_at ( in.file, part, 0 ), origin );

	if ( !flat )
		ifc_point ( in, records_link_at ( in.file, part, 1 ), up );

	ifc_point ( in, records_link_at ( in.file, part, flat ? 1 : 2 ), ahead );

	return form_axes ( origin, up, ahead );

}

models::form_frame models::ifc_place ( const ifc_scene& in, int32_t part, int32_t depth ) {

	form_frame own;

	if ( !records_is ( in.file, part, "IFCLOCALPLACEMENT" ) || depth >= IFC_DEPTH_MOST )
		return own;

	own = ifc_frame ( in, records_link_at ( in.file, part, 1 ) );

	return form_inside ( ifc_place ( in, records_link_at ( in.file, part, 0 ), depth + 1 ), own );

}

models::form_frame models::ifc_operator ( const ifc_scene& in, int32_t part ) {

	const record_file& file = in.file;
	bool flat = records_is ( file, part, "IFCCARTESIANTRANSFORMATIONOPERATOR2D" ) || records_is ( file, part, "IFCCARTESIANTRANSFORMATIONOPERATOR2DNONUNIFORM" );
	bool uneven = records_is ( file, part, "IFCCARTESIANTRANSFORMATIONOPERATOR3DNONUNIFORM" ) || records_is ( file, part, "IFCCARTESIANTRANSFORMATIONOPERATOR2DNONUNIFORM" );
	form_point origin;
	form_point along = { 1.0, 0.0, 0.0 };
	form_point across;
	form_point up = { 0.0, 0.0, 1.0 };
	bool turned = ifc_point ( in, records_link_at ( file, part, 1 ), across );
	form_frame made;

	if ( part == RECORDS_NONE )
		return made;

	ifc_point ( in, records_link_at ( file, part, 0 ), along );
	ifc_point ( in, records_link_at ( file, part, 2 ), origin );

	if ( !flat )
		ifc_point ( in, records_link_at ( file, part, 4 ), up );

	made = form_axes ( origin, up, along );

	if ( turned && form_dot ( made.across, across ) < 0.0 )
		made.across = form_scaled ( made.across, -1.0 );

	double scale = records_real_at ( file, part, 3, 1.0 );
	double second = uneven ? records_real_at ( file, part, flat ? 4 : 5, scale ) : scale;
	double third = uneven && !flat ? records_real_at ( file, part, 6, scale ) : flat ? 1.0 : scale;

	made.along = form_scaled ( made.along, scale );
	made.across = form_scaled ( made.across, second );
	made.up = form_scaled ( made.up, third );

	return made;

}

void models::ifc_round ( const form_frame& frame, double wide, double tall, double first, double last, stock::list < form_point >& out ) {

	int32_t steps = static_cast < int32_t > ( stock::clamp ( stock::ceil ( stock::abs ( last - first ) / FORM_WHOLE_TURN * IFC_ROUND_STEPS ), 1.0, 256.0 ) );

	for ( int32_t i = 0; i <= steps; i++ ) {

		double at = first + ( last - first ) * i / steps;

		out.push ( form_placed ( frame, { wide * stock::cos ( at ), tall * stock::sin ( at ), 0.0 } ) );

	}

}

void models::ifc_arc ( const form_point& a, const form_point& b, const form_point& c, stock::list < form_point >& out ) {

	form_point ab = form_add ( b, a, -1.0 );
	form_point ac = form_add ( c, a, -1.0 );
	form_point up = form_cross ( ab, ac );
	double whole = 2.0 * form_dot ( up, up );

	if ( whole <= 1.0e-24 * form_dot ( ab, ab ) * form_dot ( ac, ac ) || whole == 0.0 ) {

		out.push ( a );
		out.push ( b );
		out.push ( c );

		return;

	}

	form_point toward = form_add ( form_scaled ( form_cross ( up, ab ), form_dot ( ac, ac ) ), form_cross ( ac, up ), form_dot ( ab, ab ) );
	form_point middle = form_add ( a, toward, 1.0 / whole );
	form_frame frame = form_axes ( middle, up, form_add ( a, middle, -1.0 ) );
	form_point end = form_local ( frame, c );
	double turn = stock::atan2 ( end.y, end.x );

	ifc_round ( frame, form_apart ( a, middle ), form_apart ( a, middle ), 0.0, turn > 0.0 ? turn : turn + FORM_WHOLE_TURN, out );
	out [ out.count ( ) - 1 ] = c;

}

bool models::ifc_line_indexed ( const ifc_scene& in, int32_t part, stock::list < form_point >& out ) {

	const record_file& file = in.file;
	int32_t held = records_link_at ( file, part, 0 );
	stock::list < form_point > points;
	int32_t pieces = records_inside ( file, records_value ( file, part, 1 ) );

	for ( int32_t row = records_inside ( file, records_value ( file, held, 0 ) ); row != RECORDS_NONE && points.count ( ) < IFC_LINE_MOST; row = file.values [ row ].next ) {

		int32_t x = records_inside ( file, row );
		int32_t y = x != RECORDS_NONE ? file.values [ x ].next : RECORDS_NONE;
		int32_t z = y != RECORDS_NONE ? file.values [ y ].next : RECORDS_NONE;

		points.push ( { records_real ( file, x, 0.0 ), records_real ( file, y, 0.0 ), records_real ( file, z, 0.0 ) } );

	}

	if ( pieces == RECORDS_NONE ) {

		out = stock::move ( points );

		return out.count ( ) >= 2;

	}

	for ( ; pieces != RECORDS_NONE && out.count ( ) < IFC_LINE_MOST; pieces = file.values [ pieces ].next ) {

		const record_value& piece = file.values [ pieces ];
		stock::list < form_point > own;

		for ( int32_t at = records_inside ( file, piece.inside ); at != RECORDS_NONE && own.count ( ) < IFC_LINE_MOST; at = file.values [ at ].next ) {

			double one = records_real ( file, at, 0.0 );

			if ( one < 1.0 || one > points.count ( ) )
				return false;

			own.push ( points [ static_cast < int32_t > ( one ) - 1 ] );

		}

		if ( piece.kind == record_kind::TYPED && records_same ( file, piece.place, piece.size, "IFCARCINDEX" ) && own.count ( ) == 3 )
			ifc_arc ( own [ 0 ], own [ 1 ], own [ 2 ], out );
		else
			for ( const form_point& one : own )
				out.push ( one );

	}

	return out.count ( ) >= 2;

}

bool models::ifc_line_trimmed ( const ifc_scene& in, int32_t part, int32_t depth, stock::list < form_point >& out ) {

	const record_file& file = in.file;
	int32_t base = records_link_at ( file, part, 0 );
	bool along = !records_chosen ( file, records_value ( file, part, 3 ), "F" );
	bool line = records_is ( file, base, "IFCLINE" );
	form_curve curve;
	double ends [ 2 ] = { 0.0, 1.0 };

	if ( line ) {

		int32_t way = records_link_at ( file, base, 1 );

		ifc_point ( in, records_link_at ( file, base, 0 ), curve.frame.origin );
		ifc_point ( in, records_link_at ( file, way, 0 ), curve.frame.along );
		curve.frame.along = form_unit ( curve.frame.along );
		curve.wide = records_real_at ( file, way, 1, 1.0 );

	} else if ( records_is ( file, base, "IFCCIRCLE" ) || records_is ( file, base, "IFCELLIPSE" ) ) {

		curve.kind = form_curve_kind::ELLIPSE;
		curve.frame = ifc_frame ( in, records_link_at ( file, base, 0 ) );
		curve.wide = records_real_at ( file, base, 1, 0.0 );
		curve.tall = records_is ( file, base, "IFCCIRCLE" ) ? curve.wide : records_real_at ( file, base, 2, 0.0 );

	} else {

		return ifc_line ( in, base, depth + 1, out );

	}

	if ( !form_curve_fine ( curve ) || curve.wide == 0.0 )
		return false;

	for ( int32_t k = 0; k < 2; k++ )
		for ( int32_t at = records_inside ( file, records_value ( file, part, k + 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			form_point spot;

			if ( ifc_point ( in, records_link ( file, at ), spot ) ) {

				ends [ k ] = form_curve_find ( curve, spot );

				break;

			}

			ends [ k ] = records_real ( file, at, ends [ k ] ) * ( line ? 1.0 : in.degree );

		}

	if ( line ) {

		out.push ( form_curve_at ( curve, ends [ 0 ] ) );
		out.push ( form_curve_at ( curve, ends [ 1 ] ) );

		return true;

	}

	if ( !( stock::abs ( ends [ 0 ] ) < 1.0e6 ) || !( stock::abs ( ends [ 1 ] ) < 1.0e6 ) )
		return false;

	double turn = ends [ 1 ] - ends [ 0 ];

	turn -= stock::floor ( turn / FORM_WHOLE_TURN ) * FORM_WHOLE_TURN;

	if ( turn < 1.0e-9 )
		turn = FORM_WHOLE_TURN;

	if ( !along )
		turn = turn >= FORM_WHOLE_TURN ? -FORM_WHOLE_TURN : turn - FORM_WHOLE_TURN;

	ifc_round ( curve.frame, curve.wide, curve.tall, ends [ 0 ], ends [ 0 ] + turn, out );

	return true;

}

bool models::ifc_line ( const ifc_scene& in, int32_t part, int32_t depth, stock::list < form_point >& out ) {

	const record_file& file = in.file;

	if ( part == RECORDS_NONE || depth >= IFC_DEPTH_MOST )
		return false;

	if ( records_is ( file, part, "IFCPOLYLINE" ) ) {

		for ( int32_t at = records_inside ( file, records_value ( file, part, 0 ) ); at != RECORDS_NONE && out.count ( ) < IFC_LINE_MOST; at = file.values [ at ].next ) {

			form_point one;

			if ( !ifc_point ( in, records_link ( file, at ), one ) )
				return false;

			out.push ( one );

		}

		return out.count ( ) >= 2;

	}

	if ( records_is ( file, part, "IFCINDEXEDPOLYCURVE" ) )
		return ifc_line_indexed ( in, part, out );

	if ( records_is ( file, part, "IFCTRIMMEDCURVE" ) )
		return ifc_line_trimmed ( in, part, depth, out );

	if ( records_is ( file, part, "IFCCIRCLE" ) || records_is ( file, part, "IFCELLIPSE" ) ) {

		double wide = records_real_at ( file, part, 1, 0.0 );
		double tall = records_is ( file, part, "IFCCIRCLE" ) ? wide : records_real_at ( file, part, 2, 0.0 );

		ifc_round ( ifc_frame ( in, records_link_at ( file, part, 0 ) ), wide, tall, 0.0, FORM_WHOLE_TURN, out );

		return wide > 0.0 && tall > 0.0;

	}

	if ( !records_is ( file, part, "IFCCOMPOSITECURVE" ) )
		return false;

	for ( int32_t at = records_inside ( file, records_value ( file, part, 0 ) ); at != RECORDS_NONE && out.count ( ) < IFC_LINE_MOST; at = file.values [ at ].next ) {

		int32_t piece = records_link ( file, at );
		stock::list < form_point > own;

		if ( !ifc_line ( in, records_link_at ( file, piece, 2 ), depth + 1, own ) )
			return false;

		bool back = records_chosen ( file, records_value ( file, piece, 1 ), "F" );

		for ( int32_t i = 0; i < own.count ( ); i++ )
			out.push ( own [ back ? own.count ( ) - 1 - i : i ] );

	}

	return out.count ( ) >= 2;

}

void models::ifc_ring_close ( form_ring& ring ) {

	stock::list < form_point > kept;
	double size = 0.0;

	for ( const form_point& one : ring.points )
		size = stock::max ( size, form_apart ( one, ring.points [ 0 ] ) );

	for ( const form_point& one : ring.points )
		if ( kept.empty ( ) || form_apart ( one, kept [ kept.count ( ) - 1 ] ) > size * 1.0e-7 )
			kept.push ( one );

	while ( kept.count ( ) > 1 && form_apart ( kept [ 0 ], kept [ kept.count ( ) - 1 ] ) <= size * 1.0e-7 )
		kept.pop ( );

	ring.points = stock::move ( kept );

}

bool models::ifc_profile_steel ( const ifc_scene& in, int32_t part, form_ring& out ) {

	const record_file& file = in.file;
	double a = records_real_at ( file, part, 3, 0.0 );
	double b = records_real_at ( file, part, 4, 0.0 );
	double c = records_real_at ( file, part, 5, 0.0 );
	double d = records_real_at ( file, part, 6, 0.0 );
	double x = b * 0.5;
	double y = a * 0.5;

	if ( !( a > 0.0 && b > 0.0 && c > 0.0 && a < 1.0e12 && b < 1.0e12 ) )
		return false;

	if ( records_is ( file, part, "IFCISHAPEPROFILEDEF" ) ) {

		double wide = a * 0.5;
		double tall = b * 0.5;
		double web = c * 0.5;
		double lip = tall - d;
		form_point all [ 12 ] = { { -wide, -tall, 0.0 }, { wide, -tall, 0.0 }, { wide, -lip, 0.0 }, { web, -lip, 0.0 }, { web, lip, 0.0 }, { wide, lip, 0.0 }, { wide, tall, 0.0 }, { -wide, tall, 0.0 }, { -wide, lip, 0.0 }, { -web, lip, 0.0 }, { -web, -lip, 0.0 }, { -wide, -lip, 0.0 } };

		for ( const form_point& one : all )
			out.points.push ( one );

		return d > 0.0 && lip > 0.0 && web < wide;

	}

	if ( records_is ( file, part, "IFCLSHAPEPROFILEDEF" ) ) {

		form_point all [ 6 ] = { { -x, -y, 0.0 }, { x, -y, 0.0 }, { x, -y + c, 0.0 }, { -x + c, -y + c, 0.0 }, { -x + c, y, 0.0 }, { -x, y, 0.0 } };

		for ( const form_point& one : all )
			out.points.push ( one );

		return c < a && c < b;

	}

	if ( records_is ( file, part, "IFCUSHAPEPROFILEDEF" ) ) {

		form_point all [ 8 ] = { { -x, -y, 0.0 }, { x, -y, 0.0 }, { x, -y + d, 0.0 }, { -x + c, -y + d, 0.0 }, { -x + c, y - d, 0.0 }, { x, y - d, 0.0 }, { x, y, 0.0 }, { -x, y, 0.0 } };

		for ( const form_point& one : all )
			out.points.push ( one );

		return d > 0.0 && d < y && c < b;

	}

	if ( records_is ( file, part, "IFCTSHAPEPROFILEDEF" ) ) {

		form_point all [ 8 ] = { { -c * 0.5, -y, 0.0 }, { c * 0.5, -y, 0.0 }, { c * 0.5, y - d, 0.0 }, { x, y - d, 0.0 }, { x, y, 0.0 }, { -x, y, 0.0 }, { -x, y - d, 0.0 }, { -c * 0.5, y - d, 0.0 } };

		for ( const form_point& one : all )
			out.points.push ( one );

		return d > 0.0 && d < a && c < b;

	}

	if ( records_is ( file, part, "IFCZSHAPEPROFILEDEF" ) ) {

		double web = c * 0.5;
		form_point all [ 8 ] = { { -web, -y, 0.0 }, { b - web, -y, 0.0 }, { b - web, -y + d, 0.0 }, { web, -y + d, 0.0 }, { web, y, 0.0 }, { web - b, y, 0.0 }, { web - b, y - d, 0.0 }, { -web, y - d, 0.0 } };

		for ( const form_point& one : all )
			out.points.push ( one );

		return d > 0.0 && d < y && c < b;

	}

	if ( records_is ( file, part, "IFCCSHAPEPROFILEDEF" ) ) {

		form_point all [ 12 ] = { { -x, -y, 0.0 }, { x, -y, 0.0 }, { x, -y + d, 0.0 }, { x - c, -y + d, 0.0 }, { x - c, -y + c, 0.0 }, { -x + c, -y + c, 0.0 }, { -x + c, y - c, 0.0 }, { x - c, y - c, 0.0 }, { x - c, y - d, 0.0 }, { x, y - d, 0.0 }, { x, y, 0.0 }, { -x, y, 0.0 } };

		for ( const form_point& one : all )
			out.points.push ( one );

		return d > c && d < y && c * 2.0 < b;

	}

	return false;

}

bool models::ifc_profile ( const ifc_scene& in, int32_t part, int32_t depth, stock::list < form_ring >& out ) {

	const record_file& file = in.file;
	int32_t first = out.count ( );

	if ( part == RECORDS_NONE || depth >= IFC_DEPTH_MOST )
		return false;

	if ( records_is ( file, part, "IFCDERIVEDPROFILEDEF" ) || records_is ( file, part, "IFCMIRROREDPROFILEDEF" ) ) {

		form_frame frame = ifc_operator ( in, records_link_at ( file, part, 3 ) );

		if ( records_is ( file, part, "IFCMIRROREDPROFILEDEF" ) ) {

			frame = form_frame ( );
			frame.along.x = -1.0;

		}

		if ( !ifc_profile ( in, records_link_at ( file, part, 2 ), depth + 1, out ) )
			return false;

		for ( int32_t i = first; i < out.count ( ); i++ )
			for ( form_point& one : out [ i ].points )
				one = form_placed ( frame, one );

		return true;

	}

	if ( records_is ( file, part, "IFCARBITRARYCLOSEDPROFILEDEF" ) || records_is ( file, part, "IFCARBITRARYPROFILEDEFWITHVOIDS" ) ) {

		form_ring outer;

		if ( !ifc_line ( in, records_link_at ( file, part, 2 ), 0, outer.points ) )
			return false;

		ifc_ring_close ( outer );
		out.push ( stock::move ( outer ) );

		for ( int32_t at = records_inside ( file, records_value ( file, part, 3 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			form_ring inner;

			if ( !ifc_line ( in, records_link ( file, at ), 0, inner.points ) )
				continue;

			ifc_ring_close ( inner );

			if ( inner.points.count ( ) >= 3 )
				out.push ( stock::move ( inner ) );

		}

		return out [ first ].points.count ( ) >= 3;

	}

	form_frame frame = ifc_frame ( in, records_link_at ( file, part, 2 ) );
	double a = records_real_at ( file, part, 3, 0.0 );
	double b = records_real_at ( file, part, 4, 0.0 );
	double wall = records_real_at ( file, part, 5, 0.0 );
	bool hollow = records_is ( file, part, "IFCRECTANGLEHOLLOWPROFILEDEF" );
	form_ring rings [ 2 ];

	if ( records_is ( file, part, "IFCRECTANGLEPROFILEDEF" ) || records_is ( file, part, "IFCROUNDEDRECTANGLEPROFILEDEF" ) || hollow ) {

		bool round = records_is ( file, part, "IFCROUNDEDRECTANGLEPROFILEDEF" ) && wall > 0.0 && wall * 2.0 < a && wall * 2.0 < b;

		if ( !( a > 0.0 && b > 0.0 ) || ( hollow && !( wall > 0.0 && wall * 2.0 < a && wall * 2.0 < b ) ) )
			return false;

		for ( int32_t k = 0; k < ( hollow ? 2 : 1 ); k++ ) {

			double x = a * 0.5 - ( k ? wall : 0.0 );
			double y = b * 0.5 - ( k ? wall : 0.0 );

			for ( int32_t i = 0; i < 4; i++ ) {

				double sides [ 2 ] = { i == 0 || i == 3 ? -1.0 : 1.0, i < 2 ? -1.0 : 1.0 };
				form_frame corner;

				corner.origin = { sides [ 0 ] * ( x - wall ), sides [ 1 ] * ( y - wall ), 0.0 };

				if ( round )
					ifc_round ( corner, wall, wall, FORM_QUARTER_TURN * ( i + 2 ), FORM_QUARTER_TURN * ( i + 3 ), rings [ k ].points );
				else
					rings [ k ].points.push ( { sides [ 0 ] * x, sides [ 1 ] * y, 0.0 } );

			}

		}

	} else if ( records_is ( file, part, "IFCCIRCLEPROFILEDEF" ) || records_is ( file, part, "IFCCIRCLEHOLLOWPROFILEDEF" ) || records_is ( file, part, "IFCELLIPSEPROFILEDEF" ) ) {

		bool pipe = records_is ( file, part, "IFCCIRCLEHOLLOWPROFILEDEF" );
		double tall = records_is ( file, part, "IFCELLIPSEPROFILEDEF" ) ? b : a;

		if ( !( a > 0.0 && tall > 0.0 ) || ( pipe && !( b > 0.0 && b < a ) ) )
			return false;

		ifc_round ( form_frame ( ), a, tall, 0.0, FORM_WHOLE_TURN, rings [ 0 ].points );

		if ( pipe )
			ifc_round ( form_frame ( ), a - b, a - b, 0.0, FORM_WHOLE_TURN, rings [ 1 ].points );

	} else if ( records_is ( file, part, "IFCTRAPEZIUMPROFILEDEF" ) ) {

		double tall = records_real_at ( file, part, 5, 0.0 );
		double shift = records_real_at ( file, part, 6, 0.0 );
		form_point all [ 4 ] = { { -a * 0.5, -tall * 0.5, 0.0 }, { a * 0.5, -tall * 0.5, 0.0 }, { -a * 0.5 + shift + b, tall * 0.5, 0.0 }, { -a * 0.5 + shift, tall * 0.5, 0.0 } };

		for ( const form_point& one : all )
			rings [ 0 ].points.push ( one );

		if ( !( a > 0.0 && b > 0.0 && tall > 0.0 ) )
			return false;

	} else if ( !ifc_profile_steel ( in, part, rings [ 0 ] ) ) {

		return false;

	}

	for ( form_ring& ring : rings ) {

		if ( ring.points.empty ( ) )
			continue;

		ifc_ring_close ( ring );

		for ( form_point& one : ring.points )
			one = form_placed ( frame, one );

		out.push ( stock::move ( ring ) );

	}

	return out.count ( ) > first;

}

void models::ifc_mesh_add ( form_mesh& into, const form_mesh& from ) {

	int32_t base = into.corners.count ( );

	for ( const form_corner& one : from.corners )
		into.corners.push ( one );

	for ( int32_t one : from.triangles )
		into.triangles.push ( base + one );

}

void models::ifc_mesh_place ( form_mesh& mesh, const form_frame& frame ) {

	form_frame normal;

	normal.along = form_cross ( frame.across, frame.up );
	normal.across = form_cross ( frame.up, frame.along );
	normal.up = form_cross ( frame.along, frame.across );

	bool over = form_handed ( frame ) < 0.0;

	for ( form_corner& one : mesh.corners ) {

		one.point = form_placed ( frame, one.point );
		one.normal = form_unit ( form_scaled ( form_turned ( normal, one.normal ), over ? -1.0 : 1.0 ) );

	}

	for ( int32_t i = 0; over && i + 2 < mesh.triangles.count ( ); i += 3 )
		stock::swap ( mesh.triangles [ i + 1 ], mesh.triangles [ i + 2 ] );

}

void models::ifc_mesh_flat ( form_mesh& out, const form_point* points, int32_t count ) {

	stock::list < form_ring > rings;
	form_mesh made;
	form_ring ring;

	for ( int32_t i = 0; i < count; i++ )
		ring.points.push ( points [ i ] );

	rings.push ( stock::move ( ring ) );

	if ( form_face_flat ( rings, made ) )
		ifc_mesh_add ( out, made );

}

double models::ifc_mesh_volume ( const form_mesh& mesh ) {

	double sum = 0.0;

	for ( int32_t i = 0; i + 2 < mesh.triangles.count ( ); i += 3 ) {

		form_point base = mesh.corners [ mesh.triangles [ 0 ] ].point;
		form_point a = form_add ( mesh.corners [ mesh.triangles [ i ] ].point, base, -1.0 );
		form_point b = form_add ( mesh.corners [ mesh.triangles [ i + 1 ] ].point, base, -1.0 );
		form_point c = form_add ( mesh.corners [ mesh.triangles [ i + 2 ] ].point, base, -1.0 );

		sum += form_dot ( a, form_cross ( b, c ) );

	}

	return sum / 6.0;

}

void models::ifc_walls ( const stock::list < form_ring >& from, const stock::list < form_ring >& to, form_mesh& out ) {

	for ( int32_t k = 0; k < from.count ( ); k++ ) {

		const stock::list < form_point >& low = from [ k ].points;
		const stock::list < form_point >& high = to [ k ].points;
		int32_t count = low.count ( );
		stock::list < form_point > facings;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t next = ( i + 1 ) % count;
			form_point facing = form_unit ( form_cross ( form_add ( low [ next ], low [ i ], -1.0 ), form_add ( high [ i ], low [ i ], -1.0 ) ) );

			if ( form_length ( facing ) == 0.0 )
				facing = form_unit ( form_cross ( form_add ( high [ next ], high [ i ], -1.0 ), form_add ( high [ i ], low [ i ], -1.0 ) ) );

			facings.push ( facing );

		}

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t next = ( i + 1 ) % count;
			int32_t base = out.corners.count ( );
			form_point spots [ 4 ] = { low [ i ], low [ next ], high [ next ], high [ i ] };
			form_point smooth [ 2 ] = { facings [ i ], facings [ i ] };
			int32_t beside [ 2 ] = { ( i + count - 1 ) % count, next };
			int32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

			for ( int32_t s = 0; s < 2; s++ )
				if ( form_dot ( facings [ beside [ s ] ], facings [ i ] ) > 0.9 )
					smooth [ s ] = form_unit ( form_add ( facings [ i ], facings [ beside [ s ] ] ) );

			for ( int32_t i4 = 0; i4 < 4; i4++ ) {

				form_corner corner;

				corner.point = spots [ i4 ];
				corner.normal = smooth [ i4 == 1 || i4 == 2 ? 1 : 0 ];
				out.corners.push ( corner );

			}

			for ( int32_t one : order )
				out.triangles.push ( base + one );

		}

	}

}

bool models::ifc_drawn ( const ifc_scene& in, int32_t part, form_mesh& out ) {

	const record_file& file = in.file;
	bool tapered = records_is ( file, part, "IFCEXTRUDEDAREASOLIDTAPERED" );
	stock::list < form_ring > low;
	stock::list < form_ring > high;
	form_point way = { 0.0, 0.0, 1.0 };
	double depth = records_real_at ( file, part, 3, 0.0 );
	form_mesh cap;

	ifc_point ( in, records_link_at ( file, part, 2 ), way );
	way = form_scaled ( form_unit ( way ), depth );

	if ( stock::abs ( way.z ) < 1.0e-12 || !ifc_profile ( in, records_link_at ( file, part, 0 ), 0, low ) )
		return false;

	if ( tapered && !ifc_profile ( in, records_link_at ( file, part, 4 ), 0, high ) )
		return false;

	if ( !tapered )
		high = low;

	if ( high.count ( ) != low.count ( ) )
		return false;

	for ( int32_t k = 0; k < low.count ( ); k++ ) {

		if ( high [ k ].points.count ( ) != low [ k ].points.count ( ) || low [ k ].points.count ( ) < 3 )
			return false;

		form_point turn;

		for ( int32_t i = 0; i < low [ k ].points.count ( ); i++ )
			turn = form_add ( turn, form_cross ( low [ k ].points [ i ], low [ k ].points [ ( i + 1 ) % low [ k ].points.count ( ) ] ) );

		if ( ( turn.z > 0.0 ) != ( ( k == 0 ) == ( way.z > 0.0 ) ) )
			for ( int32_t i = 0, j = low [ k ].points.count ( ) - 1; i < j; i++, j-- ) {

				stock::swap ( low [ k ].points [ i ], low [ k ].points [ j ] );
				stock::swap ( high [ k ].points [ i ], high [ k ].points [ j ] );

			}

		for ( form_point& one : high [ k ].points )
			one = form_add ( one, way );

	}

	ifc_walls ( low, high, out );

	if ( !form_face_flat ( high, cap ) )
		return false;

	ifc_mesh_add ( out, cap );
	cap = form_mesh ( );

	if ( !form_face_flat ( low, cap ) )
		return false;

	for ( form_corner& one : cap.corners )
		one.normal = form_scaled ( one.normal, -1.0 );

	for ( int32_t i = 0; i + 2 < cap.triangles.count ( ); i += 3 )
		stock::swap ( cap.triangles [ i + 1 ], cap.triangles [ i + 2 ] );

	ifc_mesh_add ( out, cap );
	ifc_mesh_place ( out, ifc_frame ( in, records_link_at ( file, part, 1 ) ) );

	return true;

}

bool models::ifc_turned ( const ifc_scene& in, int32_t part, form_mesh& out ) {

	const record_file& file = in.file;
	int32_t about = records_link_at ( file, part, 2 );
	double angle = records_real_at ( file, part, 3, 0.0 ) * in.degree;
	stock::list < form_ring > first;
	form_point origin;
	form_point axis = { 0.0, 0.0, 1.0 };

	ifc_point ( in, records_link_at ( file, about, 0 ), origin );
	ifc_point ( in, records_link_at ( file, about, 1 ), axis );
	axis = form_unit ( axis );

	if ( !( stock::abs ( angle ) > 1.0e-6 && stock::abs ( angle ) <= FORM_WHOLE_TURN * 1.001 ) || !ifc_profile ( in, records_link_at ( file, part, 0 ), 0, first ) )
		return false;

	int32_t steps = static_cast < int32_t > ( stock::ceil ( stock::abs ( angle ) / FORM_WHOLE_TURN * IFC_ROUND_STEPS * 2.0 ) );
	bool whole = stock::abs ( angle ) > FORM_WHOLE_TURN * 0.9999;
	stock::list < form_ring > low = first;

	for ( int32_t i = 1; i <= steps; i++ ) {

		stock::list < form_ring > high = first;

		for ( form_ring& ring : high )
			for ( form_point& one : ring.points )
				one = whole && i == steps ? one : form_spun ( one, origin, axis, angle * i / steps );

		ifc_walls ( low, high, out );
		low = stock::move ( high );

	}

	if ( !whole ) {

		form_mesh caps [ 2 ];

		if ( !form_face_flat ( first, caps [ 0 ] ) || !form_face_flat ( low, caps [ 1 ] ) )
			return false;

		for ( int32_t i = 0; i + 2 < caps [ 0 ].triangles.count ( ); i += 3 )
			stock::swap ( caps [ 0 ].triangles [ i + 1 ], caps [ 0 ].triangles [ i + 2 ] );

		for ( form_corner& one : caps [ 0 ].corners )
			one.normal = form_scaled ( one.normal, -1.0 );

		ifc_mesh_add ( out, caps [ 0 ] );
		ifc_mesh_add ( out, caps [ 1 ] );

	}

	if ( ifc_mesh_volume ( out ) < 0.0 ) {

		for ( int32_t i = 0; i + 2 < out.triangles.count ( ); i += 3 )
			stock::swap ( out.triangles [ i + 1 ], out.triangles [ i + 2 ] );

		for ( form_corner& one : out.corners )
			one.normal = form_scaled ( one.normal, -1.0 );

	}

	ifc_mesh_place ( out, ifc_frame ( in, records_link_at ( file, part, 1 ) ) );

	return true;

}

bool models::ifc_pipe ( const ifc_scene& in, int32_t part, form_mesh& out ) {

	const record_file& file = in.file;
	double wide = records_real_at ( file, part, 1, 0.0 );
	stock::list < form_ring > low;
	form_ring line;

	if ( !( wide > 0.0 ) || !ifc_line ( in, records_link_at ( file, part, 0 ), 0, line.points ) )
		return false;

	ifc_ring_close ( line );

	int32_t count = line.points.count ( );

	if ( count < 2 )
		return false;

	form_point side = form_side_of ( form_unit ( form_add ( line.points [ 1 ], line.points [ 0 ], -1.0 ) ) );

	for ( int32_t i = 0; i < count; i++ ) {

		form_point before = form_unit ( form_add ( line.points [ stock::max ( i, 1 ) ], line.points [ stock::max ( i, 1 ) - 1 ], -1.0 ) );
		form_point after = form_unit ( form_add ( line.points [ stock::min ( i + 1, count - 1 ) ], line.points [ stock::min ( i + 1, count - 1 ) - 1 ], -1.0 ) );
		form_point up = form_unit ( form_add ( before, after ) );
		stock::list < form_ring > high;
		form_ring ring;

		if ( form_length ( up ) == 0.0 )
			up = after;

		form_frame frame = form_axes ( line.points [ i ], up, side );

		side = frame.along;
		ifc_round ( frame, wide, wide, 0.0, FORM_WHOLE_TURN, ring.points );
		ring.points.pop ( );
		high.push ( stock::move ( ring ) );

		if ( i > 0 )
			ifc_walls ( low, high, out );

		if ( i == 0 || i + 1 == count ) {

			form_mesh cap;

			if ( form_face_flat ( high, cap ) ) {

				for ( int32_t k = 0; i == 0 && k + 2 < cap.triangles.count ( ); k += 3 )
					stock::swap ( cap.triangles [ k + 1 ], cap.triangles [ k + 2 ] );

				for ( form_corner& one : cap.corners )
					one.normal = form_scaled ( one.normal, i == 0 ? -1.0 : 1.0 );

				ifc_mesh_add ( out, cap );

			}

		}

		low = stock::move ( high );

	}

	return true;

}

bool models::ifc_shell ( ifc_scene& in, int32_t part, form_mesh& out ) {

	const record_file& file = in.file;
	bool any = false;

	for ( int32_t at = records_inside ( file, records_value ( file, part, 0 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

		int32_t face = records_link ( file, at );
		stock::list < form_ring > rings;
		form_mesh made;

		for ( int32_t one = records_inside ( file, records_value ( file, face, 0 ) ); one != RECORDS_NONE; one = file.values [ one ].next ) {

			int32_t bound = records_link ( file, one );
			int32_t loop = records_link_at ( file, bound, 0 );
			bool back = records_chosen ( file, records_value ( file, bound, 1 ), "F" );
			form_ring ring;

			if ( !records_is ( file, loop, "IFCPOLYLOOP" ) )
				continue;

			for ( int32_t spot = records_inside ( file, records_value ( file, loop, 0 ) ); spot != RECORDS_NONE && ring.points.count ( ) < FORM_RING_MOST; spot = file.values [ spot ].next ) {

				form_point point;

				if ( ifc_point ( in, records_link ( file, spot ), point ) )
					ring.points.push ( point );

			}

			for ( int32_t i = 0, j = ring.points.count ( ) - 1; back && i < j; i++, j-- )
				stock::swap ( ring.points [ i ], ring.points [ j ] );

			if ( ring.points.count ( ) >= 3 )
				rings.push ( stock::move ( ring ) );

		}

		if ( form_face_flat ( rings, made ) ) {

			ifc_mesh_add ( out, made );
			any = true;

		} else if ( !form_rings_thin ( rings ) ) {

			in.missed++;

		}

		if ( out.corners.count ( ) > FORM_CORNERS_MOST )
			return false;

	}

	return any;

}

bool models::ifc_triangles ( const ifc_scene& in, int32_t part, form_mesh& out, stock::list < int32_t >& faces ) {

	const record_file& file = in.file;
	int32_t held = records_link_at ( file, part, 0 );
	stock::list < form_point > points;
	stock::list < form_point > normals;
	stock::list < int32_t > picks;
	int32_t index = -1;
	int32_t thin = 0;

	for ( int32_t k = 0; k < 2; k++ )
		for ( int32_t row = records_inside ( file, k ? records_value ( file, part, 1 ) : records_value ( file, held, 0 ) ); row != RECORDS_NONE; row = file.values [ row ].next ) {

			int32_t x = records_inside ( file, row );
			int32_t y = x != RECORDS_NONE ? file.values [ x ].next : RECORDS_NONE;
			int32_t z = y != RECORDS_NONE ? file.values [ y ].next : RECORDS_NONE;

			( k ? normals : points ).push ( { records_real ( file, x, 0.0 ), records_real ( file, y, 0.0 ), records_real ( file, z, 0.0 ) } );

		}

	for ( int32_t at = records_inside ( file, records_value ( file, part, 4 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
		picks.push ( static_cast < int32_t > ( stock::clamp ( records_real ( file, at, 0.0 ), 0.0, 2.0e9 ) ) );

	for ( int32_t row = records_inside ( file, records_value ( file, part, 3 ) ); row != RECORDS_NONE; row = file.values [ row ].next ) {

		form_corner corners [ 3 ];
		int32_t many = 0;
		bool fine = true;
		bool faced = normals.count ( ) == points.count ( );

		index++;

		for ( int32_t at = records_inside ( file, row ); at != RECORDS_NONE && many < 3; at = file.values [ at ].next, many++ ) {

			int32_t one = static_cast < int32_t > ( stock::clamp ( records_real ( file, at, 0.0 ), 0.0, 2.0e9 ) );

			if ( !picks.empty ( ) )
				one = one >= 1 && one <= picks.count ( ) ? picks [ one - 1 ] : 0;

			fine = fine && one >= 1 && one <= points.count ( ) && form_finite ( points [ one - 1 ] );

			if ( !fine )
				break;

			corners [ many ].point = points [ one - 1 ];

			if ( faced )
				corners [ many ].normal = form_unit ( normals [ one - 1 ] );

		}

		if ( !fine || many < 3 )
			continue;

		form_point flat = form_unit ( form_cross ( form_add ( corners [ 1 ].point, corners [ 0 ].point, -1.0 ), form_add ( corners [ 2 ].point, corners [ 0 ].point, -1.0 ) ) );

		if ( form_length ( flat ) == 0.0 ) {

			thin++;

			continue;

		}

		if ( out.corners.count ( ) > FORM_CORNERS_MOST )
			return false;

		for ( form_corner& one : corners ) {

			if ( !faced || form_length ( one.normal ) == 0.0 )
				one.normal = flat;

			out.triangles.push ( out.corners.count ( ) );
			out.corners.push ( one );

		}

		faces.push ( index );

	}

	if ( thin && !in.maps.has ( part ) )
		form_sew ( out );

	return !out.triangles.empty ( );

}

bool models::ifc_polygons ( const ifc_scene& in, int32_t part, form_mesh& out, stock::list < int32_t >& faces ) {

	const record_file& file = in.file;
	int32_t held = records_link_at ( file, part, 0 );
	stock::list < form_point > points;
	stock::list < int32_t > picks;
	int32_t number = 0;

	for ( int32_t row = records_inside ( file, records_value ( file, held, 0 ) ); row != RECORDS_NONE; row = file.values [ row ].next ) {

		int32_t x = records_inside ( file, row );
		int32_t y = x != RECORDS_NONE ? file.values [ x ].next : RECORDS_NONE;
		int32_t z = y != RECORDS_NONE ? file.values [ y ].next : RECORDS_NONE;

		points.push ( { records_real ( file, x, 0.0 ), records_real ( file, y, 0.0 ), records_real ( file, z, 0.0 ) } );

	}

	for ( int32_t at = records_inside ( file, records_value ( file, part, 3 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
		picks.push ( static_cast < int32_t > ( stock::clamp ( records_real ( file, at, 0.0 ), 0.0, 2.0e9 ) ) );

	for ( int32_t at = records_inside ( file, records_value ( file, part, 2 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

		int32_t face = records_link ( file, at );
		int32_t outer = records_value ( file, face, 0 );
		int32_t inner = records_inside ( file, records_value ( file, face, 1 ) );
		stock::list < form_ring > rings;
		form_mesh made;

		for ( int32_t list = outer; list != RECORDS_NONE; list = list == outer ? inner : file.values [ list ].next ) {

			form_ring ring;

			for ( int32_t one = records_inside ( file, list ); one != RECORDS_NONE && ring.points.count ( ) < FORM_RING_MOST; one = file.values [ one ].next ) {

				int32_t index = static_cast < int32_t > ( stock::clamp ( records_real ( file, one, 0.0 ), 0.0, 2.0e9 ) );

				if ( !picks.empty ( ) )
					index = index >= 1 && index <= picks.count ( ) ? picks [ index - 1 ] : 0;

				if ( index >= 1 && index <= points.count ( ) && form_finite ( points [ index - 1 ] ) )
					ring.points.push ( points [ index - 1 ] );

			}

			if ( ring.points.count ( ) >= 3 )
				rings.push ( stock::move ( ring ) );

		}

		if ( form_face_flat ( rings, made ) )
			ifc_mesh_add ( out, made );

		while ( faces.count ( ) < out.triangles.count ( ) / 3 )
			faces.push ( number );

		number++;

		if ( out.corners.count ( ) > FORM_CORNERS_MOST )
			return false;

	}

	return !out.triangles.empty ( );

}

bool models::ifc_half ( ifc_scene& in, int32_t part, form_mesh& from ) {

	const record_file& file = in.file;
	bool agrees = !records_chosen ( file, records_value ( file, part, 1 ), "F" );
	form_frame frame = ifc_frame ( in, records_link_at ( file, records_link_at ( file, part, 0 ), 0 ) );
	carve_plane plane;
	form_mesh made;

	plane.facing = form_scaled ( frame.up, agrees ? -1.0 : 1.0 );
	plane.away = form_dot ( plane.facing, frame.origin );

	if ( !records_is ( file, part, "IFCPOLYGONALBOUNDEDHALFSPACE" ) ) {

		if ( !carve_flat ( from, plane, made ) )
			return false;

		from = stock::move ( made );

		return true;

	}

	form_frame place = ifc_frame ( in, records_link_at ( file, part, 2 ) );
	stock::list < form_ring > low;
	stock::list < form_ring > high;
	form_ring line;
	form_mesh post;
	form_mesh caps [ 2 ];
	form_mesh cutter;
	double reach = 0.0;

	if ( !ifc_line ( in, records_link_at ( file, part, 3 ), 0, line.points ) )
		return false;

	ifc_ring_close ( line );

	if ( line.points.count ( ) < 3 )
		return false;

	form_point turn;

	for ( int32_t i = 0; i < line.points.count ( ); i++ )
		turn = form_add ( turn, form_cross ( line.points [ i ], line.points [ ( i + 1 ) % line.points.count ( ) ] ) );

	for ( int32_t i = 0, j = line.points.count ( ) - 1; turn.z < 0.0 && i < j; i++, j-- )
		stock::swap ( line.points [ i ], line.points [ j ] );

	for ( const form_corner& one : from.corners )
		reach = stock::max ( reach, form_apart ( one.point, place.origin ) );

	reach = reach * 2.0 + 1.0e-6;
	low.push ( line );
	high.push ( line );

	for ( int32_t i = 0; i < line.points.count ( ); i++ ) {

		low [ 0 ].points [ i ].z = -reach;
		high [ 0 ].points [ i ].z = reach;

	}

	ifc_walls ( low, high, post );

	if ( !form_face_flat ( high, caps [ 0 ] ) || !form_face_flat ( low, caps [ 1 ] ) )
		return false;

	for ( int32_t i = 0; i + 2 < caps [ 1 ].triangles.count ( ); i += 3 )
		stock::swap ( caps [ 1 ].triangles [ i + 1 ], caps [ 1 ].triangles [ i + 2 ] );

	ifc_mesh_add ( post, caps [ 0 ] );
	ifc_mesh_add ( post, caps [ 1 ] );
	ifc_mesh_place ( post, place );
	plane.facing = form_scaled ( plane.facing, -1.0 );
	plane.away = -plane.away;

	if ( !carve_flat ( post, plane, cutter ) || !carve ( from, cutter, false, made ) )
		return false;

	from = stock::move ( made );

	return true;

}

bool models::ifc_boolean ( ifc_scene& in, int32_t part, int32_t look, int32_t depth, stock::list < ifc_solid >& out ) {

	const record_file& file = in.file;
	int32_t second = records_link_at ( file, part, 2 );
	bool takes = records_chosen ( file, records_value ( file, part, 0 ), "DIFFERENCE" );
	bool shares = records_chosen ( file, records_value ( file, part, 0 ), "INTERSECTION" );
	stock::list < ifc_solid > first;
	stock::list < ifc_solid > others;

	if ( !ifc_item ( in, records_link_at ( file, part, 1 ), look, depth + 1, first ) )
		return false;

	if ( records_is ( file, second, "IFCHALFSPACESOLID" ) || records_is ( file, second, "IFCPOLYGONALBOUNDEDHALFSPACE" ) || records_is ( file, second, "IFCBOXEDHALFSPACE" ) ) {

		for ( ifc_solid& one : first ) {

			if ( !takes || one.mesh.triangles.count ( ) / 3 > IFC_CARVED_MOST || !ifc_half ( in, second, one.mesh ) )
				in.uncut++;
			else
				one.looks.clear ( );

			out.push ( stock::move ( one ) );

		}

		return true;

	}

	if ( !ifc_item ( in, second, look, depth + 1, others ) )
		in.uncut++;

	for ( ifc_solid& one : first ) {

		for ( const ifc_solid& other : others ) {

			form_mesh made;

			if ( !takes && !shares )
				continue;

			if ( ( one.mesh.triangles.count ( ) + other.mesh.triangles.count ( ) ) / 3 > IFC_CARVED_MOST || !carve ( one.mesh, other.mesh, shares, made ) )
				in.uncut++;
			else {

				one.mesh = stock::move ( made );
				one.looks.clear ( );

			}

		}

		out.push ( stock::move ( one ) );

	}

	for ( ifc_solid& one : others )
		if ( !takes && !shares )
			out.push ( stock::move ( one ) );

	return true;

}

bool models::ifc_item ( ifc_scene& in, int32_t part, int32_t look, int32_t depth, stock::list < ifc_solid >& out ) {

	const record_file& file = in.file;
	ifc_solid made;
	bool fine = false;

	if ( part == RECORDS_NONE || depth >= IFC_DEPTH_MOST )
		return false;

	look = ifc_look ( in, part, look );
	made.look = look;

	if ( records_is ( file, part, "IFCBOOLEANRESULT" ) || records_is ( file, part, "IFCBOOLEANCLIPPINGRESULT" ) )
		return ifc_boolean ( in, part, look, depth, out );

	if ( records_is ( file, part, "IFCCSGSOLID" ) )
		return ifc_item ( in, records_link_at ( file, part, 0 ), look, depth + 1, out );

	if ( records_is ( file, part, "IFCMAPPEDITEM" ) ) {

		int32_t map = records_link_at ( file, part, 0 );
		int32_t first = out.count ( );
		form_frame frame = form_inside ( ifc_operator ( in, records_link_at ( file, part, 1 ) ), form_undone ( ifc_frame ( in, records_link_at ( file, map, 0 ) ) ) );

		for ( int32_t at = records_inside ( file, records_value ( file, records_link_at ( file, map, 1 ), 3 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			ifc_item ( in, records_link ( file, at ), look, depth + 1, out );

		for ( int32_t i = first; i < out.count ( ); i++ )
			ifc_mesh_place ( out [ i ].mesh, frame );

		return out.count ( ) > first;

	}

	if ( records_is ( file, part, "IFCFACEBASEDSURFACEMODEL" ) || records_is ( file, part, "IFCSHELLBASEDSURFACEMODEL" ) ) {

		for ( int32_t at = records_inside ( file, records_value ( file, part, 0 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			fine = ifc_shell ( in, records_link ( file, at ), made.mesh ) || fine;

	} else if ( records_is ( file, part, "IFCFACETEDBREP" ) || records_is ( file, part, "IFCFACETEDBREPWITHVOIDS" ) ) {

		fine = ifc_shell ( in, records_link_at ( file, part, 0 ), made.mesh );

		for ( int32_t at = records_inside ( file, records_value ( file, part, 1 ) ); at != RECORDS_NONE; at = file.values [ at ].next )
			ifc_shell ( in, records_link ( file, at ), made.mesh );

		form_sew ( made.mesh );

	} else if ( records_is ( file, part, "IFCEXTRUDEDAREASOLID" ) || records_is ( file, part, "IFCEXTRUDEDAREASOLIDTAPERED" ) ) {

		fine = ifc_drawn ( in, part, made.mesh );

	} else if ( records_is ( file, part, "IFCREVOLVEDAREASOLID" ) ) {

		fine = ifc_turned ( in, part, made.mesh );

	} else if ( records_is ( file, part, "IFCSWEPTDISKSOLID" ) || records_is ( file, part, "IFCSWEPTDISKSOLIDPOLYGONAL" ) ) {

		fine = ifc_pipe ( in, part, made.mesh );

	} else if ( records_is ( file, part, "IFCTRIANGULATEDFACESET" ) ) {

		fine = ifc_triangles ( in, part, made.mesh, made.faces );

	} else if ( records_is ( file, part, "IFCPOLYGONALFACESET" ) ) {

		fine = ifc_polygons ( in, part, made.mesh, made.faces );

		if ( !in.maps.has ( part ) )
			form_sew ( made.mesh );

	} else if ( records_is ( file, part, "IFCBLOCK" ) ) {

		stock::list < form_ring > rings [ 2 ];
		double sizes [ 3 ] = { records_real_at ( file, part, 1, 0.0 ), records_real_at ( file, part, 2, 0.0 ), records_real_at ( file, part, 3, 0.0 ) };

		fine = sizes [ 0 ] > 0.0 && sizes [ 1 ] > 0.0 && sizes [ 2 ] > 0.0;

		for ( int32_t k = 0; k < 2 && fine; k++ ) {

			form_ring ring;

			ring.points.push ( { 0.0, 0.0, k ? sizes [ 2 ] : 0.0 } );
			ring.points.push ( { sizes [ 0 ], 0.0, k ? sizes [ 2 ] : 0.0 } );
			ring.points.push ( { sizes [ 0 ], sizes [ 1 ], k ? sizes [ 2 ] : 0.0 } );
			ring.points.push ( { 0.0, sizes [ 1 ], k ? sizes [ 2 ] : 0.0 } );
			rings [ k ].push ( stock::move ( ring ) );

		}

		if ( fine ) {

			form_point under [ 4 ];

			for ( int32_t i = 0; i < 4; i++ )
				under [ i ] = rings [ 0 ] [ 0 ].points [ 3 - i ];

			ifc_walls ( rings [ 0 ], rings [ 1 ], made.mesh );
			ifc_mesh_flat ( made.mesh, rings [ 1 ] [ 0 ].points.data ( ), 4 );
			ifc_mesh_flat ( made.mesh, under, 4 );
			ifc_mesh_place ( made.mesh, ifc_frame ( in, records_link_at ( file, part, 0 ) ) );

		}

	}

	if ( !fine ) {

		in.missed++;

		return false;

	}

	ifc_colored ( in, part, made );
	out.push ( stock::move ( made ) );

	return true;

}

bool models::ifc_shape ( ifc_scene& in, int32_t product, int32_t look, stock::list < ifc_solid >& out ) {

	const record_file& file = in.file;
	int32_t shape = records_link_at ( file, product, 6 );
	bool named = false;

	for ( int32_t round = 0; round < 2; round++ )
		for ( int32_t at = records_inside ( file, records_value ( file, shape, 2 ) ); at != RECORDS_NONE; at = file.values [ at ].next ) {

			int32_t one = records_link ( file, at );
			stock::text kind = records_text ( file, records_value ( file, one, 1 ) );
			bool body = stock::equal_folded ( kind.get ( ), "Body" ) || stock::equal_folded ( kind.get ( ), "Facetation" ) || stock::equal_folded ( kind.get ( ), "Tessellation" );
			bool other = kind.empty ( ) || stock::equal_folded ( kind.get ( ), "Surface" ) || stock::equal_folded ( kind.get ( ), "Body-Fallback" );

			if ( round == 0 ? !body : named || !other )
				continue;

			if ( named )
				continue;

			named = round == 0;

			for ( int32_t item = records_inside ( file, records_value ( file, one, 3 ) ); item != RECORDS_NONE; item = file.values [ item ].next )
				ifc_item ( in, records_link ( file, item ), look, 0, out );

		}

	return !out.empty ( );

}

bool models::ifc_hidden ( const ifc_scene& in, int32_t product ) {

	const char* kinds [ 7 ] = { "IFCOPENINGELEMENT", "IFCOPENINGSTANDARDCASE", "IFCSPACE", "IFCANNOTATION", "IFCGRID", "IFCVIRTUALELEMENT", "IFCZONE" };

	for ( const char* kind : kinds )
		if ( records_is ( in.file, product, kind ) )
			return true;

	return false;

}

bool models::ifc_product ( ifc_scene& in, int32_t product, int32_t parent, int32_t depth ) {

	const record_file& file = in.file;

	if ( in.placed.has ( product ) || depth >= IFC_DEPTH_MOST )
		return true;

	in.placed.set ( product, true );

	if ( ifc_hidden ( in, product ) )
		return true;

	if ( in.weave.pieces.count ( ) >= FORM_PIECES_MOST ) {

		in.why = stock::text ( "it holds more parts than Lathe takes" );

		return false;

	}

	form_piece piece;
	stock::list < ifc_solid > solids;
	const int32_t* coat = in.coats.find ( product );
	int32_t place = records_link_at ( file, product, 5 );
	int32_t index = in.weave.pieces.count ( );

	piece.name = records_text ( file, records_value ( file, product, 2 ) );
	piece.parent = parent;

	if ( records_is ( file, place, "IFCLOCALPLACEMENT" ) )
		piece.frame = ifc_place ( in, place, 0 );
	else if ( parent >= 0 )
		piece.frame = in.weave.pieces [ parent ].frame;

	if ( piece.name.empty ( ) ) {

		stock::text kind = stock::text ( file.letters + file.parts [ product ].place, file.parts [ product ].size );

		piece.name = kind.size ( ) > 3 ? kind.part ( 3, kind.size ( ) - 3 ) : kind;

	}

	if ( ifc_shape ( in, product, coat ? *coat : 0, solids ) ) {

		const stock::list < int32_t >* openings = in.openings.find ( product );
		form_frame back = form_undone ( piece.frame );
		form_shape shape;

		for ( int32_t i = 0; openings && i < openings->count ( ); i++ ) {

			int32_t opening = ( *openings ) [ i ];
			stock::list < ifc_solid > holes;
			form_frame frame = form_inside ( back, ifc_place ( in, records_link_at ( file, opening, 5 ), 0 ) );

			if ( !ifc_shape ( in, opening, 0, holes ) ) {

				in.uncut++;

				continue;

			}

			for ( ifc_solid& hole : holes ) {

				ifc_mesh_place ( hole.mesh, frame );

				for ( ifc_solid& one : solids ) {

					form_mesh made;

					if ( ( one.mesh.triangles.count ( ) + hole.mesh.triangles.count ( ) ) / 3 > IFC_CARVED_MOST || !carve ( one.mesh, hole.mesh, false, made ) )
						in.uncut++;
					else {

						one.mesh = stock::move ( made );
						one.looks.clear ( );

					}

				}

			}

		}

		for ( const ifc_solid& one : solids ) {

			if ( one.mesh.triangles.empty ( ) )
				continue;

			if ( !ifc_solid_add ( in, shape, one ) ) {

				in.why = stock::text ( "it holds more faces than Lathe takes" );

				return false;

			}

			in.faces += one.mesh.triangles.count ( ) / 3;

		}

		in.sheets += form_sheets ( shape, 0, 0 );

		if ( !shape.triangles.empty ( ) ) {

			piece.shape = in.weave.shapes.count ( );
			in.weave.shapes.push ( stock::move ( shape ) );

		}

	}

	in.weave.pieces.push ( piece );

	const stock::list < int32_t >* inside = in.inside.find ( product );

	for ( int32_t i = 0; inside && i < inside->count ( ); i++ )
		if ( !ifc_product ( in, ( *inside ) [ i ], index, depth + 1 ) )
			return false;

	return true;

}