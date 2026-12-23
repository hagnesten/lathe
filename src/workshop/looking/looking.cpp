#include "workshop/looking/looking.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/project/project.h"
#include "workshop/querying/querying.h"
#include "workshop/rigging/rigging.h"
#include "content/kinds/kinds.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::looking_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "content_look",
			.title = "Look at a picture, film or font",
			.description = "Shows a picture, a film or a font of the game in the File Viewer: a picture or film at any size and one channel at a time, a font as a line of text in several sizes.",
			.keywords = "preview view image texture video movie alpha channel zoom letters",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = looking_show,
			.arguments = { { .name = "path", .tip = "The picture, film or font in the game's folder, such as art/hero.png", .required = true } }
		},
		{
			.name = "content_watch",
			.title = "Play or pause the film in the File Viewer",
			.description = "Plays or pauses the film the File Viewer shows, or moves to a time in it. A film at its end starts again.",
			.keywords = "video movie preview time seek loop",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = looking_watch,
			.arguments = {
				{ .name = "playing", .kind = argument_kind::TRUTH, .tip = "Whether it plays; left out, it changes from one to the other unless a time is given" },
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "Where to go, in seconds from its start" },
				{ .name = "loop", .kind = argument_kind::TRUTH, .tip = "Whether it starts again at its end" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::looking_takes ( const stock::text& path ) {

	content::asset_kind kind = content::kinds_of ( path );

	return kind == content::asset_kind::PICTURE || kind == content::asset_kind::FILM || kind == content::asset_kind::FONT;

}

void workshop::looking_clear ( looking_sheet& sheet ) {

	uint32_t faces = sheet.faces;

	sheet = looking_sheet ( );
	sheet.faces = faces;

}

void workshop::looking_look ( looking_sheet& sheet, const project* game ) {

	stock::text full = game && !sheet.path.empty ( ) ? browsing_place ( *game, sheet.path ) : stock::text ( );
	os::file_facts facts;
	bool found = !full.empty ( ) && os::file_look ( full, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( full == sheet.full && stamp == sheet.stamp && size == sheet.size )
		return;

	sheet.full = full;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.width = 0;
	sheet.height = 0;
	sheet.font = gui::stage_font ( );
	sheet.letters = content::kinds_of ( sheet.path ) == content::asset_kind::FONT;
	sheet.film = content::kinds_of ( sheet.path ) == content::asset_kind::FILM;
	sheet.reel = lathe::film ( );
	sheet.reel.playing = false;
	sheet.problem = stock::text ( full.empty ( ) || found ? "" : "The file is missing" );

	if ( !found || !sheet.letters )
		return;

	if ( os::file_load ( full, sheet.font.bytes ) != os::file_error::NONE )
		sheet.problem = stock::text ( "The file cannot be read" );
	else if ( !fonts::face_open ( fonts::view { sheet.font.bytes.data ( ), sheet.font.bytes.count ( ) }, 0, sheet.font.face ) )
		sheet.problem = stock::text ( "This is not a font Lathe reads" );
	else
		sheet.font.open = true;

	sheet.font.id = LOOKING_FACES + sheet.faces++;

}

stock::text workshop::looking_facts ( const looking_sheet& sheet ) {

	stock::writer words;

	if ( !sheet.problem.empty ( ) )
		return sheet.problem;

	if ( sheet.font.open )
		words.add ( fonts::face_family ( sheet.font.face ) ).letter ( ' ' ).add ( fonts::face_style ( sheet.font.face ) ).add ( ", " ).number ( sheet.font.face.glyph_count ).add ( " glyphs, " );

	if ( sheet.width > 0 )
		words.number ( sheet.width ).add ( " x " ).number ( sheet.height ).add ( ", " );

	if ( sheet.film && sheet.reel.length > 0.0 )
		words.fixed ( sheet.reel.length, 2 ).add ( " s, " );

	return words.bytes ( sheet.size ).add ( ", " ).add ( sheet.path ).take ( );

}

void workshop::looking_dark ( looking_cinema& cinema ) {

	play::screening_stop ( cinema.films );
	play::hearing_stop ( cinema.hearing );
	cinema.films.root = stock::text ( );
	cinema.full = stock::text ( );
	cinema.stamp = -1;
	cinema.ticked = 0;

}

void workshop::looking_follow ( looking_sheet& sheet, looking_cinema& cinema, const stock::text& root, bool aloud, bool game ) {

	int64_t now = os::clock_now ( );
	double step = cinema.ticked > 0 ? stock::min ( static_cast < double > ( now - cinema.ticked ) / 1.0e9, LOOKING_LATE ) : 0.0;
	bool seen = sheet.seen;

	sheet.seen = false;

	if ( !sheet.film || !sheet.problem.empty ( ) || !( sheet.full == cinema.full ) || sheet.stamp != cinema.stamp ) {

		if ( !cinema.full.empty ( ) )
			looking_dark ( cinema );

		if ( !sheet.film || !sheet.problem.empty ( ) )
			return;

		cinema.full = sheet.full;
		cinema.stamp = sheet.stamp;

	}

	cinema.films.root = root;
	cinema.ticked = now;
	sheet.reel.playing = sheet.reel.playing && seen && !game;

	const play::screening_file& found = play::screening_look ( cinema.films, sheet.path );

	if ( !found.fine ) {

		sheet.problem = stock::writer ( ).add ( "The film cannot play: " ).add ( found.why ).take ( );

		return;

	}

	sheet.width = found.width;
	sheet.height = found.height;
	sheet.unheard = found.unheard;
	play::screening_step ( sheet.reel, sheet.dragged ? 0.0 : step, found.length );

	if ( sheet.reel.playing && found.channels > 0 && !cinema.hearing.mixer.started ( ) )
		play::hearing_start ( cinema.hearing, aloud );

	if ( !cinema.hearing.mixer.started ( ) )
		return;

	if ( !seen || game ) {

		play::screening_hush ( cinema.films );
		play::hearing_stop ( cinema.hearing );

		return;

	}

	lathe::film heard = sheet.reel;
	play::hearing_way way;

	way.gain = 1.0f;
	heard.playing = heard.playing && !sheet.dragged;
	play::screening_hear_begin ( cinema.films );
	play::screening_hear_as ( cinema.films, cinema.hearing, 1, heard, sheet.path, way, 1.0f, 0 );
	play::screening_hear_end ( cinema.films, cinema.hearing );
	play::hearing_tend ( cinema.hearing, step );

}

bool workshop::looking_watch ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.looking || !at.looking->film || !at.looking->problem.empty ( ) ) {

		out.message = stock::text ( "the File Viewer shows no film" );

		return false;

	}

	lathe::film& reel = at.looking->reel;
	bool moved = *given.get ( "time" ) != 0;
	bool playing = *given.get ( "playing" ) ? stock::equal ( given.get ( "playing" ), "true" ) : *given.get ( "loop" ) || moved ? reel.playing : !reel.playing;

	if ( *given.get ( "loop" ) )
		reel.loop = stock::equal ( given.get ( "loop" ), "true" );

	if ( moved )
		reel.time = stock::clamp ( rigging_number ( given, "time", 0.0 ), 0.0, reel.length );
	else if ( playing && reel.time >= reel.length )
		reel.time = 0.0;

	reel.playing = playing;
	reel.ended = false;
	at.looking->seen = true;
	out.message = stock::writer ( ).add ( playing ? "playing from " : "paused at " ).fixed ( reel.time, 2 ).add ( " s" ).take ( );

	return true;

}

bool workshop::looking_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = at.game ? querying_relative ( browsing_root ( *at.game ), stock::path_normalize ( browsing_place ( *at.game, stock::text ( given.get ( "path" ) ) ) ) ) : stock::text ( );

	if ( !at.looking || !at.layout ) {

		out.message = stock::text ( "there is no File Viewer here" );

		return false;

	}

	if ( !looking_takes ( path ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is not a picture, a film or a font" ).take ( );

		return false;

	}

	stock::text full = browsing_place ( *at.game, path );
	os::file_facts facts;

	if ( os::file_look ( full, facts ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "there is no file " ).add ( path ).take ( );

		return false;

	}

	stock::text sample = at.looking->sample;

	looking_clear ( *at.looking );
	at.looking->sample = sample;
	at.looking->path = path;
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::VIEWER ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}