#include "image/luminaire/luminaire.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/parsing/parsing.h"

bool image::luminaire_fail ( luminaire& out, const char* why ) {

	out = luminaire ( );
	out.problem = stock::text ( why );

	return false;

}

stock::text image::luminaire_line ( luminaire_reader& from ) {

	int32_t start = from.at;

	while ( from.at < from.size && from.letters [ from.at ] != '\n' && from.letters [ from.at ] != '\r' )
		from.at++;

	stock::text line ( from.letters + start, from.at - start );

	from.at++;

	return line;

}

bool image::luminaire_numbers ( luminaire_reader& from, int32_t count, stock::list < float >& out ) {

	out.clear ( );

	while ( out.count ( ) < count ) {

		while ( from.at < from.size && ( from.letters [ from.at ] == ' ' || from.letters [ from.at ] == ',' || ( from.letters [ from.at ] >= '\t' && from.letters [ from.at ] <= '\r' ) ) )
			from.at++;

		float value = 0.0f;
		stock::scanned read = stock::scan_real ( from.letters + from.at, stock::max ( from.size - from.at, 0 ), value );

		if ( !read.fine || !stock::is_finite ( value ) )
			return false;

		out.push ( value );
		from.at += read.used;

	}

	return true;

}

bool image::luminaire_rises ( const stock::list < float >& angles ) {

	for ( int32_t i = 1; i < angles.count ( ); i++ )
		if ( !( angles [ i ] > angles [ i - 1 ] ) )
			return false;

	return true;

}

bool image::luminaire_tilts ( luminaire_reader& from, luminaire& out ) {

	stock::list < float > numbers;

	if ( !luminaire_numbers ( from, 2, numbers ) || !( numbers [ 1 ] >= 1.0f && numbers [ 1 ] <= LUMINAIRE_ANGLES_MOST ) )
		return false;

	int32_t count = static_cast < int32_t > ( numbers [ 1 ] );

	return luminaire_numbers ( from, count, out.tilts ) && luminaire_numbers ( from, count, out.shares ) && luminaire_rises ( out.tilts );

}

bool image::luminaire_spans ( const luminaire& from ) {

	float first = from.around [ 0 ];
	float last = from.around.back ( );
	float top = from.kind == LUMINAIRE_ACROSS ? 180.0f : 90.0f;

	if ( from.kind != LUMINAIRE_DOWN )
		return from.down [ 0 ] >= -top && from.down.back ( ) <= top && first >= top - 270.0f && last <= 270.0f - top;

	if ( from.down [ 0 ] < 0.0f || from.down.back ( ) > 180.0f )
		return false;

	return ( first == 0.0f && ( last == 0.0f || last == 90.0f || last == 180.0f || last == 360.0f ) ) || ( first == 90.0f && last == 270.0f );

}

bool image::luminaire_read ( const char* letters, int32_t size, luminaire& out ) {

	luminaire_reader from;
	stock::list < float > numbers;
	stock::text line;

	from.letters = letters;
	from.size = size;
	out = luminaire ( );

	while ( from.at < size && !line.starts ( "TILT=" ) )
		line = luminaire_line ( from );

	if ( !line.starts ( "TILT=" ) )
		return luminaire_fail ( out, "it has no TILT line, so it is not an IES light profile" );

	if ( line.starts ( "TILT=INCLUDE" ) && !luminaire_tilts ( from, out ) )
		return luminaire_fail ( out, "its table of tilts is broken" );

	if ( !luminaire_numbers ( from, LUMINAIRE_NUMBERS, numbers ) )
		return luminaire_fail ( out, "the 13 numbers after its TILT line are not all there" );

	float strength = numbers [ 2 ] * numbers [ 10 ];

	if ( !( numbers [ 3 ] >= 2.0f && numbers [ 3 ] <= LUMINAIRE_ANGLES_MOST && numbers [ 4 ] >= 1.0f && numbers [ 4 ] <= LUMINAIRE_ANGLES_MOST ) )
		return luminaire_fail ( out, "it needs 2 to 2048 vertical and 1 to 2048 horizontal angles" );

	if ( numbers [ 5 ] != 1.0f && numbers [ 5 ] != 2.0f && numbers [ 5 ] != 3.0f )
		return luminaire_fail ( out, "its angles are not of type A, B or C" );

	out.kind = static_cast < int32_t > ( numbers [ 5 ] );

	int32_t downs = static_cast < int32_t > ( numbers [ 3 ] );
	int32_t arounds = static_cast < int32_t > ( numbers [ 4 ] );

	if ( !luminaire_numbers ( from, downs, out.down ) || !luminaire_numbers ( from, arounds, out.around ) || !luminaire_numbers ( from, downs * arounds, out.candelas ) )
		return luminaire_fail ( out, "it ends before its last angle or candela" );

	if ( !luminaire_rises ( out.down ) || !luminaire_rises ( out.around ) )
		return luminaire_fail ( out, "its angles do not rise" );

	if ( !luminaire_spans ( out ) )
		return luminaire_fail ( out, out.kind == LUMINAIRE_DOWN ? "its vertical angles must lie from 0 to 180, and its horizontal angles go from 0 to 0, 90, 180 or 360, or from 90 to 270" : "its vertical or horizontal angles are out of range for type A or B" );

	for ( float& one : out.candelas ) {

		one = stock::max ( one * strength, 0.0f );
		out.peak = stock::max ( out.peak, one );

	}

	if ( !( out.peak > 0.0f ) || !stock::is_finite ( out.peak ) )
		return luminaire_fail ( out, "it gives no light in any direction" );

	return true;

}

float image::luminaire_between ( const stock::list < float >& angles, float angle, int32_t& below ) {

	below = 0;

	if ( angles.count ( ) < 2 )
		return 0.0f;

	while ( below + 2 < angles.count ( ) && angles [ below + 1 ] <= angle )
		below++;

	return stock::clamp ( ( angle - angles [ below ] ) / ( angles [ below + 1 ] - angles [ below ] ), 0.0f, 1.0f );

}

float image::luminaire_measured ( const luminaire& from, float row_angle, float turn_angle ) {

	int32_t downs = from.down.count ( );
	int32_t row = 0;
	int32_t turn = 0;
	float lower = luminaire_between ( from.down, row_angle, row );
	float further = luminaire_between ( from.around, turn_angle, turn );
	const float* near = from.candelas.data ( ) + turn * downs + row;
	const float* far = turn + 1 < from.around.count ( ) ? near + downs : near;

	return ( near [ 0 ] + ( near [ 1 ] - near [ 0 ] ) * lower ) * ( 1.0f - further ) + ( far [ 0 ] + ( far [ 1 ] - far [ 0 ] ) * lower ) * further;

}

float image::luminaire_candelas ( const luminaire& from, float down, float around ) {

	if ( from.kind != LUMINAIRE_DOWN )
		return luminaire_aimed ( from, down, around );

	float last = from.around.back ( );

	if ( down < from.down [ 0 ] || down > from.down.back ( ) )
		return 0.0f;

	if ( last == 270.0f && ( around < 90.0f || around > 270.0f ) )
		around = around < 90.0f ? 180.0f - around : 540.0f - around;

	if ( last <= 180.0f && around > 180.0f )
		around = 360.0f - around;

	if ( last == 90.0f && around > 90.0f )
		around = 180.0f - around;

	return luminaire_measured ( from, down, around );

}

float image::luminaire_aimed ( const luminaire& from, float down, float around ) {

	const float turn = stock::pi_float / 180.0f;
	float ahead = stock::cos ( down * turn );
	float right = stock::sin ( down * turn ) * stock::cos ( around * turn );
	float up = stock::sin ( down * turn ) * stock::sin ( around * turn );
	bool tipped = from.kind == LUMINAIRE_ACROSS;
	float vertical = ( tipped ? stock::atan2 ( up, ahead ) : stock::asin ( stock::clamp ( up, -1.0f, 1.0f ) ) ) / turn;
	float horizontal = ( tipped ? stock::asin ( stock::clamp ( right, -1.0f, 1.0f ) ) : stock::atan2 ( right, ahead ) ) / turn;

	if ( from.down [ 0 ] == 0.0f )
		vertical = stock::abs ( vertical );

	if ( from.around [ 0 ] == 0.0f )
		horizontal = stock::abs ( horizontal );

	if ( vertical < from.down [ 0 ] || vertical > from.down.back ( ) || horizontal < from.around [ 0 ] || horizontal > from.around.back ( ) )
		return 0.0f;

	return luminaire_measured ( from, vertical, horizontal );

}

float image::luminaire_tilted ( const stock::list < float >& tilts, const stock::list < float >& shares, float degrees ) {

	int32_t at = 0;

	if ( tilts.empty ( ) )
		return 1.0f;

	float share = luminaire_between ( tilts, degrees, at );

	return tilts.count ( ) < 2 ? shares [ 0 ] : shares [ at ] + ( shares [ at + 1 ] - shares [ at ] ) * share;

}
bool image::luminaire_picture ( const luminaire& from, int32_t side, picture& out ) {

	if ( from.candelas.empty ( ) || !out.create ( side, side, layout::RGBA32F ) )
		return false;

	out.srgb = false;

	for ( int32_t y = 0; y < side; y++ ) {

		float fall = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( side ) * stock::pi_float;

		for ( int32_t x = 0; x < side; x++ ) {

			float turn = ( ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( side ) - 0.5f ) * 2.0f * stock::pi_float;
			float ahead = stock::sin ( fall ) * stock::cos ( turn );
			float right = stock::sin ( fall ) * stock::sin ( turn );
			float around = stock::atan2 ( stock::cos ( fall ), right ) * 180.0f / stock::pi_float;
			float share = luminaire_candelas ( from, stock::acos ( stock::clamp ( ahead, -1.0f, 1.0f ) ) * 180.0f / stock::pi_float, around < 0.0f ? around + 360.0f : around ) / from.peak;
			const float color [ 4 ] = { share, share, share, 1.0f };

			out.write ( x, y, color );

		}

	}

	return true;

}

float image::luminaire_mean ( const picture& from, bool ahead ) {

	double sum = 0.0;
	double whole = 0.0;

	for ( int32_t y = 0; y < from.height; y++ ) {

		double wide = stock::sin ( ( y + 0.5 ) / from.height * stock::pi );

		for ( int32_t x = 0; x < from.width; x++ ) {

			float color [ 4 ];

			whole += wide;

			if ( ahead && ( x < from.width / 4 || x >= from.width - from.width / 4 ) )
				continue;

			from.read ( x, y, color );
			sum += wide * static_cast < double > ( color [ 0 ] );

		}

	}

	return static_cast < float > ( sum / whole );

}