#include "models/records/records.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool models::records_read ( const uint8_t* bytes, int64_t size, record_file& out, stock::text& why ) {

	record_reader from;
	bool data = false;

	out.letters = reinterpret_cast < const char* > ( bytes );
	out.size = size;
	from.into = &out;

	if ( size >= 3 && bytes [ 0 ] == 0xef && bytes [ 1 ] == 0xbb && bytes [ 2 ] == 0xbf )
		from.at = 3;

	bool fine = records_word ( from, "ISO-10303-21" ) && records_take ( from, ';' );

	if ( !fine ) {

		why = stock::text ( "it does not start with ISO-10303-21, as STEP and IFC files do" );

		return false;

	}

	while ( fine && from.at < size ) {

		records_skip ( from );

		if ( from.at >= size || records_word ( from, "END-ISO-10303-21" ) )
			break;

		if ( records_word ( from, "ENDSEC" ) ) {

			data = false;
			fine = records_take ( from, ';' ) || records_fail ( from, "a section's end has no semicolon" );

		} else if ( !data && records_word ( from, "DATA" ) ) {

			int32_t about = RECORDS_NONE;

			data = true;
			records_skip ( from );

			if ( from.at < size && out.letters [ from.at ] == '(' )
				fine = records_values ( from, about );

			fine = fine && ( records_take ( from, ';' ) || records_fail ( from, "the data section's start has no semicolon" ) );

		} else if ( !data && records_word ( from, "HEADER" ) ) {

			fine = records_take ( from, ';' ) || records_fail ( from, "the header's start has no semicolon" );

		} else if ( data ) {

			fine = records_line ( from );

		} else {

			int32_t part = RECORDS_NONE;

			fine = records_part ( from, 0, part ) && ( records_take ( from, ';' ) || records_fail ( from, "a header line has no semicolon" ) );

		}

	}

	if ( !fine )
		why = from.why;
	else if ( out.named.empty ( ) )
		why = stock::text ( "it holds no records" );

	return fine && !out.named.empty ( );

}

bool models::records_fail ( record_reader& from, const char* what ) {

	int64_t line = 1;

	for ( int64_t i = 0; i < from.at && i < from.into->size; i++ )
		line += from.into->letters [ i ] == '\n' ? 1 : 0;

	if ( from.why.empty ( ) )
		from.why = stock::writer ( ).add ( "line " ).number ( line ).add ( ": " ).add ( what ).take ( );

	return false;

}

void models::records_skip ( record_reader& from ) {

	const char* letters = from.into->letters;
	int64_t size = from.into->size;

	while ( from.at < size ) {

		if ( static_cast < uint8_t > ( letters [ from.at ] ) <= ' ' ) {

			from.at++;

		} else if ( letters [ from.at ] == '/' && from.at + 1 < size && letters [ from.at + 1 ] == '*' ) {

			from.at += 2;

			while ( from.at < size && !( letters [ from.at ] == '*' && from.at + 1 < size && letters [ from.at + 1 ] == '/' ) )
				from.at++;

			from.at = stock::min ( from.at + 2, size );

		} else {

			return;

		}

	}

}

bool models::records_take ( record_reader& from, char letter ) {

	records_skip ( from );

	if ( from.at >= from.into->size || from.into->letters [ from.at ] != letter )
		return false;

	from.at++;

	return true;

}

bool models::records_word ( record_reader& from, const char* word ) {

	records_skip ( from );

	int64_t at = from.at;

	for ( ; *word; word++, at++ )
		if ( at >= from.into->size || from.into->letters [ at ] != *word )
			return false;

	if ( at < from.into->size ) {

		char next = from.into->letters [ at ];

		if ( ( next >= 'A' && next <= 'Z' ) || ( next >= '0' && next <= '9' ) || next == '_' )
			return false;

	}

	from.at = at;

	return true;

}

bool models::records_name ( record_reader& from, int64_t& place, int32_t& size ) {

	records_skip ( from );
	place = from.at;

	while ( from.at < from.into->size && from.at - place < 256 ) {

		char one = from.into->letters [ from.at ];

		if ( !( ( one >= 'A' && one <= 'Z' ) || ( one >= 'a' && one <= 'z' ) || ( one >= '0' && one <= '9' ) || one == '_' || one == '!' || one == '-' ) )
			break;

		from.at++;

	}

	size = static_cast < int32_t > ( from.at - place );

	return size > 0;

}

bool models::records_id ( record_reader& from, int64_t& out ) {

	int64_t first = from.at;

	out = 0;

	while ( from.at < from.into->size && from.into->letters [ from.at ] >= '0' && from.into->letters [ from.at ] <= '9' ) {

		if ( from.at - first >= 18 )
			return false;

		out = out * 10 + ( from.into->letters [ from.at++ ] - '0' );

	}

	return from.at > first;

}

bool models::records_number ( record_reader& from, double& out ) {

	const char* letters = from.into->letters;
	int64_t size = from.into->size;
	bool under = from.at < size && letters [ from.at ] == '-';
	int32_t digits = 0;
	int32_t scale = 0;
	uint64_t whole = 0;

	if ( from.at < size && ( letters [ from.at ] == '-' || letters [ from.at ] == '+' ) )
		from.at++;

	for ( bool after = false; from.at < size; from.at++ ) {

		char one = letters [ from.at ];

		if ( one == '.' && !after ) {

			after = true;

			continue;

		}

		if ( one < '0' || one > '9' )
			break;

		digits++;

		if ( whole < 100000000000000000ull ) {

			whole = whole * 10 + static_cast < uint64_t > ( one - '0' );
			scale -= after ? 1 : 0;

		} else {

			scale += after ? 0 : 1;

		}

	}

	if ( digits == 0 )
		return false;

	if ( from.at < size && ( letters [ from.at ] == 'E' || letters [ from.at ] == 'e' ) ) {

		int32_t raised = 0;

		from.at++;

		bool less = from.at < size && letters [ from.at ] == '-';

		if ( from.at < size && ( letters [ from.at ] == '-' || letters [ from.at ] == '+' ) )
			from.at++;

		for ( ; from.at < size && letters [ from.at ] >= '0' && letters [ from.at ] <= '9'; from.at++ )
			raised = stock::min ( raised * 10 + ( letters [ from.at ] - '0' ), 9999 );

		scale += less ? -raised : raised;

	}

	double power = 1.0;
	double ten = 10.0;
	int32_t many = stock::min ( stock::abs ( scale ), 400 );

	for ( ; many > 0; many >>= 1 ) {

		if ( many & 1 )
			power *= ten;

		if ( many > 1 )
			ten *= ten;

	}

	double value = static_cast < double > ( whole );

	out = whole == 0 ? 0.0 : scale < 0 ? value / power : value * power;
	out = under ? -out : out;

	return out > -1.0e300 && out < 1.0e300;

}

bool models::records_leaf ( record_reader& from, record_value& out ) {

	const char* letters = from.into->letters;
	int64_t size = from.into->size;

	records_skip ( from );

	if ( from.at >= size )
		return records_fail ( from, "the file ends inside a record" );

	char one = letters [ from.at ];

	if ( one == '$' || one == '*' ) {

		out.kind = one == '$' ? record_kind::EMPTY : record_kind::DERIVED;
		from.at++;

		return true;

	}

	if ( one == '#' ) {

		from.at++;
		out.kind = record_kind::LINK;

		return records_id ( from, out.place ) || records_fail ( from, "a # has no record number after it" );

	}

	if ( one == '\'' || one == '"' ) {

		int64_t first = ++from.at;

		while ( from.at < size && !( letters [ from.at ] == one && !( from.at + 1 < size && letters [ from.at + 1 ] == one ) ) )
			from.at += letters [ from.at ] == one ? 2 : 1;

		if ( from.at >= size || from.at - first > 0x3fffffff )
			return records_fail ( from, "a text is never closed" );

		out.kind = record_kind::WORDS;
		out.place = first;
		out.size = static_cast < int32_t > ( from.at - first );
		from.at++;

		return true;

	}

	if ( one == '.' && from.at + 1 < size && !( letters [ from.at + 1 ] >= '0' && letters [ from.at + 1 ] <= '9' ) ) {

		from.at++;
		out.kind = record_kind::CHOICE;

		if ( !records_name ( from, out.place, out.size ) || from.at >= size || letters [ from.at ] != '.' )
			return records_fail ( from, "a choice between periods is never closed" );

		from.at++;

		return true;

	}

	out.kind = record_kind::NUMBER;

	return records_number ( from, out.number ) || records_fail ( from, "a value that is no number, text, choice, record or list" );

}

bool models::records_values ( record_reader& from, int32_t& out ) {

	stock::list < record_value >& values = from.into->values;
	int32_t owners [ RECORDS_DEPTH_MOST ] = { };
	int32_t lasts [ RECORDS_DEPTH_MOST ] = { };
	int32_t depth = 0;
	bool wanted = false;

	if ( !records_take ( from, '(' ) )
		return records_fail ( from, "a record has no list of values" );

	out = RECORDS_NONE;
	owners [ 0 ] = RECORDS_NONE;
	lasts [ 0 ] = RECORDS_NONE;

	for ( ; ; ) {

		if ( !wanted && records_take ( from, ')' ) ) {

			if ( depth == 0 )
				return true;

			depth--;

			if ( !records_take ( from, ',' ) ) {

				if ( !records_take ( from, ')' ) )
					return records_fail ( from, "two values have no comma between them" );

				from.at--;

			} else {

				wanted = true;

			}

			continue;

		}

		if ( values.count ( ) >= RECORDS_VALUES_MOST )
			return records_fail ( from, "it holds more values than Lathe reads" );

		record_value made;
		bool opens = records_take ( from, '(' );

		if ( opens ) {

			made.kind = record_kind::GROUP;

		} else if ( from.at < from.into->size && from.into->letters [ from.at ] >= 'A' && from.into->letters [ from.at ] <= 'Z' ) {

			made.kind = record_kind::TYPED;

			if ( !records_name ( from, made.place, made.size ) || !records_take ( from, '(' ) )
				return records_fail ( from, "a named value has no list after its name" );

			opens = true;

		} else if ( !records_leaf ( from, made ) ) {

			return false;

		}

		int32_t index = values.count ( );

		values.push ( made );

		if ( lasts [ depth ] != RECORDS_NONE )
			values [ lasts [ depth ] ].next = index;
		else if ( depth == 0 )
			out = index;
		else
			values [ owners [ depth ] ].inside = index;

		if ( depth > 0 )
			values [ owners [ depth ] ].count++;

		lasts [ depth ] = index;
		wanted = false;

		if ( opens ) {

			if ( depth + 1 >= RECORDS_DEPTH_MOST )
				return records_fail ( from, "lists lie inside each other more deeply than Lathe reads" );

			depth++;
			owners [ depth ] = index;
			lasts [ depth ] = RECORDS_NONE;

		} else if ( records_take ( from, ',' ) ) {

			wanted = true;

		} else {

			if ( !records_take ( from, ')' ) )
				return records_fail ( from, "two values have no comma between them" );

			from.at--;

		}

	}

}

bool models::records_part ( record_reader& from, int64_t id, int32_t& out ) {

	record_part made;

	made.id = id;

	if ( !records_name ( from, made.place, made.size ) )
		return records_fail ( from, "a record has no name" );

	if ( !records_values ( from, made.values ) )
		return false;

	out = from.into->parts.count ( );
	from.into->parts.push ( made );

	return true;

}

bool models::records_line ( record_reader& from ) {

	int64_t id = 0;
	int32_t first = RECORDS_NONE;
	int32_t last = RECORDS_NONE;

	if ( !records_take ( from, '#' ) || !records_id ( from, id ) || !records_take ( from, '=' ) )
		return records_fail ( from, "a record does not start with its number, as in #12 =" );

	if ( records_take ( from, '(' ) ) {

		while ( !records_take ( from, ')' ) ) {

			int32_t part = RECORDS_NONE;

			if ( !records_part ( from, id, part ) )
				return false;

			if ( last != RECORDS_NONE )
				from.into->parts [ last ].next = part;
			else
				first = part;

			last = part;

		}

		if ( first == RECORDS_NONE )
			return records_fail ( from, "a record holds nothing" );

	} else if ( !records_part ( from, id, first ) ) {

		return false;

	}

	if ( !records_take ( from, ';' ) )
		return records_fail ( from, "a record has no semicolon after it" );

	from.into->named.set ( id, first );

	return true;

}

int32_t models::records_find ( const record_file& in, int64_t id ) {

	const int32_t* found = in.named.find ( id );

	return found ? *found : RECORDS_NONE;

}

bool models::records_same ( const record_file& in, int64_t place, int32_t size, const char* name ) {

	for ( int32_t i = 0; i < size; i++ ) {

		char one = in.letters [ place + i ];

		if ( !name [ i ] || ( one >= 'a' && one <= 'z' ? one - 32 : one ) != name [ i ] )
			return false;

	}

	return !name [ size ];

}

bool models::records_is ( const record_file& in, int32_t part, const char* name ) {

	return part != RECORDS_NONE && records_same ( in, in.parts [ part ].place, in.parts [ part ].size, name );

}

int32_t models::records_side ( const record_file& in, int32_t part, const char* name ) {

	for ( ; part != RECORDS_NONE; part = in.parts [ part ].next )
		if ( records_is ( in, part, name ) )
			return part;

	return RECORDS_NONE;

}

int32_t models::records_value ( const record_file& in, int32_t part, int32_t index ) {

	int32_t at = part == RECORDS_NONE ? RECORDS_NONE : in.parts [ part ].values;

	for ( ; at != RECORDS_NONE && index > 0; index-- )
		at = in.values [ at ].next;

	return at;

}

int32_t models::records_link ( const record_file& in, int32_t value ) {

	return value != RECORDS_NONE && in.values [ value ].kind == record_kind::LINK ? records_find ( in, in.values [ value ].place ) : RECORDS_NONE;

}

int32_t models::records_link_at ( const record_file& in, int32_t part, int32_t index ) {

	return records_link ( in, records_value ( in, part, index ) );

}

double models::records_real ( const record_file& in, int32_t value, double fallback ) {

	while ( value != RECORDS_NONE && in.values [ value ].kind == record_kind::TYPED )
		value = in.values [ value ].inside;

	return value != RECORDS_NONE && in.values [ value ].kind == record_kind::NUMBER ? in.values [ value ].number : fallback;

}

double models::records_real_at ( const record_file& in, int32_t part, int32_t index, double fallback ) {

	return records_real ( in, records_value ( in, part, index ), fallback );

}

int32_t models::records_inside ( const record_file& in, int32_t value ) {

	return value != RECORDS_NONE ? in.values [ value ].inside : RECORDS_NONE;

}

bool models::records_chosen ( const record_file& in, int32_t value, const char* choice ) {

	return value != RECORDS_NONE && in.values [ value ].kind == record_kind::CHOICE && records_same ( in, in.values [ value ].place, in.values [ value ].size, choice );

}

int32_t models::records_hex ( const record_file& in, int64_t at, int64_t end, int32_t digits, uint32_t& out ) {

	out = 0;

	if ( end - at < digits )
		return 0;

	for ( int32_t i = 0; i < digits; i++ ) {

		char one = in.letters [ at + i ];
		int32_t value = one >= '0' && one <= '9' ? one - '0' : one >= 'A' && one <= 'F' ? one - 'A' + 10 : one >= 'a' && one <= 'f' ? one - 'a' + 10 : -1;

		if ( value < 0 )
			return 0;

		out = out << 4 | static_cast < uint32_t > ( value );

	}

	return digits;

}

stock::text models::records_text ( const record_file& in, int32_t value ) {

	while ( value != RECORDS_NONE && in.values [ value ].kind == record_kind::TYPED )
		value = in.values [ value ].inside;

	if ( value == RECORDS_NONE || in.values [ value ].kind != record_kind::WORDS )
		return stock::text ( );

	stock::writer out;
	int64_t at = in.values [ value ].place;
	int64_t end = at + in.values [ value ].size;
	int32_t wide = 0;
	uint32_t first = 0;

	while ( at < end ) {

		char one = in.letters [ at ];
		char next = at + 1 < end ? in.letters [ at + 1 ] : '\0';
		char third = at + 2 < end ? in.letters [ at + 2 ] : '\0';
		char fourth = at + 3 < end ? in.letters [ at + 3 ] : '\0';
		uint32_t code = 0;
		char spelled [ 4 ] = { };

		if ( one == '\\' && next == 'X' && ( third == '2' || third == '4' || third == '0' ) && fourth == '\\' ) {

			wide = third == '2' ? 4 : third == '4' ? 8 : 0;
			first = 0;
			at += 4;

			continue;

		}

		if ( wide > 0 ) {

			int32_t took = records_hex ( in, at, end, wide, code );

			if ( took == 0 ) {

				wide = 0;

				continue;

			}

			at += took;

			if ( code >= 0xd800 && code < 0xdc00 ) {

				first = code;

				continue;

			}

			if ( code >= 0xdc00 && code < 0xe000 && first )
				code = 0x10000 + ( ( first - 0xd800 ) << 10 ) + ( code - 0xdc00 );

			first = 0;

		} else if ( one == '\\' && next == 'X' && third == '\\' && records_hex ( in, at + 3, end, 2, code ) ) {

			at += 5;

		} else if ( one == '\\' && next == 'S' && third == '\\' && at + 3 < end ) {

			code = static_cast < uint8_t > ( in.letters [ at + 3 ] ) + 128u;
			at += 4;

		} else if ( one == '\\' && next == 'P' && fourth == '\\' ) {

			at += 4;

			continue;

		} else {

			out.letter ( one );
			at += ( one == '\'' || one == '\\' ) && next == one ? 2 : 1;

			continue;

		}

		if ( code < 32 || ( code >= 0xd800 && code < 0xe000 ) || code > 0x10ffff )
			code = 0xfffd;

		out.add ( spelled, stock::utf8_write ( code, spelled ) );

	}

	return stock::utf8_mended ( out.get ( ), out.size ( ) );

}