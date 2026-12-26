#include "content/checking/checking.h"
#include "content/cooking/serving/serving.h"
#include "content/cooking/spelling/spelling.h"
#include "content/grids/grids.h"
#include "content/packs/mounting/mounting.h"
#include "content/teaching/teaching.h"
#include "films/files/reading/reading.h"
#include "fonts/file/face/face.h"
#include "fonts/web/opening/opening.h"
#include "fonts/writing/styling/styling.h"
#include "gui/game/sheet/sheet.h"
#include "image/decoding/decoding.h"
#include "jobs/loops/loops.h"
#include "jobs/pool/pool.h"
#include "maps/loading/loading.h"
#include "models/gathering/gathering.h"
#include "models/loading/loading.h"
#include "models/splats/opening/opening.h"
#include "os/files/files/files.h"
#include "sound/formats/reading/reading.h"
#include "sound/songs/notes/notes.h"
#include "sound/sources/captions/captions.h"
#include "sound/sources/sets/sets.h"
#include "sound/tones/tone/tone.h"
#include "sound/tracked/module/module.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const content::check_facts content::checking_facts [ CHECKING_RULES ] = {

	{ "missing", "Missing files", "Files that are named but not there" },
	{ "unreadable", "Damaged files", "Files of the game that do not open" },
	{ "letters", "Capital letters", "Names that Windows finds and Linux does not" },
	{ "copies", "Copies", "Files that hold the same bytes as another" },
	{ "parts", "Use of parts", "Files that need a part of the game which may not be there" },
	{ "own", "Game's checks", "What the checks in the game's own code say" },
	{ "characters", "Characters", "Texts of a language that no font of the style sheet can show" }

};

const char* const content::checking_levels [ CHECKING_LEVELS ] = { "off", "say", "stop" };

content::check_run::~check_run ( ) {

	worker.join ( );

}

bool content::checking_start ( check_run& run, const stock::text& root, const check_levels& levels, const stock::list < game_part >& parts ) {

	if ( run.busy )
		return false;

	if ( run.root != root ) {

		run.links = asset_links ( );
		run.memory = check_memory ( );

	}

	run.root = root;
	run.levels = levels;
	run.parts = parts;
	run.found.clear ( );
	run.finished.store ( 0 );
	run.busy = true;

	os::thread_settings how;

	how.name = "lathe checks";

	if ( !run.worker.start ( checking_work, &run, how ) )
		checking_work ( &run );

	return true;

}

bool content::checking_take ( check_run& run ) {

	if ( !run.busy || run.finished.load ( ) == 0 )
		return false;

	run.worker.join ( );
	run.busy = false;
	run.done = true;

	return true;

}

void content::checking_drop ( check_run& run ) {

	run.worker.join ( );
	run.root = stock::text ( );
	run.links = asset_links ( );
	run.memory = check_memory ( );
	run.found.clear ( );
	run.busy = false;
	run.done = false;

}

void content::checking_work ( void* given ) {

	check_run& run = *static_cast < check_run* > ( given );

	run.fine = links_scan ( run.links, run.root );

	if ( run.fine )
		checking_run ( run.links, run.levels, run.memory, run.found );

	if ( run.fine && run.levels.on ( check_rule::APART ) )
		checking_apart ( run.links, run.parts, run.found );

	run.finished.store ( 1 );

}

int32_t content::checking_rule_named ( const stock::text& name ) {

	for ( int32_t i = 0; i < CHECKING_RULES; i++ )
		if ( name == checking_facts [ i ].name )
			return i;

	return -1;

}

int32_t content::checking_level_named ( const stock::text& name ) {

	for ( int32_t i = 0; i < CHECKING_LEVELS; i++ )
		if ( name == checking_levels [ i ] )
			return i;

	return -1;

}

void content::checking_run ( const asset_links& links, const check_levels& levels, check_memory& memory, stock::list < check_finding >& out ) {

	out.clear ( );
	checking_names ( links, levels, out );
	checking_files ( links, levels, memory, out );

	if ( levels.on ( check_rule::OWN ) )
		checking_own ( links, memory, out );

	for ( int32_t i = 0; levels.on ( check_rule::LACKING ) && i < links.files.count ( ); i++ )
		if ( links.files [ i ].path.ends ( ".style" ) )
			checking_style ( links, links.files [ i ].path, out );

}

void content::checking_style ( const asset_links& links, const stock::text& path, stock::list < check_finding >& out ) {

	stock::list < uint8_t > bytes;
	stock::list < stock::list < uint8_t > > held;
	stock::list < fonts::face > faces;
	gui::sheet sheet;
	stock::text why;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE || !gui::sheet_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet, why ) )
		return;

	for ( const gui::sheet_font& font : sheet.fonts ) {

		stock::list < uint8_t > given;
		fonts::face face;

		if ( serving_load ( stock::path_join ( links.root, font.path ), given ) != os::file_error::NONE || !fonts::face_open ( fonts::view { given.data ( ), given.count ( ) }, 0, face ) )
			return;

		held.push ( stock::move ( given ) );
		faces.push ( face );

	}

	for ( int32_t i = 0; !faces.empty ( ) && i < links.files.count ( ); i++ )
		if ( links.files [ i ].path.ends ( SPELLING_ENDING ) )
			checking_lacking ( links.files [ i ].path, path, faces, out );

}

void content::checking_lacking ( const stock::text& path, const stock::text& style, const stock::list < fonts::face >& faces, stock::list < check_finding >& out ) {

	stock::list < uint8_t > bytes;
	stock::list < uint32_t > codes;
	stock::list < uint32_t > lacking;
	gui::language_table table;
	stock::writer said;
	stock::text why;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE || !gui::strings_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), table, why ) )
		return;

	for ( const gui::language_string& one : table.strings )
		for ( const stock::text& form : one.forms )
			spelling_add ( form, codes );

	spelling_settle ( codes );

	for ( uint32_t code : codes ) {

		bool shown = !spelling_shown ( code );

		for ( int32_t i = 0; i < faces.count ( ) && !shown; i++ )
			shown = fonts::face_glyph ( faces [ i ], code ) != 0;

		if ( !shown )
			lacking.push ( code );

	}

	if ( lacking.empty ( ) )
		return;

	said.number ( lacking.count ( ) ).add ( lacking.count ( ) == 1 ? " character" : " characters" ).add ( " that no font of " ).add ( stock::path_name ( style ) ).add ( " has:" );

	for ( int32_t i = 0; i < lacking.count ( ) && i < CHECKING_LACKING_MOST; i++ )
		said.letter ( ' ' ).code ( lacking [ i ] );

	if ( lacking.count ( ) > CHECKING_LACKING_MOST )
		said.add ( " and " ).number ( lacking.count ( ) - CHECKING_LACKING_MOST ).add ( " more" );

	out.push ( check_finding { check_rule::LACKING, path, said.take ( ) } );

}

void content::checking_own ( const asset_links& links, check_memory& memory, stock::list < check_finding >& out ) {

	stock::list < int32_t > asked;
	stock::list < check_answer > fresh;
	jobs::pool on;

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		const link_file& one = links.files [ i ];
		uint64_t stamp = asking_stamp ( one.path );
		const check_answer* known = stamp != 0 ? memory.answers.find ( one.path ) : nullptr;

		if ( stamp != 0 && ( !known || !known->read || known->size != one.size || known->modified != one.modified || known->stamp != stamp ) )
			asked.push ( i );

	}

	fresh.resize ( asked.count ( ) );
	on.start ( asked.count ( ) > CHECKING_GRAIN ? 0 : 1 );
	jobs::parallel_for ( on, asked.count ( ), CHECKING_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ ) {

			const link_file& one = links.files [ asked [ static_cast < int32_t > ( i ) ] ];
			check_answer& made = fresh [ static_cast < int32_t > ( i ) ];
			stock::list < uint8_t > bytes;
			stock::text shown;

			made.size = one.size;
			made.modified = one.modified;
			made.stamp = asking_stamp ( one.path );
			made.read = os::file_load ( one.path, bytes ) == os::file_error::NONE;

			if ( made.read )
				asking_run ( one.path, stock::path_relative_to ( one.path, links.root, shown ) ? shown : one.path, bytes, made.notes );
			else
				made.notes.push ( asked_note { stock::text ( "it cannot be read" ), 0 } );

		}

	} );
	on.stop ( );
	memory.asked = asked.count ( );

	for ( int32_t i = 0; i < asked.count ( ); i++ )
		memory.answers.set ( links.files [ asked [ i ] ].path, stock::move ( fresh [ i ] ) );

	for ( const link_file& one : links.files ) {

		const check_answer* known = asking_stamp ( one.path ) != 0 ? memory.answers.find ( one.path ) : nullptr;

		for ( int32_t i = 0; known && i < known->notes.count ( ); i++ ) {

			const asked_note& note = known->notes [ i ];
			stock::writer said;

			if ( note.line > 0 )
				said.add ( "line " ).number ( note.line ).add ( ": " );

			out.push ( check_finding { check_rule::OWN, one.path, said.add ( note.words ).take ( ) } );

		}

	}

}

void content::checking_names ( const asset_links& links, const check_levels& levels, stock::list < check_finding >& out ) {

	for ( const link_file& one : links.files ) {

		stock::group < stock::text > said;

		for ( int32_t i = 0; levels.on ( check_rule::MISSING ) && i < one.missing.count ( ); i++ )
			if ( said.add ( one.missing [ i ] ) )
				out.push ( check_finding { check_rule::MISSING, one.path, one.missing [ i ] } );

		for ( int32_t i = 0; levels.on ( check_rule::LETTERS ) && i < one.mentions.count ( ); i++ ) {

			const link_mention& mention = one.mentions [ i ];
			int32_t used = links_resolve ( links, one, mention );

			if ( used < 0 )
				continue;

			stock::text path = links.files [ used ].path;

			if ( mention.cue )
				path = stock::path_join ( stock::path_parent ( path ), stock::path_stem ( path ) );

			if ( !checking_spelled ( mention.words, path ) && !checking_spelled ( links_unescape ( mention.words ), path ) && said.add ( path ) )
				out.push ( check_finding { check_rule::LETTERS, one.path, links.files [ used ].path } );

		}

	}

}

bool content::checking_spelled ( const stock::text& words, const stock::text& path ) {

	stock::text named = links_key ( stock::path_name ( path ) );
	stock::text folded = links_key ( words );
	int32_t at = folded.size ( ) - named.size ( );
	int32_t from = path.size ( ) - named.size ( );

	while ( at >= 0 && !( folded.part ( at, named.size ( ) ) == named ) )
		at--;

	if ( at < 0 )
		return true;

	for ( int32_t i = 0; i < named.size ( ); i++ )
		if ( words [ at + i ] != path [ from + i ] )
			return false;

	for ( at--, from--; at > 0 && from > 0; ) {

		bool parted = ( words [ at ] == '/' || words [ at ] == '\\' ) && path [ from ] == '/';
		int32_t length = 0;

		if ( !parted )
			return true;

		at--;
		from--;

		while ( at - length >= 0 && from - length >= 0 && folded [ at - length ] == stock::lower ( path [ from - length ] ) && path [ from - length ] != '/' )
			length++;

		if ( length == 0 || from - length < 0 || path [ from - length ] != '/' || ( at - length >= 0 && folded [ at - length ] != '/' && folded [ at - length ] != '\\' && !links_cut ( folded [ at - length ] ) ) )
			return true;

		for ( int32_t i = 0; i < length; i++ )
			if ( words [ at - i ] != path [ from - i ] )
				return false;

		at -= length;
		from -= length;

	}

	return true;

}

bool content::checking_plays ( const stock::text& path, const stock::list < uint8_t >& bytes, stock::text& why ) {

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	sound::sound_set set;
	sound::tone tone;
	sound::note_song song;
	sound::tracked_song tracked;
	sound::clip clip;

	if ( sound::sets_known ( path ) )
		return sound::sets_read ( letters, bytes.count ( ), set, why );

	if ( sound::tone_known ( path ) )
		return sound::tone_read ( letters, bytes.count ( ), tone, why );

	if ( sound::notes_known ( path ) )
		return sound::notes_read ( bytes.data ( ), bytes.count ( ), song, why );

	if ( sound::tracked_known ( path ) )
		return sound::tracked_read ( bytes.data ( ), bytes.count ( ), tracked, why );

	return sound::reading_clip ( bytes.data ( ), bytes.count ( ), clip, why );

}

bool content::checking_films ( const stock::text& path, stock::text& why ) {

	films::reader from;
	films::frame one;
	jobs::pool on;

	if ( !films::reader_open ( from, path, 0.0, why ) || !on.start ( 1 ) )
		return false;

	bool fine = true;

	for ( int32_t i = 0; i < CHECKING_FILM_FRAMES && fine; i++ )
		fine = films::reader_read ( from, static_cast < int32_t > ( static_cast < int64_t > ( i ) * ( from.frames - 1 ) / ( CHECKING_FILM_FRAMES - 1 ) ), on, one, why );

	on.stop ( );

	return fine;

}

bool content::checking_opens ( const stock::text& path, asset_kind kind, const stock::list < uint8_t >& bytes, stock::text& why ) {

	image::picture picture;
	models::model model;
	models::splat_cloud cloud;
	grid table;
	sound::caption_file captions;

	if ( sound::captions_known ( path ) )
		return sound::captions_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), captions, why );

	switch ( kind ) {

		case asset_kind::PICTURE:
			return image::decoding_read ( bytes.data ( ), bytes.count ( ), "", picture, why );

		case asset_kind::SOUND:
			return checking_plays ( path, bytes, why );

		case asset_kind::MODEL:
			return models::splats_is ( path ) ? models::splats_read ( bytes.data ( ), bytes.count ( ), stock::path_extension ( path ), cloud, why ) : models::loading_parse ( path, model, why );

		case asset_kind::SPLATS:
			return models::splats_read ( bytes.data ( ), bytes.count ( ), stock::path_extension ( path ), cloud, why );

		case asset_kind::MAP:
			return maps::loading_opens ( path, why );

		case asset_kind::TABLE:
			return grids_read ( path, bytes.data ( ), bytes.count ( ), table, why );

		case asset_kind::FILM:

			return checking_films ( path, why );

		case asset_kind::FONT:

			why = stock::text ( fonts::face_problem ( fonts::view { bytes.data ( ), bytes.count ( ) } ) );

			return why.empty ( );

		default:
			return true;

	}

}

bool content::checking_wanted ( const link_file& one ) {

	return one.kind != asset_kind::NONE || sound::captions_known ( one.path );

}

stock::text content::checking_styled ( const stock::text& path ) {

	stock::list < settled_setting > settled;

	serving_settled ( path, settled );

	for ( const settled_setting& one : settled )
		if ( stock::equal ( one.rule->name, "style" ) )
			return one.value;

	return stock::text ( );

}

uint64_t content::checking_stamp ( const link_file& one ) {

	taught_reader reader;

	if ( one.kind == asset_kind::FONT ) {

		stock::text style = checking_styled ( one.path );

		return stock::hash_bytes ( style.get ( ), style.size ( ) );

	}

	return teaching_find ( one.path, reader ) ? reader.stamp : 0;

}

void content::checking_read ( const link_file& one, check_file& out ) {

	stock::list < uint8_t > bytes;

	out = check_file ( );
	out.size = one.size;
	out.modified = one.modified;
	out.stamp = checking_stamp ( one );

	if ( one.kind == asset_kind::PICTURE && !mounting_fits ( one.path, DECODING_FILE_MOST, "a picture", out.why ) )
		return;

	if ( ( one.kind == asset_kind::MODEL || one.kind == asset_kind::SPLATS ) && !mounting_fits ( one.path, GATHER_FILE_MOST, "a model", out.why ) )
		return;

	if ( os::file_load ( one.path, bytes ) != os::file_error::NONE ) {

		out.why = stock::text ( "it cannot be read" );

		return;

	}

	out.hash = stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );

	if ( !serving_turn ( one.path, bytes, out.why ) )
		return;

	if ( one.kind == asset_kind::FONT )
		fonts::web_settle ( bytes );

	out.fine = checking_opens ( one.path, one.kind, bytes, out.why );

	stock::text style = out.fine && one.kind == asset_kind::FONT ? checking_styled ( one.path ) : stock::text ( );
	stock::list < uint8_t > styled;

	if ( !style.empty ( ) )
		out.fine = fonts::styling_write ( fonts::view { bytes.data ( ), bytes.count ( ) }, style, styled, out.why );

}

void content::checking_files ( const asset_links& links, const check_levels& levels, check_memory& memory, stock::list < check_finding >& out ) {

	stock::list < int32_t > unread;
	stock::list < check_file > fresh;
	jobs::pool on;

	memory.read = 0;

	if ( !levels.on ( check_rule::UNREADABLE ) && !levels.on ( check_rule::COPIES ) )
		return;

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		const link_file& one = links.files [ i ];
		const check_file* known = memory.files.find ( one.path );

		if ( checking_wanted ( one ) && ( !known || known->size != one.size || known->modified != one.modified || known->stamp != checking_stamp ( one ) || !known->fine ) )
			unread.push ( i );

	}

	fresh.resize ( unread.count ( ) );
	on.start ( unread.count ( ) > CHECKING_GRAIN ? 0 : 1 );
	jobs::parallel_for ( on, unread.count ( ), CHECKING_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			checking_read ( links.files [ unread [ static_cast < int32_t > ( i ) ] ], fresh [ static_cast < int32_t > ( i ) ] );

	} );
	on.stop ( );
	memory.read = unread.count ( );

	for ( int32_t i = 0; i < unread.count ( ); i++ )
		memory.files.set ( links.files [ unread [ i ] ].path, stock::move ( fresh [ i ] ) );

	for ( const link_file& one : links.files ) {

		const check_file* known = checking_wanted ( one ) && levels.on ( check_rule::UNREADABLE ) ? memory.files.find ( one.path ) : nullptr;

		if ( known && !known->fine )
			out.push ( check_finding { check_rule::UNREADABLE, one.path, known->why } );

	}

	if ( levels.on ( check_rule::COPIES ) )
		checking_copies ( links, memory, out );

}

void content::checking_copies ( const asset_links& links, const check_memory& memory, stock::list < check_finding >& out ) {

	stock::table < uint64_t, int32_t > first;

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		const link_file& one = links.files [ i ];
		const check_file* known = one.kind != asset_kind::NONE && one.size > 0 ? memory.files.find ( one.path ) : nullptr;

		if ( !known || known->hash == 0 )
			continue;

		const int32_t* before = first.find ( known->hash );

		if ( !before )
			first.set ( known->hash, i );
		else if ( links.files [ *before ].kind == one.kind && links.files [ *before ].size == one.size )
			out.push ( check_finding { check_rule::COPIES, one.path, links.files [ *before ].path } );

	}

}

void content::checking_apart ( const asset_links& links, const stock::list < game_part >& parts, stock::list < check_finding >& out ) {

	stock::list < int32_t > part_of;

	for ( const link_file& one : links.files ) {

		stock::text relative;

		part_of.push ( stock::path_relative_to ( one.path, links.root, relative ) ? parts_of ( parts, relative ) : -1 );

	}

	for ( int32_t i = 0; !parts.empty ( ) && i < links.files.count ( ); i++ )
		for ( int32_t used : links.files [ i ].uses )
			if ( links.files [ i ].role != link_role::CODE && part_of [ used ] >= 0 && part_of [ used ] != part_of [ i ] )
				out.push ( check_finding { check_rule::APART, links.files [ i ].path, stock::writer ( ).add ( stock::path_name ( links.files [ used ].path ) ).add ( " of the part " ).add ( parts [ part_of [ used ] ].name ).take ( ) } );

}

stock::text content::checking_said ( int32_t count ) {

	if ( count == 0 )
		return stock::text ( "nothing is wrong" );

	return stock::writer ( ).number ( count ).add ( count == 1 ? " thing to look at" : " things to look at" ).take ( );

}

stock::text content::checking_words ( const check_finding& one ) {

	stock::writer out;

	switch ( one.rule ) {

		case check_rule::MISSING:
			return out.add ( "names " ).add ( one.words ).add ( ", which is not there" ).take ( );

		case check_rule::UNREADABLE:
			return out.add ( "does not open: " ).add ( one.words ).take ( );

		case check_rule::LETTERS:
			return out.add ( "names " ).add ( stock::path_name ( one.words ) ).add ( " with other capital letters than the file has" ).take ( );

		case check_rule::COPIES:
			return out.add ( "holds the same as " ).add ( stock::path_name ( one.words ) ).take ( );

		case check_rule::APART:
			return out.add ( "uses " ).add ( one.words ).add ( ", which may not be there" ).take ( );

		case check_rule::OWN:
			return one.words;

		case check_rule::LACKING:
			return out.add ( "uses " ).add ( one.words ).take ( );

	}

	return out.take ( );

}

stock::text content::checking_line ( const check_finding& one, const stock::text& shown ) {

	return stock::writer ( ).add ( shown ).add ( one.rule == check_rule::OWN ? ": " : " " ).add ( checking_words ( one ) ).take ( );

}