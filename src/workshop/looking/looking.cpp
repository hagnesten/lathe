#include "workshop/looking/looking.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/project/project.h"
#include "workshop/querying/querying.h"
#include "workshop/rigging/rigging.h"
#include "content/kinds/kinds.h"
#include "fonts/file/tints/tints.h"
#include "fonts/web/opening/opening.h"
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
			.name = "content_compare",
			.title = "Compare with the picture in the File Viewer",
			.description = "Shows a second picture or film of the game in the File Viewer, beside the first or behind a slider, at the same size and zoom. Films run at the same time. With no path it only changes how the two are shown; stop=true shows the first alone again.",
			.keywords = "reference side by side before after difference slider",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = looking_compare,
			.arguments = {
				{ .name = "path", .tip = "The other picture or film in the game's folder, such as art/hero_reference.png" },
				{ .name = "by", .kind = argument_kind::CHOICE, .tip = "Beside the first, or in its place right of a slider", .choices = "side slider" },
				{ .name = "stop", .kind = argument_kind::TRUTH, .tip = "Show the first alone again", .fallback = "false" }
			}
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

	bool loaded = os::file_load ( full, sheet.font.bytes ) == os::file_error::NONE;

	if ( loaded )
		fonts::web_settle ( sheet.font.bytes );

	if ( !loaded )
		sheet.problem = stock::text ( "The file cannot be read" );
	else if ( const char* problem = fonts::face_problem ( fonts::view { sheet.font.bytes.data ( ), sheet.font.bytes.count ( ) } ) )
		sheet.problem = stock::writer ( ).add ( "The font does not open: " ).add ( problem ).take ( );
	else if ( !fonts::face_open ( fonts::view { sheet.font.bytes.data ( ), sheet.font.bytes.count ( ) }, 0, sheet.font.face ) )
		sheet.problem = stock::text ( "This is not a font Lathe reads" );
	else
		sheet.font.open = true;

	bool worded = !sheet.font.open || !fonts::tints_any ( sheet.font.face ) || fonts::face_glyph ( sheet.font.face, 'e' ) != 0;

	if ( sheet.sample == ( worded ? LOOKING_SAMPLE_COLORED : LOOKING_SAMPLE ) )
		sheet.sample = stock::text ( worded ? LOOKING_SAMPLE : LOOKING_SAMPLE_COLORED );

	sheet.font.id = LOOKING_FACES + sheet.faces++;

}

void workshop::looking_look_beside ( looking_beside& beside, const project* game ) {

	stock::text full = game && !beside.path.empty ( ) ? browsing_place ( *game, beside.path ) : stock::text ( );
	os::file_facts facts;
	bool found = !full.empty ( ) && os::file_look ( full, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( full == beside.full && stamp == beside.stamp && size == beside.size )
		return;

	beside.full = full;
	beside.stamp = stamp;
	beside.size = size;
	beside.width = 0;
	beside.height = 0;
	beside.length = 0.0;
	beside.film = content::kinds_of ( beside.path ) == content::asset_kind::FILM;
	beside.problem = stock::text ( full.empty ( ) || found ? "" : "The file is missing" );

}

stock::text workshop::looking_facts ( const looking_sheet& sheet ) {

	stock::writer words;

	if ( sheet.size < 0 )
		return sheet.path;

	if ( sheet.font.open )
		words.add ( fonts::face_family ( sheet.font.face ) ).letter ( ' ' ).add ( fonts::face_style ( sheet.font.face ) ).add ( ", " ).number ( sheet.font.face.glyph_count ).add ( " glyphs, " );

	if ( sheet.width > 0 )
		words.number ( sheet.width ).add ( " x " ).number ( sheet.height ).add ( ", " );

	if ( sheet.film && sheet.reel.length > 0.0 )
		words.fixed ( sheet.reel.length, 2 ).add ( " s, " );

	return words.bytes ( sheet.size ).add ( ", " ).add ( sheet.path ).take ( );

}

stock::text workshop::looking_facts_beside ( const looking_beside& beside ) {

	stock::writer words;

	if ( !beside.problem.empty ( ) )
		return stock::writer ( ).add ( beside.path ).add ( ": " ).add ( beside.problem ).take ( );

	if ( beside.width > 0 )
		words.number ( beside.width ).add ( " x " ).number ( beside.height ).add ( ", " );

	if ( beside.film && beside.length > 0.0 )
		words.fixed ( beside.length, 2 ).add ( " s, " );

	if ( beside.size >= 0 )
		words.bytes ( beside.size ).add ( ", " );

	return words.add ( beside.path ).take ( );

}

void workshop::looking_dark ( looking_cinema& cinema ) {

	play::screening_stop ( cinema.films );
	play::hearing_stop ( cinema.hearing );
	cinema.films.root = stock::text ( );
	cinema.full = stock::text ( );
	cinema.stamp = -1;
	cinema.beside = stock::text ( );
	cinema.beside_stamp = -1;
	cinema.ticked = 0;

}

void workshop::looking_follow ( looking_sheet& sheet, looking_cinema& cinema, const stock::text& root, bool aloud, bool game ) {

	int64_t now = os::clock_now ( );
	double step = cinema.ticked > 0 ? stock::min ( static_cast < double > ( now - cinema.ticked ) / 1.0e9, LOOKING_LATE ) : 0.0;
	bool seen = sheet.seen;

	sheet.seen = false;

	bool changed = !( sheet.full == cinema.full ) || sheet.stamp != cinema.stamp || !( sheet.beside.full == cinema.beside ) || sheet.beside.stamp != cinema.beside_stamp;

	if ( !sheet.film || !sheet.problem.empty ( ) || changed ) {

		if ( !cinema.full.empty ( ) )
			looking_dark ( cinema );

		if ( !sheet.film || !sheet.problem.empty ( ) )
			return;

		cinema.full = sheet.full;
		cinema.stamp = sheet.stamp;
		cinema.beside = sheet.beside.full;
		cinema.beside_stamp = sheet.beside.stamp;

	}

	cinema.films.root = root;
	cinema.ticked = now;
	sheet.reel.playing = sheet.reel.playing && seen && !game;

	const play::screening_file& found = play::screening_look ( cinema.films, sheet.path );

	if ( !found.fine ) {

		sheet.problem = stock::writer ( ).add ( "The film cannot play: " ).add ( found.why ).take ( );

		return;

	}

	bool sounding = found.channels > 0;

	sheet.width = found.width;
	sheet.height = found.height;
	sheet.unheard = found.unheard;
	play::screening_step ( sheet.reel, sheet.dragged ? 0.0 : step, found.length );

	if ( sheet.beside.film && sheet.beside.problem.empty ( ) ) {

		const play::screening_file& other = play::screening_look ( cinema.films, sheet.beside.path );

		sheet.beside.width = other.width;
		sheet.beside.height = other.height;
		sheet.beside.length = other.length;

		if ( !other.fine )
			sheet.beside.problem = other.why;

	}

	if ( sheet.reel.playing && sounding && !cinema.hearing.mixer.started ( ) )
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

stock::text workshop::looking_place ( const action_context& at, const action_values& given ) {

	return at.game && *given.get ( "path" ) ? querying_relative ( browsing_root ( *at.game ), stock::path_normalize ( browsing_place ( *at.game, stock::text ( given.get ( "path" ) ) ) ) ) : stock::text ( );

}

bool workshop::looking_there ( const action_context& at, const stock::text& path, action_result& out ) {

	os::file_facts facts;

	if ( os::file_look ( browsing_place ( *at.game, path ), facts ) == os::file_error::NONE )
		return true;

	out.message = stock::writer ( ).add ( "there is no file " ).add ( path ).take ( );

	return false;

}

bool workshop::looking_compare ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.looking || at.looking->path.empty ( ) || content::kinds_of ( at.looking->path ) == content::asset_kind::FONT ) {

		out.message = stock::text ( "the File Viewer shows no picture or film to compare with" );

		return false;

	}

	looking_sheet& sheet = *at.looking;
	stock::text path = looking_place ( at, given );
	content::asset_kind kind = content::kinds_of ( path );

	if ( stock::equal ( given.get ( "stop" ), "true" ) ) {

		sheet.beside = looking_beside ( );
		out.message = stock::writer ( ).add ( "showing " ).add ( sheet.path ).add ( " alone" ).take ( );

		return true;

	}

	if ( path.empty ( ) && ( sheet.beside.path.empty ( ) || !*given.get ( "by" ) ) ) {

		out.message = stock::text ( "pick another picture or film in the Content view first" );

		return false;

	}

	if ( !path.empty ( ) ) {

		if ( kind != content::asset_kind::PICTURE && kind != content::asset_kind::FILM ) {

			out.message = stock::writer ( ).add ( path ).add ( " is not a picture or a film" ).take ( );

			return false;

		}

		if ( path == sheet.path ) {

			out.message = stock::writer ( ).add ( path ).add ( " is the one shown; pick another in the Content view" ).take ( );

			return false;

		}

		if ( !looking_there ( at, path, out ) )
			return false;

		sheet.beside = looking_beside ( );
		sheet.beside.path = path;
		looking_order ( sheet );

	}

	if ( *given.get ( "by" ) )
		sheet.slider = stock::equal ( given.get ( "by" ), "slider" );

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::VIEWER ) );

	out.message = stock::writer ( ).add ( "comparing " ).add ( sheet.path ).add ( " with " ).add ( sheet.beside.path ).take ( );

	return true;

}

void workshop::looking_order ( looking_sheet& sheet ) {

	if ( content::kinds_of ( sheet.beside.path ) != content::asset_kind::FILM || content::kinds_of ( sheet.path ) == content::asset_kind::FILM )
		return;

	stock::text film = sheet.beside.path;

	sheet.beside = looking_beside ( );
	sheet.beside.path = sheet.path;
	sheet.path = film;

}

bool workshop::looking_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = looking_place ( at, given );

	if ( !at.looking || !at.layout ) {

		out.message = stock::text ( "there is no File Viewer here" );

		return false;

	}

	if ( !looking_takes ( path ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is not a picture, a film or a font" ).take ( );

		return false;

	}

	if ( !looking_there ( at, path, out ) )
		return false;

	looking_sheet before = stock::move ( *at.looking );
	bool compared = content::kinds_of ( path ) != content::asset_kind::FONT && !( path == before.beside.path );

	at.looking->faces = before.faces;
	looking_clear ( *at.looking );
	at.looking->sample = before.sample;
	at.looking->path = path;
	at.looking->slider = before.slider;
	at.looking->split = before.split;

	if ( compared ) {

		at.looking->beside.path = before.beside.path;
		looking_order ( *at.looking );

	}

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::VIEWER ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}