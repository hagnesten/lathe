#include "sound/sources/score/score.h"
#include "sound/mixing/desk/desk.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* const sound::score_aligns [ SCORE_ALIGNS ] = { "now", "beat", "bar", "end" };

bool sound::score_read ( const char* letters, int32_t size, score& out, stock::text& why ) {

	stock::lines_document document;
	stock::lines_scan reader;

	out = score ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( document, 0, 2 );

	if ( !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "score" ) || !version || version->integer != SCORE_VERSION ) {

		why = stock::text ( "line 1: not a Lathe score of version 1" );

		return false;

	}

	reader.document = &document;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		bool fine = score_read_line ( reader, out );

		if ( fine && stock::scan_more ( reader ) )
			fine = stock::scan_fail ( reader, "more follows than this line takes" );

		if ( !fine ) {

			why = reader.problem;
			out = score ( );

			return false;

		}

	}

	if ( score_check ( out, why ) )
		return true;

	out = score ( );

	return false;

}

bool sound::score_read_line ( stock::lines_scan& reader, score& out ) {

	stock::text head;

	if ( !stock::scan_word ( reader, head ) )
		return false;

	if ( head == "bus" )
		return stock::scan_word ( reader, out.bus );

	if ( head == "tempo" )
		return stock::scan_number ( reader, SCORE_TEMPO_LEAST, SCORE_TEMPO_MOST, "a tempo is in beats a minute, from 10 to 1000", out.tempo );

	if ( head == "beats" )
		return stock::scan_whole ( reader, 1, 64, "a bar has 1 to 64 beats", out.beats );

	if ( head == "part" )
		return score_read_part ( reader, out );

	if ( head == "layer" )
		return score_read_layer ( reader, out );

	if ( head == "change" )
		return score_read_tempo ( reader, out );

	if ( head == "go" )
		return score_read_way ( reader, out );

	if ( head == "hit" )
		return score_read_hit ( reader, out );

	return stock::scan_fail ( reader, "a line starts with bus, tempo, beats, part, layer, change, go or hit" );

}

bool sound::score_read_part ( stock::lines_scan& reader, score& out ) {

	score_part made;
	score_layer base;
	score_tempo first;
	bool fine = true;

	first.tempo = out.tempo;
	made.beats = out.beats;

	if ( !stock::scan_word ( reader, made.name ) || !score_read_file ( reader, base.path ) )
		return false;

	if ( made.name == SCORE_ANY )
		return stock::scan_fail ( reader, "any stands for every part and cannot name one" );

	if ( score_find_part ( out, made.name ) >= 0 )
		return stock::scan_fail ( reader, "there is already a part of that name" );

	if ( out.parts.count ( ) >= SCORE_PARTS_MOST )
		return stock::scan_fail ( reader, "a score holds at most 256 parts" );

	while ( fine && stock::scan_more ( reader ) ) {

		stock::text word;

		if ( !stock::scan_word ( reader, word ) )
			return false;

		if ( word == "bars" )
			fine = stock::scan_whole ( reader, 1, SCORE_BARS_MOST, "a part has 1 to 4096 bars", made.bars );
		else if ( word == "tempo" )
			fine = stock::scan_number ( reader, SCORE_TEMPO_LEAST, SCORE_TEMPO_MOST, "a tempo is in beats a minute, from 10 to 1000", first.tempo );
		else if ( word == "beats" )
			fine = stock::scan_whole ( reader, 1, 64, "a bar has 1 to 64 beats", made.beats );
		else if ( word == "gain" )
			fine = stock::scan_number ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", made.decibels );
		else if ( word == "then" )
			fine = stock::scan_word ( reader, made.then );
		else if ( word == "once" )
			made.once = true;
		else
			return stock::scan_fail ( reader, "a part takes bars, tempo, beats, gain, then or once" );

	}

	if ( !fine )
		return false;

	if ( made.bars == 0 )
		return stock::scan_fail ( reader, "a part says how many bars it has" );

	made.tempos.push ( first );
	made.layers.push ( stock::move ( base ) );
	out.parts.push ( stock::move ( made ) );

	return true;

}

bool sound::score_read_layer ( stock::lines_scan& reader, score& out ) {

	stock::text part;
	score_layer made;

	if ( !stock::scan_word ( reader, part ) || !stock::scan_word ( reader, made.name ) || !score_read_file ( reader, made.path ) )
		return false;

	int32_t at = score_find_part ( out, part );

	if ( at < 0 )
		return stock::scan_fail ( reader, "a layer names a part that is written above it" );

	if ( stock::scan_is ( reader, "gain" ) ) {

		reader.token++;

		if ( !stock::scan_number ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", made.decibels ) )
			return false;

	}

	out.parts [ at ].layers.push ( stock::move ( made ) );

	return true;

}

bool sound::score_read_tempo ( stock::lines_scan& reader, score& out ) {

	stock::text part;
	score_tempo made;

	if ( !stock::scan_word ( reader, part ) )
		return false;

	int32_t at = score_find_part ( out, part );

	if ( at < 0 )
		return stock::scan_fail ( reader, "a change names a part that is written above it" );

	if ( !stock::scan_is ( reader, "bar" ) )
		return stock::scan_fail ( reader, "a change is written: change <part> bar <number> tempo <beats a minute>" );

	reader.token++;

	if ( !stock::scan_whole ( reader, out.parts [ at ].tempos.back ( ).bar + 2, out.parts [ at ].bars, "a change is at a bar of the part after the first, and after the change above it", made.bar ) )
		return false;

	if ( !stock::scan_is ( reader, "tempo" ) )
		return stock::scan_fail ( reader, "a change is written: change <part> bar <number> tempo <beats a minute>" );

	reader.token++;
	made.bar--;

	if ( !stock::scan_number ( reader, SCORE_TEMPO_LEAST, SCORE_TEMPO_MOST, "a tempo is in beats a minute, from 10 to 1000", made.tempo ) )
		return false;

	out.parts [ at ].tempos.push ( made );

	return true;

}

bool sound::score_read_way ( stock::lines_scan& reader, score& out ) {

	score_way made;

	if ( !stock::scan_word ( reader, made.from ) || !stock::scan_word ( reader, made.to ) )
		return false;

	while ( stock::scan_more ( reader ) ) {

		stock::text word;

		if ( !stock::scan_word ( reader, word ) )
			return false;

		if ( word == "at" ) {

			if ( !score_read_align ( reader, made.at ) )
				return false;

		} else if ( word == "fade" ) {

			if ( !stock::scan_number ( reader, 0.0f, SCORE_FADE_MOST, "a fade is in seconds, from 0 to 60", made.fade ) )
				return false;

		} else {

			return stock::scan_fail ( reader, "a way takes at and fade" );

		}

	}

	out.ways.push ( stock::move ( made ) );

	return true;

}

bool sound::score_read_hit ( stock::lines_scan& reader, score& out ) {

	score_hit made;

	if ( !stock::scan_word ( reader, made.name ) || !score_read_file ( reader, made.path ) )
		return false;

	while ( stock::scan_more ( reader ) ) {

		stock::text word;

		if ( !stock::scan_word ( reader, word ) )
			return false;

		if ( word == "at" ) {

			if ( !score_read_align ( reader, made.at ) )
				return false;

		} else if ( word == "gain" ) {

			if ( !stock::scan_number ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", made.decibels ) )
				return false;

		} else {

			return stock::scan_fail ( reader, "a hit takes at and gain" );

		}

	}

	out.hits.push ( stock::move ( made ) );

	return true;

}

bool sound::score_read_file ( stock::lines_scan& reader, stock::text& out ) {

	const stock::lines_token* path = stock::lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !path || path->kind != stock::lines_kind::TEXT || path->text_size == 0 )
		return stock::scan_fail ( reader, "a file in quotes is expected here" );

	out = stock::text ( stock::lines_letters ( *reader.document, path ), path->text_size );
	reader.token++;

	return true;

}

bool sound::score_read_align ( stock::lines_scan& reader, score_align& out ) {

	for ( int32_t a = 0; a < SCORE_ALIGNS; a++ ) {

		if ( !stock::scan_is ( reader, score_aligns [ a ] ) )
			continue;

		out = static_cast < score_align > ( a );
		reader.token++;

		return true;

	}

	return stock::scan_fail ( reader, "a time to start is now, beat, bar or end" );

}

bool sound::score_check ( const score& made, stock::text& why ) {

	for ( const score_part& each : made.parts ) {

		if ( each.then.empty ( ) || score_find_part ( made, each.then ) >= 0 )
			continue;

		why = stock::writer ( ).add ( "the part " ).add ( each.name ).add ( " goes on to " ).add ( each.then ).add ( ", which the score does not have" ).take ( );

		return false;

	}

	for ( const score_way& each : made.ways ) {

		bool from = each.from == SCORE_ANY || score_find_part ( made, each.from ) >= 0;
		bool to = each.to == SCORE_ANY || score_find_part ( made, each.to ) >= 0;

		if ( from && to )
			continue;

		why = stock::writer ( ).add ( "a way goes " ).add ( from ? "to " : "from " ).add ( from ? each.to : each.from ).add ( ", which the score does not have" ).take ( );

		return false;

	}

	if ( !made.parts.empty ( ) )
		return true;

	why = stock::text ( "the score has no part" );

	return false;

}

int32_t sound::score_find_part ( const score& from, const stock::text& name ) {

	for ( int32_t i = 0; i < from.parts.count ( ); i++ )
		if ( from.parts [ i ].name == name )
			return i;

	return -1;

}

int32_t sound::score_find_hit ( const score& from, const stock::text& name ) {

	for ( int32_t i = 0; i < from.hits.count ( ); i++ )
		if ( from.hits [ i ].name == name )
			return i;

	return -1;

}

sound::score_way sound::score_find_way ( const score& from, const stock::text& now, const stock::text& to ) {

	score_way best;
	int32_t closest = -1;

	for ( const score_way& each : from.ways ) {

		bool leaves = each.from == now;
		bool lands = each.to == to;

		if ( ( !leaves && !( each.from == SCORE_ANY ) ) || ( !lands && !( each.to == SCORE_ANY ) ) )
			continue;

		int32_t close = ( leaves ? 1 : 0 ) + ( lands ? 2 : 0 );

		if ( close <= closest )
			continue;

		closest = close;
		best = each;

	}

	return best;

}

double sound::score_beat_seconds ( const score_part& part, double beat ) {

	double seconds = 0.0;

	for ( int32_t i = 0; i < part.tempos.count ( ); i++ ) {

		double from = static_cast < double > ( part.tempos [ i ].bar ) * part.beats;
		double until = i + 1 < part.tempos.count ( ) ? stock::min ( beat, static_cast < double > ( part.tempos [ i + 1 ].bar ) * part.beats ) : beat;

		if ( until > from )
			seconds += ( until - from ) * 60.0 / static_cast < double > ( part.tempos [ i ].tempo );

	}

	return seconds;

}

double sound::score_seconds ( const score_part& part ) {

	return score_beat_seconds ( part, static_cast < double > ( part.bars ) * part.beats );

}

sound::score_place sound::score_find_place ( const score_part& part, double seconds ) {

	score_place out;

	for ( const score_tempo& each : part.tempos ) {

		double first = static_cast < double > ( each.bar ) * part.beats;
		double start = score_beat_seconds ( part, first );

		if ( seconds < start )
			break;

		out.tempo = each.tempo;
		out.beat = first + ( seconds - start ) * static_cast < double > ( each.tempo ) / 60.0;

	}

	out.bar = static_cast < int32_t > ( out.beat / part.beats );

	return out;

}

double sound::score_next ( const score_part& part, double seconds, score_align align ) {

	double whole = static_cast < double > ( part.bars ) * part.beats;

	if ( align == score_align::NOW )
		return seconds;

	if ( align == score_align::END )
		return score_beat_seconds ( part, whole );

	double unit = align == score_align::BAR ? static_cast < double > ( part.beats ) : 1.0;
	double beat = score_find_place ( part, seconds ).beat / unit;
	double next = stock::ceil ( beat - SCORE_NEAR ) * unit;

	return score_beat_seconds ( part, stock::min ( next, whole ) );

}