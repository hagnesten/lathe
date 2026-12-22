#include "workshop/cutting/cutting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/machining/machining.h"
#include "workshop/mixing/mixing.h"
#include "workshop/project/project.h"
#include "content/cooking/sounds/sounds.h"
#include "content/ids/ids.h"
#include "os/files/files/files.h"
#include "sound/formats/reading/reading.h"
#include "sound/mixing/levels/levels.h"
#include "sound/songs/notes/notes.h"
#include "sound/sources/score/score.h"
#include "sound/sources/sets/sets.h"
#include "sound/tones/tone/tone.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::cutting_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "The sound's file in the game's folder, such as sounds/coin.wav", .required = true };

	const action_row rows [ ] = {
		{
			.name = "sound_show",
			.title = "Show sound",
			.description = "Opens a sound file in the Wave view.",
			.keywords = "sound wave trim cut edit fade loop",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = cutting_show,
			.arguments = { path }
		},
		{
			.name = "sound_cut",
			.title = "Cut sound",
			.description = "Trims, fades, levels or loops a sound file. The file stays as it is; what is changed is kept in the .asset file beside it. Seconds count from the start of the file, and none takes a value out.",
			.keywords = "sound wave trim crop fade gain volume level loop points",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT,
			.run = cutting_set,
			.arguments = {
				path,
				{ .name = "start", .tip = "Seconds where the sound begins" },
				{ .name = "end", .tip = "Seconds where it ends; none for the end of the file" },
				{ .name = "fade_in", .tip = "Seconds it takes to rise from silence" },
				{ .name = "fade_out", .tip = "Seconds it takes to fall to silence at its end" },
				{ .name = "gain", .tip = "Decibels louder, or softer below 0" },
				{ .name = "loop_start", .tip = "Seconds where its loop begins" },
				{ .name = "loop_end", .tip = "Seconds where its loop ends" },
				{ .name = "quiet", .tip = "true moves each place to the nearest one within 10 ms where the sound crosses silence, so no click is heard" }
			}
		},
		{
			.name = "sound_cut_clear",
			.title = "Clear sound cut",
			.description = "Plays a sound file whole again, with its own loop and level.",
			.keywords = "sound wave reset trim fade",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT,
			.run = cutting_clear,
			.arguments = { path }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::cutting_load ( const stock::text& full, sound::clip& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( full, bytes ) != os::file_error::NONE ) {

		why = stock::text ( "the file cannot be read" );

		return false;

	}

	return sound::reading_clip ( bytes.data ( ), bytes.count ( ), out, why );

}

bool workshop::cutting_takes ( const stock::text& path ) {

	return content::kinds_of ( path ) == content::asset_kind::SOUND && !sound::tone_known ( path ) && !sound::sets_known ( path ) && !sound::notes_known ( path ) && !sound::tracked_known ( path ) && !path.ends ( SCORE_EXTENSION );

}

bool workshop::cutting_open ( action_context& at, const action_values& given, cutting_edit& out, stock::text& why ) {

	stock::text path = stock::text ( given.get ( "path" ) );

	out.full = browsing_place ( *at.game, path );

	if ( !cutting_takes ( out.full ) || !os::file_exists ( out.full ) ) {

		why = stock::writer ( ).add ( "there is no sound file " ).add ( path ).take ( );

		return false;

	}

	if ( at.cutting && at.cutting->path == path )
		cutting_look ( *at.cutting, at.game );

	if ( at.cutting && at.cutting->ready && at.cutting->full == out.full )
		out.source = &at.cutting->source;
	else if ( cutting_load ( out.full, out.own, why ) )
		out.source = &out.own;
	else
		return false;

	if ( !os::file_exists ( content::sidecars_path ( out.full ) ) ) {

		content::ids_make ( out.side.id );
		out.side.kind = content::asset_kind::SOUND;

		if ( !content::sidecars_start ( out.full, out.side, why ) )
			return false;

	} else if ( !content::sidecars_load ( out.full, out.side, why ) ) {

		return false;

	}

	out.before = content::sidecars_text ( out.side );
	content::cuts_read ( out.side, out.made );

	return true;

}

bool workshop::cutting_store ( action_context& at, cutting_edit& edit, const char* title, action_result& out ) {

	content::cuts_put ( edit.side, edit.made );

	stock::text after = content::sidecars_text ( edit.side );

	if ( after == edit.before || journal_file ( *at.doc, content::sidecars_path ( edit.full ).get ( ), edit.before, after, mixing_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::cutting_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.cutting || !at.layout ) {

		out.message = stock::text ( "there is no Wave view here" );

		return false;

	}

	stock::text path = stock::text ( given.get ( "path" ) );

	at.cutting->path = path;
	cutting_look ( *at.cutting, at.game );

	if ( !at.cutting->ready ) {

		out.message = stock::writer ( ).add ( "cannot show " ).add ( path ).add ( ": " ).add ( at.cutting->problem ).take ( );

		return false;

	}

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::WAVE ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}

bool workshop::cutting_set ( action_context& at, const action_values& given, action_result& out ) {

	cutting_edit edit;
	const char* quiet = given.get ( "quiet" );
	bool looped = false;

	if ( !cutting_open ( at, given, edit, out.message ) )
		return false;

	double length = edit.source->seconds ( );

	for ( int32_t i = 0; i < CUTS_FIELDS; i++ ) {

		stock::text said ( given.get ( content::cuts_names [ i ] ) );
		stock::text name ( content::cuts_names [ i ] );
		double value = 0.0;

		if ( said.empty ( ) )
			continue;

		stock::scanned read = stock::scan_real ( said.get ( ), said.size ( ), value );

		if ( !( said == "none" ) && ( !read.fine || read.used != said.size ( ) || !content::cuts_fits ( i, value ) ) ) {

			out.message = name == "gain" ? stock::text ( "gain is from -60 to 24 decibels" ) : stock::writer ( ).add ( name ).add ( " is a number of seconds from the start of the file" ).take ( );

			return false;

		}

		if ( stock::equal ( quiet, "true" ) && ( name == "start" || name == "end" || name.starts ( "loop" ) ) && value > 0.0 && value < length )
			value = cutting_near_quiet ( *edit.source, value );

		content::cuts_field ( edit.made, i ) = value;
		looped = looped || name.starts ( "loop" );

	}

	if ( edit.made.start >= cutting_end ( edit.made, length ) ) {

		out.message = stock::writer ( ).add ( "a sound starts before its end; this one is " ).fixed ( length, 3 ).add ( " seconds long" ).take ( );

		return false;

	}

	bool marked = edit.made.loop_start != 0.0 || edit.made.loop_end != 0.0;

	cutting_fit ( edit.made, length );

	if ( looped && marked && edit.made.loop_end <= edit.made.loop_start ) {

		out.message = stock::text ( "a loop ends after it starts, inside what is kept" );

		return false;

	}

	if ( looped && marked )
		content::sidecars_set ( edit.side, "loop", "file" );

	out.message = stock::writer ( ).add ( "cut " ).add ( given.get ( "path" ) ).add ( " to " ).fixed ( cutting_end ( edit.made, length ) - edit.made.start, 3 ).add ( " seconds" ).take ( );

	return cutting_store ( at, edit, "Cut sound", out );

}

bool workshop::cutting_clear ( action_context& at, const action_values& given, action_result& out ) {

	cutting_edit edit;

	if ( !cutting_open ( at, given, edit, out.message ) )
		return false;

	edit.made = content::sound_cut ( );
	out.message = stock::writer ( ).add ( given.get ( "path" ) ).add ( " plays whole" ).take ( );

	return cutting_store ( at, edit, "Clear sound cut", out );

}

double workshop::cutting_end ( const content::sound_cut& cut, double length ) {

	return cut.end > 0.0 && cut.end < length ? cut.end : length;

}

void workshop::cutting_fit ( content::sound_cut& cut, double length ) {

	double end = cutting_end ( cut, length );
	double kept = stock::max ( end - cut.start, 0.0 );

	cut.end = end < length ? end : 0.0;
	cut.fade_in = stock::clamp ( cut.fade_in, 0.0, kept );
	cut.fade_out = stock::clamp ( cut.fade_out, 0.0, kept - cut.fade_in );
	cut.loop_start = stock::max ( cut.loop_start, cut.start );
	cut.loop_end = stock::min ( cut.loop_end, end );

	if ( cut.loop_end <= cut.loop_start )
		cut.loop_start = cut.loop_end = 0.0;

}

float workshop::cutting_level ( const content::sound_cut& cut, double length, double second ) {

	double end = cutting_end ( cut, length );
	double level = second < cut.start || second >= end ? 0.0 : 1.0;

	if ( cut.fade_in > 0.0 )
		level = stock::min ( level, ( second - cut.start ) / cut.fade_in );

	if ( cut.fade_out > 0.0 )
		level = stock::min ( level, ( end - second ) / cut.fade_out );

	return static_cast < float > ( stock::max ( level, 0.0 ) );

}

double workshop::cutting_near_quiet ( const sound::clip& source, double second ) {

	int32_t rate = source.sample_rate;
	int32_t middle = stock::round_to_int32 ( second * rate );
	int32_t reach = static_cast < int32_t > ( CUTTING_QUIET * rate );

	for ( int32_t away = 0; away <= reach; away++ ) {

		for ( int32_t side = -1; side <= 1; side += 2 ) {

			int32_t frame = middle + side * away;
			float before = 0.0f;
			float after = 0.0f;

			if ( frame < 1 || frame >= source.frames )
				continue;

			for ( int32_t c = 0; c < source.channels; c++ ) {

				before += source.plane ( c ) [ frame - 1 ];
				after += source.plane ( c ) [ frame ];

			}

			if ( before * after <= 0.0f )
				return static_cast < double > ( frame ) / rate;

		}

	}

	return second;

}

void workshop::cutting_look ( cutting_sheet& sheet, const project* game ) {

	stock::text full = game && !sheet.path.empty ( ) ? browsing_place ( *game, sheet.path ) : stock::text ( );
	os::file_facts facts;
	os::file_facts side;
	bool found = !full.empty ( ) && os::file_look ( full, facts ) == os::file_error::NONE;
	bool sided = found && os::file_look ( content::sidecars_path ( full ), side ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;
	int64_t side_stamp = sided ? side.modified : -1;
	bool same = full == sheet.full && stamp == sheet.stamp && size == sheet.size;

	if ( same && side_stamp == sheet.side_stamp )
		return;

	bool other = !( full == sheet.full );

	sheet.full = full;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.side_stamp = side_stamp;

	if ( !same ) {

		sheet.grip = cutting_grip::NONE;

		sheet.problem = stock::text ( full.empty ( ) || found ? "" : "the file is missing" );
		sheet.ready = found && cutting_load ( full, sheet.source, sheet.problem ) && sheet.source.frames > 0;

		if ( sheet.ready )
			cutting_peaks ( sheet );

	}

	if ( !sheet.ready )
		return;

	double length = sheet.source.seconds ( );

	if ( other || sheet.first + sheet.across > length ) {

		sheet.first = 0.0;
		sheet.across = length;

	}

	content::sound_cut read;

	content::cuts_load ( full, read );
	cutting_fit ( read, length );

	if ( !( read == sheet.file ) || sheet.grip == cutting_grip::NONE ) {

		sheet.file = read;
		sheet.laid = read;
		sheet.grip = cutting_grip::NONE;

	}

	cutting_loudest ( sheet, *game );

}

void workshop::cutting_peaks ( cutting_sheet& sheet ) {

	const sound::clip& source = sheet.source;
	int32_t blocks = ( source.frames + CUTTING_BLOCK - 1 ) / CUTTING_BLOCK;

	sheet.peaks.resize ( blocks * source.channels * 2 );

	for ( int32_t c = 0; c < source.channels; c++ ) {

		const float* samples = source.plane ( c );

		for ( int32_t b = 0; b < blocks; b++ ) {

			float* pair = sheet.peaks.data ( ) + ( c * blocks + b ) * 2;

			pair [ 0 ] = pair [ 1 ] = samples [ b * CUTTING_BLOCK ];

			for ( int32_t i = b * CUTTING_BLOCK; i < stock::min ( ( b + 1 ) * CUTTING_BLOCK, source.frames ); i++ ) {

				pair [ 0 ] = stock::min ( pair [ 0 ], samples [ i ] );
				pair [ 1 ] = stock::max ( pair [ 1 ], samples [ i ] );

			}

		}

	}

}

void workshop::cutting_loudest ( cutting_sheet& sheet, const project& game ) {

	const sound::clip& source = sheet.source;
	stock::list < content::settled_setting > settled;
	double length = source.seconds ( );

	sheet.loudest = 0.0f;
	sheet.raise = 1.0f;

	for ( int32_t at = 0; at < source.frames; at += CUTTING_BLOCK ) {

		int32_t last = stock::min ( at + CUTTING_BLOCK, source.frames );
		bool level = cutting_level ( sheet.file, length, static_cast < double > ( at ) / source.sample_rate ) == 1.0f && cutting_level ( sheet.file, length, static_cast < double > ( last - 1 ) / source.sample_rate ) == 1.0f;

		for ( int32_t c = 0; c < source.channels; c++ ) {

			float low = 0.0f;
			float high = 0.0f;

			if ( level )
				cutting_span ( sheet, c, at, last, low, high );

			for ( int32_t i = at; !level && i < last; i++ )
				high = stock::max ( high, stock::abs ( source.plane ( c ) [ i ] ) * cutting_level ( sheet.file, length, static_cast < double > ( i ) / source.sample_rate ) );

			sheet.loudest = stock::max ( sheet.loudest, stock::max ( high, -low ) );

		}

	}

	content::defaults_settle ( browsing_root ( game ), sheet.full, content::asset_kind::SOUND, settled );

	for ( const content::settled_setting& one : settled )
		if ( stock::equal ( one.rule->name, "level" ) && one.value == "yes" && sheet.loudest > 0.0f )
			sheet.raise = SOUNDS_FULL_LEVEL / sheet.loudest;

	sheet.loudest *= sheet.raise * sound::decibels_to_gain ( static_cast < float > ( sheet.file.gain ) );

}

void workshop::cutting_span ( const cutting_sheet& sheet, int32_t channel, int32_t first, int32_t last, float& low, float& high ) {

	const sound::clip& source = sheet.source;
	int32_t blocks = ( source.frames + CUTTING_BLOCK - 1 ) / CUTTING_BLOCK;

	low = high = 0.0f;
	first = stock::clamp ( first, 0, source.frames );
	last = stock::clamp ( last, first, source.frames );

	if ( first == last )
		return;

	low = high = source.plane ( channel ) [ first ];

	for ( int32_t i = first; i < last; ) {

		if ( i % CUTTING_BLOCK == 0 && i + CUTTING_BLOCK <= last ) {

			const float* pair = sheet.peaks.data ( ) + ( channel * blocks + i / CUTTING_BLOCK ) * 2;

			low = stock::min ( low, pair [ 0 ] );
			high = stock::max ( high, pair [ 1 ] );
			i += CUTTING_BLOCK;

			continue;

		}

		low = stock::min ( low, source.plane ( channel ) [ i ] );
		high = stock::max ( high, source.plane ( channel ) [ i ] );
		i++;

	}

}