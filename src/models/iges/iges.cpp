#include "models/iges/iges.h"
#include "models/forms/sewing/sewing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool models::iges_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return iges_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool models::iges_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	iges_scene in;
	float gray [ 4 ] = { 0.6f, 0.6f, 0.6f, 1.0f };
	form_shape loose;
	form_piece whole;

	out = model ( );

	if ( !iges_lines ( bytes, size, in, why ) )
		return false;

	form_look ( in.weave, stock::text ( "Plain" ), gray );
	iges_reach ( in );
	whole.name = stock::text ( "Surfaces" );

	for ( int32_t i = 0; i < in.entities.count ( ); i++ ) {

		const iges_entity one = in.entities [ i ];
		bool fine = true;

		if ( !iges_shown ( in, i, true ) )
			continue;

		if ( one.type == 408 ) {

			fine = iges_copy ( in, i, -1, form_frame ( ), 0 );

		} else if ( one.type == 186 ) {

			form_shape shape;
			form_piece piece;

			fine = iges_add ( in, i, 0, shape );
			piece.name = one.label.empty ( ) ? stock::text ( "Solid" ) : one.label;

			if ( fine && !shape.triangles.empty ( ) && in.weave.pieces.count ( ) < FORM_PIECES_MOST ) {

				piece.shape = in.weave.shapes.count ( );
				in.weave.shapes.push ( stock::move ( shape ) );
				in.weave.pieces.push ( piece );

			}

		} else {

			fine = iges_add ( in, i, 0, loose );

		}

		if ( !fine ) {

			why = in.why.empty ( ) ? stock::text ( "it holds more faces than Lathe takes" ) : in.why;

			return false;

		}

	}

	if ( !loose.triangles.empty ( ) ) {

		whole.shape = in.weave.shapes.count ( );
		in.weave.shapes.push ( stock::move ( loose ) );
		in.weave.pieces.push ( whole );

	}

	if ( in.faces == 0 ) {

		why = stock::text ( in.missed > 0 ? "none of its surfaces could be built" : "it holds no surfaces, only lines or notes" );

		return false;

	}

	for ( const form_shape& one : in.weave.shapes )
		in.sheets += form_sheets ( one, 0, 0 );

	if ( form_build ( in.weave, out, why ) ) {

		out.remark = form_told ( in.sheets, in.missed, 0 );

		return gather_finish ( out, why );

	}

	out = model ( );

	return false;

}

int32_t models::iges_field ( const char* line, int32_t index ) {

	int32_t value = 0;
	bool under = false;

	for ( int32_t i = index * 8; i < index * 8 + 8; i++ ) {

		under = under || line [ i ] == '-';

		if ( line [ i ] >= '0' && line [ i ] <= '9' )
			value = value * 10 + ( line [ i ] - '0' );

	}

	return under ? -value : value;

}

bool models::iges_number ( const char* letters, int32_t size, double& out ) {

	int32_t at = 0;
	int32_t digits = 0;
	int32_t scale = 0;
	bool after = false;
	bool under = size > 0 && letters [ 0 ] == '-';
	double whole = 0.0;

	at += size > 0 && ( letters [ 0 ] == '-' || letters [ 0 ] == '+' ) ? 1 : 0;

	for ( ; at < size; at++ ) {

		if ( letters [ at ] == '.' && !after ) {

			after = true;

			continue;

		}

		if ( letters [ at ] < '0' || letters [ at ] > '9' )
			break;

		whole = whole * 10.0 + ( letters [ at ] - '0' );
		scale -= after ? 1 : 0;
		digits++;

	}

	if ( digits == 0 || digits > 200 )
		return false;

	if ( at < size && ( letters [ at ] == 'E' || letters [ at ] == 'D' || letters [ at ] == 'e' || letters [ at ] == 'd' ) ) {

		int32_t raised = 0;

		at++;

		bool less = at < size && letters [ at ] == '-';

		at += at < size && ( letters [ at ] == '-' || letters [ at ] == '+' ) ? 1 : 0;

		for ( ; at < size && letters [ at ] >= '0' && letters [ at ] <= '9'; at++ )
			raised = stock::min ( raised * 10 + ( letters [ at ] - '0' ), 999 );

		scale += less ? -raised : raised;

	}

	double power = 1.0;

	for ( int32_t i = 0; i < stock::min ( stock::abs ( scale ), 300 ); i++ )
		power *= 10.0;

	out = ( scale < 0 ? whole / power : whole * power ) * ( under ? -1.0 : 1.0 );

	return at == size && out > -1.0e300 && out < 1.0e300;

}

void models::iges_split ( iges_scene& in, const stock::list < char >& from, char comma, char end, int32_t& first, int32_t& count ) {

	int32_t at = 0;

	first = in.values.count ( );

	while ( at < from.count ( ) && in.values.count ( ) < IGES_VALUES_MOST ) {

		iges_value made;
		int32_t digits = 0;
		int32_t start = 0;

		while ( at < from.count ( ) && from [ at ] == ' ' )
			at++;

		start = at;

		while ( at < from.count ( ) && from [ at ] >= '0' && from [ at ] <= '9' && at - start < 9 )
			digits = digits * 10 + ( from [ at++ ] - '0' );

		if ( at < from.count ( ) && at > start && from [ at ] == 'H' && digits <= from.count ( ) - at - 1 ) {

			made.place = in.letters.count ( );
			made.size = digits;
			at++;

			for ( int32_t i = 0; i < digits; i++ )
				in.letters.push ( from [ at + i ] );

			at += digits;

		} else {

			char word [ 64 ] = { };
			int32_t size = 0;

			at = start;

			while ( at < from.count ( ) && from [ at ] != comma && from [ at ] != end ) {

				if ( from [ at ] != ' ' && size < 63 )
					word [ size++ ] = from [ at ];

				at++;

			}

			iges_number ( word, size, made.number );

		}

		while ( at < from.count ( ) && from [ at ] != comma && from [ at ] != end )
			at++;

		in.values.push ( made );

		if ( at < from.count ( ) && from [ at ] == end )
			break;

		at++;

	}

	count = in.values.count ( ) - first;

}

void models::iges_unit ( iges_scene& in, int32_t first, int32_t count ) {

	const double sizes [ 12 ] = { 0.0, 0.0254, 0.001, 0.0, 0.3048, 1609.344, 1.0, 1000.0, 0.0000254, 0.000001, 0.01, 0.0000000254 };
	const char* names [ 9 ] = { "IN", "MM", "FT", "MI", "M", "KM", "MIL", "UM", "CM" };
	const double named [ 9 ] = { 0.0254, 0.001, 0.3048, 1609.344, 1.0, 1000.0, 0.0000254, 0.000001, 0.01 };
	double flag = count > 13 && in.values [ first + 13 ].size < 0 ? in.values [ first + 13 ].number : 0.0;
	int32_t code = flag >= 1.0 && flag <= 11.0 ? static_cast < int32_t > ( flag ) : 0;

	in.weave.unit = sizes [ code ] > 0.0 ? sizes [ code ] : 0.0254;

	if ( code != 3 || count < 15 || in.values [ first + 14 ].size <= 0 )
		return;

	stock::text name = stock::text ( in.letters.data ( ) + in.values [ first + 14 ].place, in.values [ first + 14 ].size );

	for ( int32_t i = 0; i < 9; i++ )
		if ( stock::equal_folded ( name.get ( ), names [ i ] ) )
			in.weave.unit = named [ i ];

}

bool models::iges_lines ( const uint8_t* bytes, int64_t size, iges_scene& out, stock::text& why ) {

	stock::list < char > global;
	stock::list < int64_t > parameters;
	stock::list < char > entry;
	const char* letters = reinterpret_cast < const char* > ( bytes );
	int64_t at = 0;
	int32_t line = 0;
	bool started = false;

	while ( at < size ) {

		int64_t end = at;

		while ( end < size && letters [ end ] != '\n' && letters [ end ] != '\r' )
			end++;

		int64_t next = end;

		while ( next < size && ( letters [ next ] == '\n' || letters [ next ] == '\r' ) )
			next++;

		line++;

		char kind = end - at > IGES_DATA ? letters [ at + IGES_DATA ] : '\0';

		if ( !started && kind != 'S' ) {

			why = stock::text ( kind == 'B' || kind == 'C' ? "it is a compressed or binary IGES file; save it as plain text" : "it is not an IGES file: its first line has no S in column 73" );

			return false;

		}

		started = true;

		if ( kind == 'T' )
			break;

		if ( kind == 'G' ) {

			for ( int64_t i = at; i < at + IGES_DATA; i++ )
				global.push ( letters [ i ] );

		} else if ( kind == 'D' ) {

			for ( int64_t i = at; i < at + IGES_DATA; i++ )
				entry.push ( letters [ i ] );

		} else if ( kind == 'P' ) {

			parameters.push ( at );

		} else if ( kind != 'S' ) {

			why = stock::writer ( ).add ( "line " ).number ( line ).add ( " belongs to no section" ).take ( );

			return false;

		}

		at = next;

	}

	char comma = ',';
	char stop = ';';
	int32_t shift = 0;

	if ( global.count ( ) > 2 && global [ 0 ] == '1' && global [ 1 ] == 'H' ) {

		comma = global [ 2 ];
		shift = 3;

	}

	if ( global.count ( ) > shift + 3 && global [ shift ] == comma && global [ shift + 1 ] == '1' && global [ shift + 2 ] == 'H' )
		stop = global [ shift + 3 ];
	else if ( shift == 0 && global.count ( ) > 3 && global [ 0 ] == ',' && global [ 1 ] == '1' && global [ 2 ] == 'H' )
		stop = global [ 3 ];

	int32_t first = 0;
	int32_t count = 0;

	iges_split ( out, global, comma, stop, first, count );
	iges_unit ( out, first, count );

	for ( int32_t i = 0; i + 1 < entry.count ( ) / IGES_DATA; i += 2 ) {

		const char* rows [ 2 ] = { entry.data ( ) + i * IGES_DATA, entry.data ( ) + ( i + 1 ) * IGES_DATA };
		stock::list < char > words;
		iges_entity made;

		made.type = iges_field ( rows [ 0 ], 0 );
		made.data = iges_field ( rows [ 0 ], 1 );
		made.move = iges_field ( rows [ 0 ], 6 );
		made.status = iges_field ( rows [ 0 ], 8 );
		made.color = iges_field ( rows [ 1 ], 2 );
		made.lines = iges_field ( rows [ 1 ], 3 );
		made.form = iges_field ( rows [ 1 ], 4 );

		for ( int32_t k = 56; k < 64; k++ )
			if ( rows [ 1 ] [ k ] > ' ' && rows [ 1 ] [ k ] < 127 )
				words.push ( rows [ 1 ] [ k ] );

		made.label = stock::text ( words.data ( ), words.count ( ) );
		words.clear ( );

		for ( int32_t k = made.data - 1; k >= 0 && k < parameters.count ( ) && k < made.data - 1 + made.lines; k++ )
			for ( int32_t c = 0; c < IGES_PARAMETERS; c++ )
				words.push ( letters [ parameters [ k ] + c ] );

		iges_split ( out, words, comma, stop, made.first, made.count );
		out.entities.push ( made );

		if ( out.values.count ( ) >= IGES_VALUES_MOST ) {

			why = stock::text ( "it holds more values than Lathe reads" );

			return false;

		}

	}

	if ( out.entities.empty ( ) )
		why = stock::text ( "it holds no entities" );

	return !out.entities.empty ( );

}

int32_t models::iges_find ( const iges_scene& in, double pointer ) {

	double index = ( stock::abs ( pointer ) - 1.0 ) * 0.5;

	return pointer != 0.0 && index >= 0.0 && index < in.entities.count ( ) ? static_cast < int32_t > ( index ) : IGES_NONE;

}

double models::iges_real ( const iges_scene& in, int32_t entity, int32_t index, double fallback ) {

	if ( entity == IGES_NONE || index < 0 || index + 1 >= in.entities [ entity ].count )
		return fallback;

	const iges_value& value = in.values [ in.entities [ entity ].first + index + 1 ];

	return value.size < 0 ? value.number : fallback;

}

int32_t models::iges_whole ( const iges_scene& in, int32_t entity, int32_t index ) {

	return static_cast < int32_t > ( stock::clamp ( iges_real ( in, entity, index, 0.0 ), -1.0e8, 1.0e8 ) );

}

int32_t models::iges_link ( const iges_scene& in, int32_t entity, int32_t index ) {

	return iges_find ( in, iges_real ( in, entity, index, 0.0 ) );

}

stock::text models::iges_words ( const iges_scene& in, int32_t entity, int32_t index ) {

	if ( entity == IGES_NONE || index < 0 || index + 1 >= in.entities [ entity ].count )
		return stock::text ( );

	const iges_value& value = in.values [ in.entities [ entity ].first + index + 1 ];

	return value.size > 0 ? stock::utf8_mended ( in.letters.data ( ) + value.place, value.size ) : stock::text ( );

}

models::form_point models::iges_point ( const iges_scene& in, int32_t entity, int32_t index ) {

	return { iges_real ( in, entity, index, 0.0 ), iges_real ( in, entity, index + 1, 0.0 ), iges_real ( in, entity, index + 2, 0.0 ) };

}

models::form_frame models::iges_move ( const iges_scene& in, int32_t entity, int32_t depth ) {

	form_frame made;
	int32_t move = entity == IGES_NONE ? IGES_NONE : iges_find ( in, in.entities [ entity ].move );

	if ( move == IGES_NONE || in.entities [ move ].type != 124 || depth >= IGES_DEPTH_MOST )
		return made;

	made.along = { iges_real ( in, move, 0, 1.0 ), iges_real ( in, move, 4, 0.0 ), iges_real ( in, move, 8, 0.0 ) };
	made.across = { iges_real ( in, move, 1, 0.0 ), iges_real ( in, move, 5, 1.0 ), iges_real ( in, move, 9, 0.0 ) };
	made.up = { iges_real ( in, move, 2, 0.0 ), iges_real ( in, move, 6, 0.0 ), iges_real ( in, move, 10, 1.0 ) };
	made.origin = { iges_real ( in, move, 3, 0.0 ), iges_real ( in, move, 7, 0.0 ), iges_real ( in, move, 11, 0.0 ) };

	return form_inside ( iges_move ( in, move, depth + 1 ), made );

}

void models::iges_curve_move ( form_curve& curve, const form_frame& frame ) {

	curve.frame = form_inside ( frame, curve.frame );

	for ( form_point& pole : curve.spline.poles )
		pole = form_placed ( frame, pole );

}

bool models::iges_curve_conic ( const iges_scene& in, int32_t entity, form_curve& out, double& first, double& last ) {

	double a = iges_real ( in, entity, 0, 0.0 );
	double b = iges_real ( in, entity, 1, 0.0 );
	double c = iges_real ( in, entity, 2, 0.0 );
	double d = iges_real ( in, entity, 3, 0.0 );
	double e = iges_real ( in, entity, 4, 0.0 );
	double f = iges_real ( in, entity, 5, 0.0 );
	double z = iges_real ( in, entity, 6, 0.0 );
	form_point ends [ 2 ] = { { iges_real ( in, entity, 7, 0.0 ), iges_real ( in, entity, 8, 0.0 ), z }, { iges_real ( in, entity, 9, 0.0 ), iges_real ( in, entity, 10, 0.0 ), z } };
	double whole = 4.0 * a * c - b * b;

	if ( !( whole > 1.0e-12 * ( a * a + c * c ) ) )
		return false;

	double x = ( b * e - 2.0 * c * d ) / whole;
	double y = ( b * d - 2.0 * a * e ) / whole;
	double level = -( f + ( d * x + e * y ) * 0.5 );
	double turn = stock::atan2 ( b, a - c ) * 0.5;
	double near = stock::cos ( turn );
	double far = stock::sin ( turn );
	double wide = level / ( a * near * near + b * near * far + c * far * far );
	double tall = level / ( a * far * far - b * near * far + c * near * near );

	if ( !( wide > 0.0 && tall > 0.0 && wide < 1.0e30 && tall < 1.0e30 ) )
		return false;

	out.kind = form_curve_kind::ELLIPSE;
	out.frame = form_axes ( { x, y, z }, { 0.0, 0.0, 1.0 }, { near, far, 0.0 } );
	out.wide = stock::sqrt ( wide );
	out.tall = stock::sqrt ( tall );
	first = form_curve_find ( out, ends [ 0 ] );
	last = form_curve_find ( out, ends [ 1 ] );

	if ( last <= first + 1.0e-9 )
		last += FORM_WHOLE_TURN;

	return true;

}

bool models::iges_curve_pieces ( const iges_scene& in, int32_t entity, form_curve& out ) {

	int32_t pieces = iges_whole ( in, entity, 3 );
	int32_t base = 4 + pieces + 1;

	if ( pieces < 1 || pieces > FORM_POLES_MOST / 4 || in.entities [ entity ].count < base + pieces * 12 )
		return false;

	out.kind = form_curve_kind::SPLINE;
	out.spline.degree = 3;
	out.spline.knots.push ( iges_real ( in, entity, 4, 0.0 ) );

	for ( int32_t i = 0; i < pieces; i++ ) {

		double from = iges_real ( in, entity, 4 + i, 0.0 );
		double to = iges_real ( in, entity, 5 + i, 0.0 );
		double span = to - from;
		double poles [ 3 ] [ 4 ] = { };

		for ( int32_t k = 0; k < 3; k++ ) {

			double terms [ 4 ] = { };

			for ( int32_t t = 0; t < 4; t++ )
				terms [ t ] = iges_real ( in, entity, base + i * 12 + k * 4 + t, 0.0 );

			poles [ k ] [ 0 ] = terms [ 0 ];
			poles [ k ] [ 1 ] = terms [ 0 ] + terms [ 1 ] * span / 3.0;
			poles [ k ] [ 2 ] = terms [ 0 ] + ( 2.0 * terms [ 1 ] * span + terms [ 2 ] * span * span ) / 3.0;
			poles [ k ] [ 3 ] = terms [ 0 ] + terms [ 1 ] * span + terms [ 2 ] * span * span + terms [ 3 ] * span * span * span;

		}

		for ( int32_t t = i == 0 ? 0 : 1; t < 4; t++ )
			out.spline.poles.push ( { poles [ 0 ] [ t ], poles [ 1 ] [ t ], poles [ 2 ] [ t ] } );

		for ( int32_t t = 0; t < 3; t++ )
			out.spline.knots.push ( from );

	}

	for ( int32_t t = 0; t < 4; t++ )
		out.spline.knots.push ( iges_real ( in, entity, 4 + pieces, 0.0 ) );

	return true;

}

bool models::iges_curve ( const iges_scene& in, int32_t entity, form_curve& out, double& first, double& last ) {

	if ( entity == IGES_NONE )
		return false;

	const iges_entity& one = in.entities [ entity ];

	first = 0.0;
	last = 1.0;

	if ( one.type == 100 ) {

		double z = iges_real ( in, entity, 0, 0.0 );
		form_point middle = { iges_real ( in, entity, 1, 0.0 ), iges_real ( in, entity, 2, 0.0 ), z };
		form_point from = { iges_real ( in, entity, 3, 0.0 ), iges_real ( in, entity, 4, 0.0 ), z };
		form_point to = { iges_real ( in, entity, 5, 0.0 ), iges_real ( in, entity, 6, 0.0 ), z };

		out.kind = form_curve_kind::ELLIPSE;
		out.frame.origin = middle;
		out.wide = form_apart ( from, middle );
		out.tall = out.wide;

		if ( !form_curve_fine ( out ) )
			return false;

		first = form_curve_find ( out, from );
		last = form_curve_find ( out, to );

		if ( last <= first + 1.0e-9 )
			last += FORM_WHOLE_TURN;

	} else if ( one.type == 104 ) {

		if ( !iges_curve_conic ( in, entity, out, first, last ) )
			return false;

	} else if ( one.type == 110 ) {

		form_point from = iges_point ( in, entity, 0 );
		form_point way = form_add ( iges_point ( in, entity, 3 ), from, -1.0 );

		out.frame.origin = from;
		out.frame.along = form_unit ( way );
		out.wide = form_length ( way );

		if ( !( out.wide > 0.0 ) )
			return false;

	} else if ( one.type == 106 ) {

		int32_t kind = iges_whole ( in, entity, 0 );
		int32_t count = iges_whole ( in, entity, 1 );
		int32_t step = kind == 1 ? 2 : kind == 2 ? 3 : 6;
		int32_t base = kind == 1 ? 3 : 2;

		if ( kind < 1 || kind > 3 || count < 2 || count > in.entities [ entity ].count / step )
			return false;

		out.kind = form_curve_kind::CHAIN;

		for ( int32_t i = 0; i < count; i++ ) {

			form_point point = iges_point ( in, entity, base + i * step );

			if ( kind == 1 )
				point.z = iges_real ( in, entity, 2, 0.0 );

			out.spline.poles.push ( point );

		}

		last = count - 1;

	} else if ( one.type == 112 ) {

		if ( !iges_curve_pieces ( in, entity, out ) || !form_curve_fine ( out ) )
			return false;

		form_curve_range ( out, first, last );

	} else if ( one.type == 126 ) {

		int32_t top = iges_whole ( in, entity, 0 );
		int32_t degree = iges_whole ( in, entity, 1 );
		int32_t knots = top + degree + 2;

		if ( top < 1 || degree < 1 || degree > FORM_DEGREE_MOST || top >= FORM_POLES_MOST || one.count < 7 + knots + ( top + 1 ) * 4 )
			return false;

		out.kind = form_curve_kind::SPLINE;
		out.spline.degree = degree;

		for ( int32_t i = 0; i < knots; i++ )
			out.spline.knots.push ( iges_real ( in, entity, 6 + i, 0.0 ) );

		for ( int32_t i = 0; i <= top; i++ ) {

			out.spline.weights.push ( iges_real ( in, entity, 6 + knots + i, 1.0 ) );
			out.spline.poles.push ( iges_point ( in, entity, 6 + knots + top + 1 + i * 3 ) );

		}

		if ( !form_curve_fine ( out ) )
			return false;

		first = iges_real ( in, entity, 6 + knots + ( top + 1 ) * 4, 0.0 );
		last = iges_real ( in, entity, 7 + knots + ( top + 1 ) * 4, 0.0 );

		double low = 0.0;
		double high = 0.0;

		form_curve_range ( out, low, high );

		if ( !( first < last && first >= low - 1.0e-9 && last <= high + 1.0e-9 ) ) {

			first = low;
			last = high;

		}

	} else {

		return false;

	}

	iges_curve_move ( out, iges_move ( in, entity, 0 ) );

	return form_curve_fine ( out );

}

bool models::iges_walk ( const iges_scene& in, int32_t entity, int32_t depth, stock::list < form_point >& out ) {

	form_curve curve;
	double first = 0.0;
	double last = 0.0;

	if ( entity == IGES_NONE || depth >= IGES_DEPTH_MOST || out.count ( ) > FORM_RING_MOST )
		return false;

	if ( in.entities [ entity ].type != 102 ) {

		if ( !iges_curve ( in, entity, curve, first, last ) )
			return false;

		form_curve_walk ( curve, first, last, in.reach, out );

		return true;

	}

	form_frame frame = iges_move ( in, entity, 0 );
	int32_t count = stock::min ( iges_whole ( in, entity, 0 ), in.entities [ entity ].count );
	int32_t from = out.count ( );
	bool any = false;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t piece = iges_link ( in, entity, i + 1 );

		if ( piece != IGES_NONE && ( in.entities [ piece ].type == 116 || in.entities [ piece ].type == 132 ) )
			continue;

		if ( !iges_walk ( in, piece, depth + 1, out ) )
			return false;

		any = true;

	}

	for ( int32_t i = from; i < out.count ( ); i++ )
		out [ i ] = form_placed ( frame, out [ i ] );

	return any;

}

void models::iges_surface_move ( form_surface& surface, const form_frame& frame ) {

	surface.frame = form_inside ( frame, surface.frame );
	surface.draw = form_turned ( frame, surface.draw );
	iges_curve_move ( surface.curve, frame );

	for ( form_point& pole : surface.poles )
		pole = form_placed ( frame, pole );

}

bool models::iges_surface ( const iges_scene& in, int32_t entity, form_surface& out ) {

	if ( entity == IGES_NONE )
		return false;

	const iges_entity& one = in.entities [ entity ];

	if ( one.type == 108 ) {

		form_point facing = iges_point ( in, entity, 0 );
		double size = form_dot ( facing, facing );

		if ( !( size > 0.0 ) )
			return false;

		out.frame = form_axes ( form_scaled ( facing, iges_real ( in, entity, 3, 0.0 ) / size ), facing, form_side_of ( form_unit ( facing ) ) );

	} else if ( one.type == 120 ) {

		int32_t axis = iges_link ( in, entity, 0 );
		double first = 0.0;
		double last = 0.0;

		if ( axis == IGES_NONE || in.entities [ axis ].type != 110 || !iges_curve ( in, iges_link ( in, entity, 1 ), out.curve, first, last ) )
			return false;

		form_frame moved = iges_move ( in, axis, 0 );
		form_point from = form_placed ( moved, iges_point ( in, axis, 0 ) );
		form_point to = form_placed ( moved, iges_point ( in, axis, 3 ) );

		out.kind = form_surface_kind::SPUN;
		out.frame = form_axes ( from, form_add ( to, from, -1.0 ), form_side_of ( form_unit ( form_add ( to, from, -1.0 ) ) ) );

	} else if ( one.type == 122 ) {

		double first = 0.0;
		double last = 0.0;

		if ( !iges_curve ( in, iges_link ( in, entity, 0 ), out.curve, first, last ) )
			return false;

		out.kind = form_surface_kind::DRAWN;
		out.draw = form_add ( iges_point ( in, entity, 1 ), form_curve_at ( out.curve, first ), -1.0 );

	} else if ( one.type == 128 ) {

		int32_t tops [ 2 ] = { iges_whole ( in, entity, 0 ), iges_whole ( in, entity, 1 ) };
		int32_t base = 9;

		out.kind = form_surface_kind::SPLINE;

		for ( int32_t side = 0; side < 2; side++ ) {

			out.degrees [ side ] = iges_whole ( in, entity, 2 + side );
			out.counts [ side ] = tops [ side ] + 1;

			if ( tops [ side ] < 1 || tops [ side ] >= FORM_POLES_MOST || out.degrees [ side ] < 1 || out.degrees [ side ] > FORM_DEGREE_MOST )
				return false;

		}

		int64_t poles = static_cast < int64_t > ( out.counts [ 0 ] ) * out.counts [ 1 ];

		if ( poles > FORM_POLES_MOST || one.count < base + out.counts [ 0 ] + out.degrees [ 0 ] + out.counts [ 1 ] + out.degrees [ 1 ] + 2 + poles * 4 )
			return false;

		for ( int32_t side = 0; side < 2; side++ )
			for ( int32_t i = 0; i < out.counts [ side ] + out.degrees [ side ] + 1; i++ )
				out.knots [ side ].push ( iges_real ( in, entity, base++, 0.0 ) );

		for ( int32_t i = 0; i < out.counts [ 0 ]; i++ )
			for ( int32_t j = 0; j < out.counts [ 1 ]; j++ ) {

				int32_t index = j * out.counts [ 0 ] + i;

				out.weights.push ( iges_real ( in, entity, base + index, 1.0 ) );
				out.poles.push ( iges_point ( in, entity, base + static_cast < int32_t > ( poles ) + index * 3 ) );

			}

	} else if ( one.type >= 190 && one.type <= 198 && one.type % 2 == 0 ) {

		int32_t point = iges_link ( in, entity, 0 );
		int32_t shift = one.type == 192 || one.type == 196 ? 1 : one.type == 190 ? 0 : 2;
		int32_t axis = one.type == 196 ? iges_link ( in, entity, 2 ) : iges_link ( in, entity, 1 );
		int32_t side = one.type == 196 ? iges_link ( in, entity, 3 ) : iges_link ( in, entity, 2 + shift );
		form_point up = { 0.0, 0.0, 1.0 };
		int32_t size = one.type == 196 ? 1 : 2;

		if ( point == IGES_NONE || in.entities [ point ].type != 116 )
			return false;

		if ( axis != IGES_NONE && in.entities [ axis ].type == 123 )
			up = iges_point ( in, axis, 0 );

		out.frame = form_axes ( form_placed ( iges_move ( in, point, 0 ), iges_point ( in, point, 0 ) ), up, side != IGES_NONE && in.entities [ side ].type == 123 ? iges_point ( in, side, 0 ) : form_side_of ( form_unit ( up ) ) );
		out.kind = one.type == 190 ? form_surface_kind::PLANE : one.type == 192 ? form_surface_kind::CYLINDER : one.type == 194 ? form_surface_kind::CONE : one.type == 196 ? form_surface_kind::SPHERE : form_surface_kind::TORUS;
		out.wide = one.type == 190 ? 1.0 : iges_real ( in, entity, size, 0.0 );
		out.tall = one.type == 194 ? iges_real ( in, entity, 3, 0.0 ) * FORM_WHOLE_TURN / 360.0 : one.type == 198 ? iges_real ( in, entity, 3, 0.0 ) : 0.0;

	} else {

		return false;

	}

	iges_surface_move ( out, iges_move ( in, entity, 0 ) );

	return form_surface_ready ( out );

}

bool models::iges_surface_limits ( const iges_scene& in, int32_t entity, const form_surface& surface, form_ring& out ) {

	const iges_entity& one = in.entities [ entity ];
	double lows [ 2 ] = { surface.lows [ 0 ], surface.lows [ 1 ] };
	double highs [ 2 ] = { surface.highs [ 0 ], surface.highs [ 1 ] };
	form_curve curve;

	if ( one.type == 128 ) {

		int64_t used = 9 + surface.knots [ 0 ].count ( ) + surface.knots [ 1 ].count ( ) + surface.poles.count ( ) * 4ll;

		for ( int32_t side = 0; side < 2 && used + 4 < one.count; side++ ) {

			double low = iges_real ( in, entity, static_cast < int32_t > ( used ) + side * 2, lows [ side ] );
			double high = iges_real ( in, entity, static_cast < int32_t > ( used ) + side * 2 + 1, highs [ side ] );

			if ( low < high && low >= lows [ side ] && high <= highs [ side ] ) {

				lows [ side ] = low;
				highs [ side ] = high;

			}

		}

	} else if ( one.type == 122 ) {

		if ( !iges_curve ( in, iges_link ( in, entity, 0 ), curve, lows [ 0 ], highs [ 0 ] ) )
			return false;

		lows [ 1 ] = 0.0;
		highs [ 1 ] = 1.0;

	} else if ( one.type == 120 ) {

		if ( !iges_curve ( in, iges_link ( in, entity, 1 ), curve, lows [ 1 ], highs [ 1 ] ) )
			return false;

		lows [ 0 ] = iges_real ( in, entity, 2, 0.0 );
		highs [ 0 ] = iges_real ( in, entity, 3, FORM_WHOLE_TURN );

		if ( !( stock::abs ( lows [ 0 ] ) < 100.0 && highs [ 0 ] > lows [ 0 ] && highs [ 0 ] - lows [ 0 ] <= FORM_WHOLE_TURN * 1.001 ) )
			return false;

	} else {

		return false;

	}

	form_facing state;
	form_spot corners [ 4 ] = { { lows [ 0 ], lows [ 1 ] }, { highs [ 0 ], lows [ 1 ] }, { highs [ 0 ], highs [ 1 ] }, { lows [ 0 ], highs [ 1 ] } };

	state.surface = &surface;
	state.reach = stock::max ( in.reach, surface.size * FORM_ROUND_SHARE );

	for ( int32_t i = 0; i < 4; i++ ) {

		form_touch touch;

		form_surface_at ( surface, corners [ i ], touch );
		out.spots.push ( corners [ i ] );
		out.points.push ( touch.point );
		form_seam ( state, corners [ i ], corners [ ( i + 1 ) % 4 ], out );

	}

	return true;

}

bool models::iges_boundary ( const iges_scene& in, int32_t entity, const form_surface& surface, form_ring& out ) {

	if ( entity == IGES_NONE )
		return false;

	const iges_entity& one = in.entities [ entity ];

	if ( one.type == 141 ) {

		int32_t count = stock::min ( iges_whole ( in, entity, 3 ), one.count );
		int32_t at = 4;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t from = out.points.count ( );
			int32_t inner = stock::clamp ( iges_whole ( in, entity, at + 2 ), 0, one.count );

			if ( !iges_walk ( in, iges_link ( in, entity, at ), 0, out.points ) )
				return false;

			if ( iges_whole ( in, entity, at + 1 ) == 2 )
				for ( int32_t a = from, b = out.points.count ( ) - 1; a < b; a++, b-- )
					stock::swap ( out.points [ a ], out.points [ b ] );

			at += 3 + inner;

		}

		return out.points.count ( ) >= 3;

	}

	if ( one.type != 142 )
		return iges_walk ( in, entity, 0, out.points );

	if ( iges_walk ( in, iges_link ( in, entity, 3 ), 0, out.points ) )
		return out.points.count ( ) >= 3;

	out.points.clear ( );

	if ( surface.kind != form_surface_kind::SPLINE || !iges_walk ( in, iges_link ( in, entity, 2 ), 0, out.points ) )
		return false;

	stock::list < form_point > flat = out.points;
	form_facing state;
	form_ring made;

	state.surface = &surface;
	state.reach = stock::max ( in.reach, surface.size * FORM_ROUND_SHARE );

	for ( int32_t i = 0; i < flat.count ( ) && made.points.count ( ) < FORM_RING_MOST; i++ ) {

		form_spot at = { flat [ i ].x, flat [ i ].y };
		form_touch touch;

		form_surface_at ( surface, at, touch );
		made.points.push ( touch.point );

		if ( i + 1 < flat.count ( ) )
			form_seam ( state, at, { flat [ i + 1 ].x, flat [ i + 1 ].y }, made );

	}

	out.points = stock::move ( made.points );

	return out.points.count ( ) >= 3;

}

int32_t models::iges_look ( iges_scene& in, int32_t entity, int32_t fallback ) {

	const uint8_t plain [ 9 ] [ 3 ] = { { 153, 153, 153 }, { 0, 0, 0 }, { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 }, { 255, 255, 0 }, { 255, 0, 255 }, { 0, 255, 255 }, { 255, 255, 255 } };
	int32_t code = in.entities [ entity ].color;
	float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	stock::text name;

	if ( code == 0 || code > 8 )
		return fallback;

	if ( code > 0 ) {

		for ( int32_t k = 0; k < 3; k++ )
			color [ k ] = static_cast < float > ( plain [ code ] [ k ] ) / 255.0f;

	} else {

		int32_t held = iges_find ( in, code );

		if ( held == IGES_NONE || in.entities [ held ].type != 314 )
			return fallback;

		for ( int32_t k = 0; k < 3; k++ )
			color [ k ] = static_cast < float > ( stock::round ( stock::clamp ( iges_real ( in, held, k, 60.0 ), 0.0, 100.0 ) * 2.55 ) / 255.0 );

		name = iges_words ( in, held, 3 );

	}

	return form_look ( in.weave, name, color );

}

void models::iges_reach ( iges_scene& in ) {

	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };

	for ( int32_t i = 0; i < in.entities.count ( ); i++ ) {

		int32_t type = in.entities [ i ].type;
		form_curve curve;
		double first = 0.0;
		double last = 0.0;

		if ( ( type != 100 && type != 110 && type != 126 ) || !iges_curve ( in, i, curve, first, last ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			form_point at = form_curve_at ( curve, first + ( last - first ) * k * 0.5 );

			low = { stock::min ( low.x, at.x ), stock::min ( low.y, at.y ), stock::min ( low.z, at.z ) };
			high = { stock::max ( high.x, at.x ), stock::max ( high.y, at.y ), stock::max ( high.z, at.z ) };

		}

	}

	in.reach = low.x <= high.x ? stock::max ( form_apart ( low, high ) * FORM_REACH_SHARE, FORM_REACH_LEAST ) : FORM_REACH_LEAST;

}

bool models::iges_loop ( const iges_scene& in, int32_t entity, form_ring& out ) {

	if ( entity == IGES_NONE || in.entities [ entity ].type != 508 )
		return false;

	int32_t count = stock::min ( iges_whole ( in, entity, 0 ), in.entities [ entity ].count );
	int32_t at = 1;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t list = iges_link ( in, entity, at + 1 );
		int32_t index = iges_whole ( in, entity, at + 2 );
		int32_t from = out.points.count ( );
		int32_t extra = stock::clamp ( iges_whole ( in, entity, at + 4 ), 0, in.entities [ entity ].count );

		if ( iges_whole ( in, entity, at ) == 0 ) {

			if ( list == IGES_NONE || in.entities [ list ].type != 504 || index < 1 || index > in.entities [ list ].count || !iges_walk ( in, iges_link ( in, list, 1 + ( index - 1 ) * 5 ), 0, out.points ) )
				return false;

			if ( iges_whole ( in, entity, at + 3 ) != 1 )
				for ( int32_t a = from, b = out.points.count ( ) - 1; a < b; a++, b-- )
					stock::swap ( out.points [ a ], out.points [ b ] );

			out.points.pop ( );

		}

		at += 5 + extra * 2;

	}

	return true;

}

bool models::iges_face ( iges_scene& in, int32_t entity, int32_t look, bool turned, form_shape& shape ) {

	const iges_entity& one = in.entities [ entity ];
	int32_t type = one.type;
	int32_t base = type == 510 || type == 144 ? iges_link ( in, entity, 0 ) : type == 143 ? iges_link ( in, entity, 1 ) : entity;
	form_surface surface;
	stock::list < form_ring > rings;
	form_mesh mesh;
	bool fine = iges_surface ( in, base, surface );

	look = iges_look ( in, entity, look );

	if ( fine && type == 510 ) {

		int32_t count = stock::min ( iges_whole ( in, entity, 1 ), one.count );

		for ( int32_t i = 0; i < count && fine; i++ ) {

			form_ring ring;

			fine = iges_loop ( in, iges_link ( in, entity, 3 + i ), ring );

			if ( fine && !ring.points.empty ( ) )
				rings.push ( stock::move ( ring ) );

		}

	} else if ( fine && ( type == 143 || type == 144 ) ) {

		bool natural = type == 144 && iges_whole ( in, entity, 1 ) == 0;
		int32_t count = type == 144 ? stock::min ( iges_whole ( in, entity, 2 ) + 1, one.count ) : stock::min ( iges_whole ( in, entity, 2 ), one.count );

		for ( int32_t i = 0; i < count && fine; i++ ) {

			form_ring ring;

			if ( i == 0 && natural )
				fine = iges_surface_limits ( in, base, surface, ring );
			else
				fine = iges_boundary ( in, iges_link ( in, entity, 3 + i ), surface, ring );

			rings.push ( stock::move ( ring ) );

		}

	} else if ( fine ) {

		form_ring ring;

		fine = iges_surface_limits ( in, base, surface, ring );
		rings.push ( stock::move ( ring ) );

	}

	fine = fine && form_face ( surface, rings, turned, type == 510 ? 1 : 0, in.reach, mesh );

	if ( !fine ) {

		in.missed++;

		return true;

	}

	in.faces++;

	return form_shape_add ( in.weave, shape, mesh, look );

}

bool models::iges_shell ( iges_scene& in, int32_t entity, int32_t look, bool turned, form_shape& shape ) {

	if ( entity == IGES_NONE || in.entities [ entity ].type != 514 )
		return true;

	int32_t count = stock::min ( iges_whole ( in, entity, 0 ), in.entities [ entity ].count );

	look = iges_look ( in, entity, look );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t face = iges_link ( in, entity, 1 + i * 2 );

		if ( face != IGES_NONE && in.entities [ face ].type == 510 && !iges_face ( in, face, look, turned != ( iges_whole ( in, entity, 2 + i * 2 ) == 0 ), shape ) )
			return false;

	}

	return true;

}

bool models::iges_shown ( const iges_scene& in, int32_t entity, bool alone ) {

	int32_t type = in.entities [ entity ].type;
	int32_t status = in.entities [ entity ].status;
	bool known = type == 120 || type == 122 || type == 128 || type == 143 || type == 144 || type == 186 || type == 408;

	return known && status / 1000000 % 100 == 0 && ( !alone || status / 10000 % 100 == 0 || status / 10000 % 100 == 2 );

}

bool models::iges_add ( iges_scene& in, int32_t entity, int32_t look, form_shape& shape ) {

	if ( in.entities [ entity ].type != 186 )
		return iges_face ( in, entity, look, false, shape );

	int32_t count = stock::min ( iges_whole ( in, entity, 2 ), in.entities [ entity ].count );

	look = iges_look ( in, entity, look );

	if ( !iges_shell ( in, iges_link ( in, entity, 0 ), look, iges_whole ( in, entity, 1 ) == 0, shape ) )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( !iges_shell ( in, iges_link ( in, entity, 3 + i * 2 ), look, iges_whole ( in, entity, 4 + i * 2 ) == 0, shape ) )
			return false;

	return true;

}

bool models::iges_copy ( iges_scene& in, int32_t entity, int32_t parent, const form_frame& frame, int32_t depth ) {

	int32_t held = iges_link ( in, entity, 0 );
	form_frame place;
	form_piece piece;

	if ( held == IGES_NONE || in.entities [ held ].type != 308 )
		return true;

	if ( depth >= IGES_DEPTH_MOST || in.weave.pieces.count ( ) >= FORM_PIECES_MOST ) {

		in.why = stock::text ( depth >= IGES_DEPTH_MOST ? "its groups lie inside each other too deeply, or in a circle" : "it places more parts than Lathe takes" );

		return false;

	}

	double scale = iges_real ( in, entity, 4, 1.0 );

	scale = scale > 0.0 ? scale : 1.0;
	place.origin = iges_point ( in, entity, 1 );
	place.along.x = scale;
	place.across.y = scale;
	place.up.z = scale;
	piece.frame = form_inside ( frame, form_inside ( iges_move ( in, entity, 0 ), place ) );
	piece.parent = parent;
	piece.name = iges_words ( in, held, 1 );

	int32_t index = in.weave.pieces.count ( );
	int32_t count = stock::min ( iges_whole ( in, held, 2 ), in.entities [ held ].count );
	int32_t look = iges_look ( in, entity, 0 );
	int64_t key = ( static_cast < int64_t > ( held ) << 32 ) | look;
	const int32_t* known = in.shapes.find ( key );
	int32_t made = known ? *known : IGES_NONE;
	bool ready = known != nullptr;
	form_shape shape;

	in.weave.pieces.push ( piece );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t one = iges_link ( in, held, 3 + i );

		if ( one == IGES_NONE || !iges_shown ( in, one, false ) )
			continue;

		if ( in.entities [ one ].type == 408 ) {

			if ( !iges_copy ( in, one, index, piece.frame, depth + 1 ) )
				return false;

		} else if ( !ready && !iges_add ( in, one, look, shape ) ) {

			return false;

		}

	}

	if ( !ready && !shape.triangles.empty ( ) ) {

		made = in.weave.shapes.count ( );
		in.weave.shapes.push ( stock::move ( shape ) );

	}

	in.shapes.set ( key, made );
	in.weave.pieces [ index ].shape = made;

	return true;

}