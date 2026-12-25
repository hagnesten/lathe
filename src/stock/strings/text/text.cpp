#include "stock/strings/text/text.h"
#include "stock/strings/utf/utf.h"
#include "stock/characters/casing/casing.h"
#include "stock/characters/composing/composing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/check/check.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

int32_t stock::length ( const char* letters ) {

	int32_t count = 0;

	while ( letters && letters [ count ] )
		count++;

	return count;

}

bool stock::equal ( const char* a, const char* b ) {

	int32_t at = 0;

	while ( a [ at ] && a [ at ] == b [ at ] )
		at++;

	return a [ at ] == b [ at ];

}

bool stock::starts ( const char* letters, const char* head ) {

	int32_t at = 0;

	while ( head [ at ] && letters [ at ] == head [ at ] )
		at++;

	return head [ at ] == 0;

}

char stock::lower ( char letter ) {

	return letter >= 'A' && letter <= 'Z' ? static_cast < char > ( letter + 32 ) : letter;

}

char stock::upper ( char letter ) {

	return letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 32 ) : letter;

}

bool stock::contains_folded ( const char* letters, const char* part ) {

	if ( !part || !part [ 0 ] )
		return true;

	if ( !letters )
		return false;

	text whole;
	text sought;

	if ( !text_is_plain ( part ) ) {

		whole = text_composed ( letters );
		sought = text_composed ( part );
		letters = whole.get ( );
		part = sought.get ( );

	}

	for ( int32_t from = 0; letters [ from ]; from++ ) {

		int32_t at = from;
		int32_t to = 0;

		while ( part [ to ] && letters [ at ] ) {

			uint32_t left = 0;
			uint32_t right = 0;
			int32_t used = utf8_read ( letters + at, UTF_LONGEST, left );
			int32_t taken = utf8_read ( part + to, UTF_LONGEST, right );

			if ( character_fold ( left ) != character_fold ( right ) )
				break;

			at += used;
			to += taken;

		}

		if ( !part [ to ] )
			return true;

	}

	return false;

}

bool stock::equal_folded ( const char* a, const char* b ) {

	if ( !a || !b )
		return a == b;

	int32_t at = 0;

	while ( a [ at ] && lower ( a [ at ] ) == lower ( b [ at ] ) )
		at++;

	return lower ( a [ at ] ) == lower ( b [ at ] );

}

stock::text::text ( const char* from ) {

	set ( from, length ( from ) );

}

stock::text::text ( const char* from, int32_t amount ) {

	set ( from, amount );

}

stock::text::text ( const text& other ) {

	set ( other.letters, other.used );

}

stock::text::text ( text&& other ) : letters ( other.letters ), used ( other.used ) {

	other.letters = nullptr;
	other.used = 0;

}

stock::text::~text ( ) {

	release ( letters );

}

stock::text& stock::text::operator = ( const text& other ) {

	if ( this != &other )
		set ( other.letters, other.used );

	return *this;

}

stock::text& stock::text::operator = ( text&& other ) {

	if ( this != &other ) {

		release ( letters );
		letters = other.letters;
		used = other.used;
		other.letters = nullptr;
		other.used = 0;

	}

	return *this;

}

const char* stock::text::get ( ) const {

	return letters ? letters : "";

}

int32_t stock::text::size ( ) const {

	return used;

}

bool stock::text::empty ( ) const {

	return used == 0;

}

char stock::text::operator [ ] ( int32_t at ) const {

	LATHE_CHECK ( at >= 0 && at < used );

	return letters [ at ];

}

bool stock::text::operator == ( const text& other ) const {

	return used == other.used && bytes_equal ( get ( ), other.get ( ), used );

}

bool stock::text::operator == ( const char* other ) const {

	return equal ( get ( ), other ? other : "" );

}

bool stock::text::operator != ( const text& other ) const {

	return !( *this == other );

}

bool stock::text::operator != ( const char* other ) const {

	return !( *this == other );

}

bool stock::text::operator < ( const text& other ) const {

	int32_t order = bytes_compare ( get ( ), other.get ( ), min ( used, other.used ) );

	return order < 0 || ( order == 0 && used < other.used );

}

bool stock::text::starts ( const char* head ) const {

	return stock::starts ( get ( ), head );

}

bool stock::text::ends ( const char* tail ) const {

	int32_t amount = length ( tail );

	return amount <= used && bytes_equal ( get ( ) + used - amount, tail, amount );

}

int32_t stock::text::find ( const char* part, int32_t from ) const {

	int32_t amount = length ( part );

	for ( int32_t at = max ( from, 0 ); at + amount <= used; at++ )
		if ( bytes_equal ( letters + at, part, amount ) )
			return at;

	return -1;

}

int32_t stock::text::find_last ( char letter ) const {

	for ( int32_t at = used - 1; at >= 0; at-- )
		if ( letters [ at ] == letter )
			return at;

	return -1;

}

stock::text stock::text::part ( int32_t from, int32_t amount ) const {

	int32_t first = clamp ( from, 0, used );
	int32_t taken = clamp ( amount, 0, used - first );

	return text ( get ( ) + first, taken );

}

void stock::text::set ( const char* from, int32_t amount ) {

	char* made = nullptr;

	if ( amount > 0 ) {

		made = static_cast < char* > ( allocate ( static_cast < int64_t > ( amount ) + 1, memory_tag::TEXT ) );
		bytes_copy ( made, from, amount );
		made [ amount ] = 0;

	}

	release ( letters );
	letters = made;
	used = amount > 0 ? amount : 0;

}