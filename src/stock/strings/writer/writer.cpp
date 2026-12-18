#include "stock/strings/writer/writer.h"
#include "stock/strings/utf/utf.h"
#include "stock/numbers/printing/printing.h"

stock::writer& stock::writer::add ( const char* from ) {

	return add ( from, length ( from ) );

}

stock::writer& stock::writer::add ( const char* from, int32_t amount ) {

	letters.add ( from, amount );
	seal ( );

	return *this;

}

stock::writer& stock::writer::add ( const text& from ) {

	return add ( from.get ( ), from.size ( ) );

}

stock::writer& stock::writer::letter ( char one ) {

	letters.push ( one );
	seal ( );

	return *this;

}

stock::writer& stock::writer::repeat ( char one, int32_t times ) {

	for ( int32_t i = 0; i < times; i++ )
		letters.push ( one );

	seal ( );

	return *this;

}

stock::writer& stock::writer::number ( int64_t value ) {

	if ( value < 0 ) {

		letters.push ( '-' );

		return natural ( 0 - static_cast < uint64_t > ( value ) );

	}

	return natural ( static_cast < uint64_t > ( value ) );

}

stock::writer& stock::writer::natural ( uint64_t value ) {

	char digits [ 20 ];
	int32_t count = 0;

	for ( uint64_t left = value; left > 0 || count == 0; left /= 10 )
		digits [ count++ ] = static_cast < char > ( '0' + left % 10 );

	while ( count > 0 )
		letters.push ( digits [ --count ] );

	seal ( );

	return *this;

}

stock::writer& stock::writer::padded ( int64_t value, int32_t width, char fill ) {

	writer made;

	made.number ( value );
	repeat ( fill, width - made.size ( ) );

	return add ( made.get ( ), made.size ( ) );

}

stock::writer& stock::writer::hex ( uint64_t value, int32_t digits ) {

	const char* marks = "0123456789abcdef";
	int32_t count = digits > 0 ? digits : 1;

	while ( digits <= 0 && count < 16 && ( value >> ( count * 4 ) ) != 0 )
		count++;

	for ( int32_t i = count - 1; i >= 0; i-- )
		letters.push ( marks [ ( value >> ( i * 4 ) ) & 15 ] );

	seal ( );

	return *this;

}

stock::writer& stock::writer::bytes ( int64_t count ) {

	const char* units [ 4 ] = { " KB", " MB", " GB", " TB" };

	if ( count < 1024 && count > -1024 )
		return number ( count ).add ( " B" );

	double value = static_cast < double > ( count ) / 1024.0;
	int32_t unit = 0;

	while ( ( value >= 1024.0 || value <= -1024.0 ) && unit < 3 ) {

		value /= 1024.0;
		unit++;

	}

	double size = value < 0.0 ? -value : value;

	return fixed ( value, size < 10.0 ? 1 : 0 ).add ( units [ unit ] );

}

stock::writer& stock::writer::duration ( double seconds ) {

	if ( seconds != seconds || seconds < 0.0 )
		seconds = 0.0;

	if ( seconds < 1.0 ) {

		int64_t whole = static_cast < int64_t > ( seconds * 1000.0 + 0.5 );

		if ( whole < 1000 )
			return number ( whole ).add ( " ms" );

	}

	if ( seconds < 60.0 )
		return fixed ( seconds, seconds < 10.0 ? 1 : 0 ).add ( " s" );

	int64_t whole = static_cast < int64_t > ( seconds + 0.5 );

	return number ( whole / 60 ).add ( " min " ).number ( whole % 60 ).add ( " s" );

}

stock::writer& stock::writer::fixed ( double value, int32_t decimals ) {

	if ( value != value )
		return add ( "nan" );

	if ( value < 0 ) {

		letters.push ( '-' );
		value = -value;

	}

	if ( value > 1.8e19 )
		return add ( "inf" );

	int32_t places = decimals < 0 ? 0 : decimals > 18 ? 18 : decimals;
	uint64_t scale = 1;

	for ( int32_t i = 0; i < places; i++ )
		scale *= 10;

	uint64_t whole = static_cast < uint64_t > ( value );
	double rest = ( value - static_cast < double > ( whole ) ) * static_cast < double > ( scale );
	uint64_t part = static_cast < uint64_t > ( rest );
	double left = rest - static_cast < double > ( part );

	if ( left > 0.5 || ( left == 0.5 && ( part & 1 ) != 0 ) )
		part++;

	if ( part >= scale ) {

		part -= scale;
		whole++;

	}

	natural ( whole );

	if ( places > 0 ) {

		writer digits;

		digits.natural ( part );
		letters.push ( '.' );
		repeat ( '0', places - digits.size ( ) );
		add ( digits.get ( ), digits.size ( ) );

	}

	return *this;

}

stock::writer& stock::writer::real ( double value ) {

	char made [ PRINT_REAL_ROOM ];

	return add ( made, print_real ( value, made ) );

}

stock::writer& stock::writer::real ( float value ) {

	char made [ PRINT_REAL_ROOM ];

	return add ( made, print_real ( value, made ) );

}

stock::writer& stock::writer::code ( uint32_t point ) {

	char bytes [ 4 ];

	return add ( bytes, utf8_write ( point, bytes ) );

}

const char* stock::writer::get ( ) const {

	return letters.data ( ) ? letters.data ( ) : "";

}

int32_t stock::writer::size ( ) const {

	return letters.count ( );

}

bool stock::writer::empty ( ) const {

	return letters.empty ( );

}

void stock::writer::clear ( ) {

	letters.clear ( );
	seal ( );

}

void stock::writer::seal ( ) {

	letters.reserve ( letters.count ( ) + 1 );
	letters.data ( ) [ letters.count ( ) ] = 0;

}

stock::text stock::writer::take ( ) const {

	return text ( get ( ), size ( ) );

}