#include "films/listing/mpd/mpd.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool films::mpd_is ( const char* letters, int32_t size ) {

	stock::text head ( letters, stock::min ( size, MPD_LOOK ) );
	int32_t mark = head.find ( "<MPD" );

	return mark >= 0 && mark == head.part ( 0, mark + 1 ).find_last ( '<' );

}

double films::mpd_length ( const char* from ) {

	stock::text of ( from ? from : "" );
	double made = 0.0;
	bool clock = false;
	int32_t at = 1;

	if ( !of.starts ( "P" ) )
		return 0.0;

	while ( at < of.size ( ) ) {

		double value = 0.0;

		if ( of [ at ] == 'T' ) {

			clock = true;
			at++;
			continue;

		}

		int32_t end = at;

		while ( end < of.size ( ) && ( stock::scan_digit ( of [ end ] ) || of [ end ] == '.' ) )
			end++;

		if ( end == at || end >= of.size ( ) || !stock::scan_real ( of.get ( ) + at, end - at, value ).fine )
			return 0.0;

		switch ( of [ end ] ) {

			case 'Y': value *= 31536000.0; break;
			case 'M': value *= clock ? 60.0 : 2592000.0; break;
			case 'W': value *= 604800.0; break;
			case 'D': value *= 86400.0; break;
			case 'H': value *= 3600.0; break;
			case 'S': break;
			default: return 0.0;

		}

		made += value;
		at = end + 1;

	}

	return made < LISTING_TIME_MOST ? made : 0.0;

}

const char* films::mpd_said ( const mpd_place& at, const char* element, const char* name ) {

	for ( int32_t i = MPD_LEVELS - 1; i >= 0; i-- ) {

		const char* found = stock::xml_attribute_of ( *at.in, stock::xml_child ( *at.in, at.nodes [ i ], element ), name );

		if ( found )
			return found;

	}

	return nullptr;

}

int32_t films::mpd_inside ( const mpd_place& at, const char* element, const char* child ) {

	for ( int32_t i = MPD_LEVELS - 1; i >= 0; i-- ) {

		int32_t outer = stock::xml_child ( *at.in, at.nodes [ i ], element );
		int32_t found = outer < 0 ? -1 : stock::xml_child ( *at.in, outer, child );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

const char* films::mpd_own ( const mpd_place& at, const char* name ) {

	const char* found = stock::xml_attribute_of ( *at.in, at.nodes [ 2 ], name );

	return found ? found : stock::xml_attribute_of ( *at.in, at.nodes [ 1 ], name );

}

int64_t films::mpd_whole ( const char* from, int64_t usual ) {

	int64_t made = 0;

	return from && stock::scan_number ( from, stock::length ( from ), made ).fine ? made : usual;

}

bool films::mpd_base ( const stock::xml_document& in, int32_t node, stock::text& base ) {

	stock::writer words;
	int32_t found = stock::xml_child ( in, node, "BaseURL" );

	if ( found < 0 )
		return true;

	stock::xml_inner_text ( in, found, words );

	stock::text named = words.take ( );
	int32_t from = 0;
	int32_t until = named.size ( );

	while ( from < until && static_cast < uint8_t > ( named [ from ] ) <= ' ' )
		from++;

	while ( until > from && static_cast < uint8_t > ( named [ until - 1 ] ) <= ' ' )
		until--;

	return until == from || listing_join ( stock::text ( base ), named.part ( from, until - from ), base );

}

stock::text films::mpd_filled ( const char* pattern, const char* name, int64_t rate, int64_t number, int64_t time ) {

	stock::text of ( pattern );
	stock::writer made;
	int32_t at = 0;

	while ( at < of.size ( ) ) {

		int32_t open = of.find ( "$", at );
		int32_t close = open < 0 ? -1 : of.find ( "$", open + 1 );

		if ( close < 0 )
			break;

		made.add ( of.part ( at, open - at ) );
		at = close + 1;

		stock::text word = of.part ( open + 1, close - open - 1 );
		int32_t wide = word.find ( "%0" );
		int32_t digits = 0;
		int64_t value = 0;

		if ( word.empty ( ) ) {

			made.letter ( '$' );
			continue;

		}

		if ( word == "RepresentationID" ) {

			made.add ( name );
			continue;

		}

		if ( wide >= 0 ) {

			stock::scan_number ( word.get ( ) + wide + 2, word.size ( ) - wide - 2, digits );
			word = word.part ( 0, wide );

		}

		value = word == "Number" ? number : word == "Time" ? time : word == "Bandwidth" ? rate : 0;

		stock::text said = stock::writer ( ).number ( value ).take ( );

		made.repeat ( '0', stock::max ( stock::min ( digits, MPD_DIGITS_MOST ) - said.size ( ), 0 ) ).add ( said );

	}

	return made.add ( of.part ( at, of.size ( ) - at ) ).take ( );

}

bool films::mpd_moments ( const mpd_place& at, const char* element, int32_t count, double& scale, double& shift, stock::list < mpd_moment >& out, stock::text& why ) {

	int64_t ticks = mpd_whole ( mpd_said ( at, element, "timescale" ), 1 );
	int64_t early = mpd_whole ( mpd_said ( at, element, "presentationTimeOffset" ), 0 );
	int64_t each = mpd_whole ( mpd_said ( at, element, "duration" ), 0 );
	int32_t line = mpd_inside ( at, element, "SegmentTimeline" );

	why = stock::text ( "its list says times that make no sense" );

	if ( ticks < 1 || early < 0 || early > MPD_MOMENT_MOST || each < 0 || each > MPD_LENGTH_MOST )
		return false;

	scale = 1.0 / static_cast < double > ( ticks );
	shift = static_cast < double > ( early ) * scale;

	double most = ( static_cast < double > ( early ) + at.length * static_cast < double > ( ticks ) );

	if ( line < 0 ) {

		double wanted = count > 0 ? count : each > 0 ? stock::ceil ( at.length * static_cast < double > ( ticks ) / static_cast < double > ( each ) - 0.001 ) : 1.0;

		if ( !( wanted <= LISTING_PIECES_MOST ) || !( most < 9.0e15 ) )
			return false;

		each = each > 0 ? each : static_cast < int64_t > ( at.length * static_cast < double > ( ticks ) );

		for ( int32_t i = 0; i < stock::max ( stock::to_int32 ( wanted ), 1 ); i++ )
			out.push ( mpd_moment { early + i * each, each } );

		return each > 0;

	}

	int64_t moment = 0;

	for ( int32_t one = stock::xml_child ( *at.in, line, "S" ); one >= 0; one = stock::xml_next_named ( *at.in, one ) ) {

		int64_t length = mpd_whole ( stock::xml_attribute_of ( *at.in, one, "d" ), 0 );
		int64_t again = mpd_whole ( stock::xml_attribute_of ( *at.in, one, "r" ), 0 );
		int32_t after = stock::xml_next_named ( *at.in, one );

		moment = mpd_whole ( stock::xml_attribute_of ( *at.in, one, "t" ), moment );

		if ( length < 1 || length > MPD_LENGTH_MOST || moment < 0 || moment > MPD_MOMENT_MOST )
			return false;

		if ( again < 0 ) {

			double until = after < 0 ? most : static_cast < double > ( mpd_whole ( stock::xml_attribute_of ( *at.in, after, "t" ), moment ) );

			again = stock::max < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::ceil ( ( until - static_cast < double > ( moment ) ) / static_cast < double > ( length ) - 0.001 ), 1.0, static_cast < double > ( LISTING_PIECES_MOST ) ) ) - 1, 0 );

		}

		if ( again >= LISTING_PIECES_MOST - out.count ( ) )
			return false;

		for ( int64_t i = 0; i <= again; i++, moment += length )
			out.push ( mpd_moment { moment, length } );

	}

	return !out.empty ( );

}

bool films::mpd_timed ( const mpd_place& at, listing_piece& to, const mpd_moment& moment, double scale, double shift ) {

	to.length = static_cast < double > ( moment.length ) * scale;
	to.start = at.start + static_cast < double > ( moment.at ) * scale - shift;
	to.base = shift - at.start;
	to.based = true;

	return to.start < at.start + at.length - 0.0005 && to.start + to.length > at.start;

}

bool films::mpd_head ( const mpd_place& at, const char* element, listing_side& to ) {

	int32_t node = mpd_inside ( at, element, "Initialization" );
	const char* from = stock::xml_attribute_of ( *at.in, node, "sourceURL" );
	const char* range = stock::xml_attribute_of ( *at.in, node, "range" );
	listing_piece head;

	if ( node < 0 )
		return true;

	head.address = at.base;

	if ( ( from && !listing_join ( at.base, stock::text ( from ), head.address ) ) || ( range && !listing_range ( stock::text ( range ), head.from, head.size ) ) )
		return false;

	to.heads.push ( head );

	return true;

}

bool films::mpd_pattern ( const mpd_place& at, listing_side& to, stock::text& why ) {

	const char* element = "SegmentTemplate";
	const char* pattern = mpd_said ( at, element, "media" );
	const char* first = mpd_said ( at, element, "initialization" );
	const char* name = stock::xml_attribute_of ( *at.in, at.nodes [ 2 ], "id" );
	int64_t number = stock::clamp < int64_t > ( mpd_whole ( mpd_said ( at, element, "startNumber" ), 1 ), 0, MPD_MOMENT_MOST );
	stock::list < mpd_moment > moments;
	double scale = 0.0;
	double shift = 0.0;

	name = name ? name : "";

	if ( first ) {

		listing_piece head;

		why = stock::text ( "its list names no beginning that can be read" );

		if ( !listing_join ( at.base, mpd_filled ( first, name, to.rate, number, 0 ), head.address ) )
			return false;

		to.heads.push ( head );

	} else if ( !mpd_head ( at, element, to ) )
		return false;

	if ( !mpd_moments ( at, element, 0, scale, shift, moments, why ) )
		return false;

	why = stock::text ( "its list names a part that cannot be read" );

	for ( const mpd_moment& moment : moments ) {

		listing_piece one;

		if ( mpd_timed ( at, one, moment, scale, shift ) ) {

			if ( !listing_join ( at.base, mpd_filled ( pattern, name, to.rate, number, moment.at ), one.address ) )
				return false;

			to.pieces.push ( one );

		}

		number++;

	}

	return true;

}

bool films::mpd_named ( const mpd_place& at, listing_side& to, stock::text& why ) {

	const char* element = "SegmentList";
	stock::list < mpd_moment > moments;
	int32_t count = 0;
	int32_t first = mpd_inside ( at, element, "SegmentURL" );
	int32_t which = 0;
	double scale = 0.0;
	double shift = 0.0;

	for ( int32_t one = first; one >= 0; one = stock::xml_next_named ( *at.in, one ) )
		count++;

	why = stock::text ( "its list names no parts" );

	if ( count < 1 || count > LISTING_PIECES_MOST || !mpd_moments ( at, element, count, scale, shift, moments, why ) )
		return false;

	why = stock::text ( "its list names a part that cannot be read" );

	if ( !mpd_head ( at, element, to ) )
		return false;

	for ( int32_t node = first; node >= 0 && which < moments.count ( ); node = stock::xml_next_named ( *at.in, node ), which++ ) {

		const char* from = stock::xml_attribute_of ( *at.in, node, "media" );
		const char* range = stock::xml_attribute_of ( *at.in, node, "mediaRange" );
		listing_piece one;

		one.address = at.base;

		if ( ( from && !listing_join ( at.base, stock::text ( from ), one.address ) ) || ( range && !listing_range ( stock::text ( range ), one.from, one.size ) ) )
			return false;

		if ( mpd_timed ( at, one, moments [ which ], scale, shift ) )
			to.pieces.push ( one );

	}

	return true;

}

bool films::mpd_single ( const mpd_place& at, listing_side& to, stock::text& why ) {

	const char* element = "SegmentBase";
	const char* range = mpd_said ( at, element, "indexRange" );
	int64_t ticks = mpd_whole ( mpd_said ( at, element, "timescale" ), 1 );
	int64_t early = mpd_whole ( mpd_said ( at, element, "presentationTimeOffset" ), 0 );
	listing_piece one;

	why = stock::text ( "its list does not say where its parts are" );
	one.address = at.base;

	if ( !range || !listing_range ( stock::text ( range ), one.from, one.size ) || ticks < 1 || early < 0 || !mpd_head ( at, element, to ) )
		return false;

	if ( to.heads.empty ( ) && one.from > 0 ) {

		listing_piece head;

		head.address = at.base;
		head.size = stock::min < int64_t > ( one.from, LISTING_PIECE_MOST );
		to.heads.push ( head );

	}

	one.index = true;
	one.based = true;
	one.start = at.start;
	one.length = at.length;
	one.base = static_cast < double > ( early ) / static_cast < double > ( ticks ) - at.start;
	to.pieces.push ( one );

	return true;

}

bool films::mpd_side ( const mpd_place& at, listing_side& to, stock::text& why ) {

	const char* codecs = mpd_own ( at, "codecs" );
	bool fine = false;

	to.codecs = stock::text ( codecs ? codecs : "" );
	to.family = to.codecs.part ( 0, stock::min ( to.codecs.size ( ), 4 ) );
	to.width = static_cast < int32_t > ( stock::clamp < int64_t > ( mpd_whole ( mpd_own ( at, "width" ), 0 ), 0, 65536 ) );
	to.height = static_cast < int32_t > ( stock::clamp < int64_t > ( mpd_whole ( mpd_own ( at, "height" ), 0 ), 0, 65536 ) );
	to.rate = stock::max < int64_t > ( mpd_whole ( stock::xml_attribute_of ( *at.in, at.nodes [ 2 ], "bandwidth" ), 0 ), 0 );
	to.locked = stock::xml_child ( *at.in, at.nodes [ 1 ], "ContentProtection" ) >= 0 || stock::xml_child ( *at.in, at.nodes [ 2 ], "ContentProtection" ) >= 0;

	if ( mpd_said ( at, "SegmentTemplate", "media" ) )
		fine = mpd_pattern ( at, to, why );
	else if ( mpd_inside ( at, "SegmentList", "SegmentURL" ) >= 0 )
		fine = mpd_named ( at, to, why );
	else
		fine = mpd_single ( at, to, why );

	for ( listing_piece& one : to.pieces )
		one.head = to.heads.empty ( ) ? -1 : 0;

	return fine && !to.pieces.empty ( );

}

void films::mpd_merge ( listing& out, const stock::list < listing_side >& more, bool first ) {

	if ( first ) {

		out.sides = more;

		return;

	}

	for ( listing_side& to : out.sides ) {

		const listing_side* best = nullptr;

		for ( const listing_side& each : more ) {

			if ( each.picture == to.picture && each.heard == to.heard && each.family == to.family && ( !best || stock::abs ( each.rate - to.rate ) < stock::abs ( best->rate - to.rate ) ) )
				best = &each;

		}

		if ( !best )
			continue;

		int32_t heads = to.heads.count ( );

		for ( const listing_piece& head : best->heads )
			to.heads.push ( head );

		for ( listing_piece one : best->pieces ) {

			if ( to.pieces.count ( ) >= LISTING_PIECES_MOST )
				return;

			one.head = one.head < 0 ? -1 : one.head + heads;
			to.pieces.push ( one );

		}

	}

}

bool films::mpd_read ( const char* letters, int32_t size, const stock::text& base, listing& out, stock::text& why ) {

	stock::xml_document in;
	mpd_place at;
	stock::text problem;
	double start = 0.0;
	bool first = true;

	if ( !stock::xml_read ( letters, size, in ) || in.nodes.empty ( ) ) {

		why = stock::writer ( ).add ( "its list is damaged: " ).add ( in.problem ).take ( );
		return false;

	}

	const char* kind = stock::xml_attribute_of ( in, 0, "type" );
	double whole = mpd_length ( stock::xml_attribute_of ( in, 0, "mediaPresentationDuration" ) );
	stock::text outer = base;

	if ( kind && stock::text ( kind ) == "dynamic" ) {

		why = stock::text ( "it is a live stream, and Lathe plays only films that have an end" );
		return false;

	}

	why = stock::text ( "its list names an address that cannot be read" );

	if ( !mpd_base ( in, 0, outer ) )
		return false;

	at.in = &in;

	for ( int32_t period = stock::xml_child ( in, 0, "Period" ); period >= 0; period = stock::xml_next_named ( in, period ) ) {

		stock::list < listing_side > sides;
		int32_t next = stock::xml_next_named ( in, period );
		const char* begins = stock::xml_attribute_of ( in, period, "start" );
		const char* follows = stock::xml_attribute_of ( in, next, "start" );
		double length = mpd_length ( stock::xml_attribute_of ( in, period, "duration" ) );

		start = begins ? mpd_length ( begins ) : start;
		length = length > 0.0 ? length : ( follows ? mpd_length ( follows ) : whole ) - start;

		stock::text middle = outer;

		if ( !( length > 0.0 ) || !mpd_base ( in, period, middle ) )
			continue;

		at.start = start;
		at.length = length;
		at.nodes [ 0 ] = period;
		start += length;

		for ( int32_t set = stock::xml_child ( in, period, "AdaptationSet" ); set >= 0; set = stock::xml_next_named ( in, set ) ) {

			stock::text inner = middle;

			at.nodes [ 1 ] = set;

			if ( stock::xml_child ( in, set, "EssentialProperty" ) >= 0 || !mpd_base ( in, set, inner ) )
				continue;

			for ( int32_t node = stock::xml_child ( in, set, "Representation" ); node >= 0 && sides.count ( ) < LISTING_SIDES_MOST; node = stock::xml_next_named ( in, node ) ) {

				listing_side made;

				at.nodes [ 2 ] = node;
				at.base = inner;

				const char* type = mpd_own ( at, "mimeType" );
				stock::text said ( type ? type : mpd_own ( at, "contentType" ) ? mpd_own ( at, "contentType" ) : "" );

				made.picture = said.starts ( "video" );
				made.heard = said.starts ( "audio" );

				if ( ( made.picture || made.heard ) && mpd_base ( in, node, at.base ) && mpd_side ( at, made, problem ) )
					sides.push ( made );

			}

		}

		if ( sides.empty ( ) )
			continue;

		mpd_merge ( out, sides, first );
		first = false;

	}

	out.length = whole > 0.0 ? whole : start;

	for ( listing_side& each : out.sides ) {

		each.length = out.length;
		each.groups = 1;

	}

	why = !problem.empty ( ) ? problem : stock::text ( "its list names no parts" );

	return !out.sides.empty ( ) && out.length > 0.0;

}