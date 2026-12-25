#include "workshop/filming/filming.h"
#include "content/fetching/web/web.h"
#include "films/files/reading/reading.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/placing/placing.h"

void workshop::filming_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "entity_create_film",
			.title = "Create film",
			.shape = gui::glyph::PLAY,
			.description = "Makes an entity that plays a film and shows it: a sprite flat in 2D or an upright card one unit high in 3D. Other sprites, cards and interface pictures that name the same file show it too. It is selected and is one step.",
			.keywords = "video movie play screen tv clip",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = filming_place,
			.arguments = {
				{ .name = "path", .tip = "A film, a GIF, or the first of a numbered row of pictures, in the game's folder, or a web address", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" },
				{ .name = "space", .kind = argument_kind::CHOICE, .tip = "2d makes a sprite flat in the scene; 3d makes an upright card", .fallback = "2d", .choices = "2d 3d" },
				{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" }
			}
		},
		{
			.name = "film_facts",
			.title = "Describe a film",
			.shape = gui::glyph::INFO,
			.description = "Tells the size, frames, rate, length and sound of a film, one per line as name and value split by a tab; unheard says why its sound is left out.",
			.keywords = "video movie info length size",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = filming_facts,
			.arguments = { { .name = "path", .tip = "The film, in the game's folder or a whole path", .required = true } }
		},
		{
			.name = "film_convert",
			.title = "Convert to a film",
			.shape = gui::glyph::RECORD,
			.description = "Makes a .film file, which plays from any place without waiting, from a WebM, MKV, MP4, MOV, IVF or Y4M file, a GIF, a row of numbered pictures or another film. It runs in the background and film_stop stops it.",
			.menu = "Game/Content/Convert to a film",
			.keywords = "video movie encode compress import webm mkv mp4 mov ivf y4m vp9 gif sequence",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = filming_convert,
			.arguments = {
				{ .name = "path", .tip = "What to make it from; of a row of pictures, the first", .required = true },
				{ .name = "to", .tip = "The .film to write; the same name beside it when left out" },
				{ .name = "sound", .tip = "A sound file to put in it in place of its own" },
				{ .name = "quality", .kind = argument_kind::NUMBER, .tip = "1 to 100; higher is closer to the original and larger", .fallback = "80" },
				{ .name = "width", .kind = argument_kind::NUMBER, .tip = "Pixels wide; 0 keeps the size, or follows the height", .fallback = "0" },
				{ .name = "height", .kind = argument_kind::NUMBER, .tip = "Pixels high; 0 keeps the size, or follows the width", .fallback = "0" },
				{ .name = "rate", .kind = argument_kind::NUMBER, .tip = "Frames a second; 0 keeps the file's own, which is 24 for pictures", .fallback = "0" },
				{ .name = "sharp", .kind = argument_kind::TRUTH, .tip = "Keeps color at full size, for text and flat art", .fallback = "false" },
				{ .name = "tiled", .kind = argument_kind::TRUTH, .tip = "Also keeps smaller sizes and reads only the parts that are seen, for very large films", .fallback = "false" },
				{ .name = "silent", .kind = argument_kind::TRUTH, .tip = "Leaves its sound out", .fallback = "false" }
			}
		},
		{
			.name = "film_stop",
			.title = "Stop converting",
			.shape = gui::glyph::STOP,
			.description = "Stops film_convert. What stood under the film's name before stays.",
			.keywords = "video movie cancel",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = filming_stop
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::filming_file ( const action_context& at, const char* given, stock::text& out, stock::text& why ) {

	stock::text named ( given );

	if ( content::web_is ( named ) ) {

		out = named;

		return true;

	}

	out = stock::path_normalize ( stock::path_is_absolute ( named ) ? named : stock::path_join ( browsing_root ( *at.game ), named ) );

	if ( os::file_exists ( out ) )
		return true;

	why = stock::writer ( ).add ( "there is no " ).add ( named ).take ( );

	return false;

}

bool workshop::filming_place ( action_context& at, const action_values& given, action_result& out ) {

	stock::text full;
	stock::text relative;
	films::reader from;
	bool flat = !given.get ( "space" ) || stock::text ( given.get ( "space" ) ) == "2d";
	bool away = content::web_is ( stock::text ( given.get ( "path" ) ) );
	const char* parent = given.get ( "parent" ) ? given.get ( "parent" ) : "none";

	if ( away )
		relative = stock::text ( given.get ( "path" ) );
	else if ( !making_relative ( browsing_root ( *at.game ), stock::text ( given.get ( "path" ) ), relative ) ) {

		out.message = stock::writer ( ).add ( "the film must be inside the game's folder, " ).add ( browsing_root ( *at.game ) ).take ( );

		return false;

	}

	if ( !away && ( !filming_file ( at, relative.get ( ), full, out.message ) || !films::reader_open ( from, full, 0.0, out.message, true ) ) )
		return false;

	entity_filler made ( *at.doc, journal_create ( *at.doc ) );
	uint64_t under = actions_id ( parent );
	double wide = away ? FILMING_WIDE : static_cast < double > ( from.shape.width ) / static_cast < double > ( from.shape.height );

	made.text ( "name.value", stock::path_stem ( relative ) );
	made.fine = made.fine && placing_at ( at, made.id, given.get ( "x" ), given.get ( "y" ), flat ? "0" : given.get ( "z" ) );
	made.text ( "film.file", relative ).text ( flat ? "sprite_2d.picture" : "sprite_3d.picture", relative ).pair ( flat ? "sprite_2d.size" : "sprite_3d.size", wide, 1.0 );

	if ( !flat )
		made.number ( "sprite_3d.facing", 2 );

	if ( under )
		made.under ( under, 0 );

	if ( !made.fine )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( made.id ).take ( );
	out.message = stock::writer ( ).add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).add ( relative ).take ( );

	if ( !away )
		out.message = stock::writer ( ).add ( out.message ).add ( ", " ).number ( from.shape.width ).letter ( 'x' ).number ( from.shape.height ).add ( ", " ).fixed ( from.length, 1 ).add ( " s" ).take ( );

	return true;

}

bool workshop::filming_facts ( action_context& at, const action_values& given, action_result& out ) {

	stock::text full;
	films::reader from;
	stock::writer lines;

	if ( !filming_file ( at, given.get ( "path" ), full, out.message ) || !films::reader_open ( from, full, 0.0, out.message ) )
		return false;

	lines.add ( "width\t" ).number ( from.shape.width ).add ( "\nheight\t" ).number ( from.shape.height ).add ( "\nframes\t" ).number ( from.frames ).add ( "\nrate\t" ).fixed ( from.rate, 3 );
	lines.add ( "\nlength\t" ).fixed ( from.length, 3 ).add ( "\nclear\t" ).add ( from.shape.alpha ? "yes" : "no" ).add ( "\nchannels\t" ).number ( from.channels ).add ( "\nsamples\t" ).number ( from.samples ).letter ( '\n' );
	lines.add ( "tiled\t" ).add ( films::reader_tiled ( from ) ? "yes" : "no" ).letter ( '\n' );
	lines.add ( "unheard\t" ).add ( from.unheard ).letter ( '\n' );
	out.value = lines.take ( );
	out.message = stock::writer ( ).add ( stock::path_name ( full ) ).add ( " is " ).number ( from.shape.width ).letter ( 'x' ).number ( from.shape.height ).add ( ", " ).fixed ( from.length, 1 ).add ( from.channels > 0 ? " s with sound" : from.unheard.empty ( ) ? " s with no sound" : " s; " ).add ( from.unheard ).take ( );

	return true;

}

bool workshop::filming_convert ( action_context& at, const action_values& given, action_result& out ) {

	films::making_job own;
	films::making_job& job = at.films ? *at.films : own;
	films::making_order order;
	stock::text root = browsing_root ( *at.game );
	double number = 0.0;

	if ( job.busy ) {

		out.message = stock::writer ( ).add ( "still making " ).add ( stock::path_name ( job.order.to ) ).add ( "; film_stop stops it" ).take ( );

		return false;

	}

	if ( !filming_file ( at, given.get ( "path" ), order.from, out.message ) || ( given.get ( "sound" ) && given.get ( "sound" ) [ 0 ] && !filming_file ( at, given.get ( "sound" ), order.sound, out.message ) ) )
		return false;

	stock::text to ( given.get ( "to" ) );

	if ( to.empty ( ) && content::web_is ( order.from ) ) {

		out.message = stock::text ( "name the .film file to write with to when the film comes from the web" );

		return false;

	}

	order.to = to.empty ( ) ? stock::path_join ( stock::path_parent ( order.from ), stock::writer ( ).add ( stock::path_stem ( order.from ) ).add ( "." REEL_ENDING ).take ( ) ) : stock::path_is_absolute ( to ) ? to : stock::path_join ( root, to );
	order.to = stock::path_normalize ( order.to );

	if ( !order.to.ends ( "." REEL_ENDING ) || order.to == order.from ) {

		out.message = stock::text ( order.to == order.from ? "a film cannot be written over the one it is made from; give another name with to" : "the file to write must end in .film" );

		return false;

	}

	if ( given.get ( "quality" ) && stock::scan_real ( given.get ( "quality" ), stock::length ( given.get ( "quality" ) ), number ).fine )
		order.quality = static_cast < int32_t > ( stock::clamp ( number, 1.0, 100.0 ) );

	if ( given.get ( "width" ) && stock::scan_real ( given.get ( "width" ), stock::length ( given.get ( "width" ) ), number ).fine )
		order.width = static_cast < int32_t > ( stock::clamp ( number, 0.0, static_cast < double > ( FRAME_SIDE_MOST ) ) );

	if ( given.get ( "height" ) && stock::scan_real ( given.get ( "height" ), stock::length ( given.get ( "height" ) ), number ).fine )
		order.height = static_cast < int32_t > ( stock::clamp ( number, 0.0, static_cast < double > ( FRAME_SIDE_MOST ) ) );

	if ( given.get ( "rate" ) && stock::scan_real ( given.get ( "rate" ), stock::length ( given.get ( "rate" ) ), number ).fine )
		order.rate = stock::clamp ( number, 0.0, 1000.0 );

	order.sharp = stock::equal ( given.get ( "sharp" ) ? given.get ( "sharp" ) : "", "true" );
	order.tiled = stock::equal ( given.get ( "tiled" ) ? given.get ( "tiled" ) : "", "true" );
	order.silent = stock::equal ( given.get ( "silent" ) ? given.get ( "silent" ) : "", "true" );
	films::making_begin ( job, order );

	if ( at.films ) {

		out.message = filming_progress ( job );

		return true;

	}

	if ( job.worker.started ( ) )
		job.worker.join ( );

	films::making_take ( job );
	out.message = filming_said ( job );

	return job.fine;

}

bool workshop::filming_stop ( action_context& at, const action_values&, action_result& out ) {

	bool busy = at.films && at.films->busy;

	if ( busy )
		at.films->state.stop.store ( 1 );

	out.message = stock::text ( busy ? "stopping the film" : "no film is being made" );

	return true;

}

stock::text workshop::filming_said ( const films::making_job& job ) {

	stock::text name = stock::path_name ( job.order.to );

	if ( !job.fine )
		return stock::writer ( ).add ( name ).add ( " was not made: " ).add ( job.why ).take ( );

	return stock::writer ( ).add ( "Made " ).add ( name ).add ( ": " ).number ( job.facts.shape.width ).letter ( 'x' ).number ( job.facts.shape.height ).add ( ", " ).fixed ( job.facts.length, 1 ).add ( " s, " ).fixed ( static_cast < double > ( job.facts.after ) / 1.0e6, 1 ).add ( job.facts.unheard.empty ( ) ? " MB" : " MB; " ).add ( job.facts.unheard ).take ( );

}

stock::text workshop::filming_progress ( const films::making_job& job ) {

	stock::writer said;
	int32_t total = job.state.total.load ( );

	said.add ( "Making " ).add ( stock::path_name ( job.order.to ) );

	if ( total > 0 )
		said.add ( ", frame " ).number ( job.state.done.load ( ) ).add ( " of " ).number ( total );

	return said.take ( );

}