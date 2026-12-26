#include "workshop/project/project.h"
#include "world/tags/tags.h"
#include "content/depot/speaking/speaking.h"
#include "content/fetching/web/web.h"
#include "ship/manifest/manifest.h"
#include "ship/prompting/prompting.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const workshop::project_text workshop::project_texts [ PROJECT_TEXTS ] = {
	{ "name", &project::name, true, ship::manifest_file_name },
	{ "scene", &project::scene, true, project_filled },
	{ "module", &project::module, true, project_filled },
	{ "actions", &project::actions },
	{ "style", &project::style },
	{ "strings", &project::strings },
	{ "language", &project::language, false, project_filled },
	{ "mixer", &project::mixer },
	{ "cache", &project::cache },
	{ "vault", &project::vault },
	{ "host", &project::host },
	{ "console", &project::console, false, ship::prompting_key }
};

bool workshop::project_filled ( const stock::text& value ) {

	return !value.empty ( );

}

const workshop::project_text* workshop::project_text_of ( const stock::text& field ) {

	for ( const project_text& one : project_texts )
		if ( field == one.field )
			return &one;

	return nullptr;

}

void workshop::project_write ( const project& made, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "project" );
	stock::lines_integer ( out, PROJECT_VERSION );
	stock::lines_end ( out );

	for ( const project_text& one : project_texts ) {

		const stock::text& value = made.*one.value;

		if ( !one.needed && value.empty ( ) )
			continue;

		stock::lines_word ( out, one.field );
		stock::lines_text ( out, value.get ( ), value.size ( ) );
		stock::lines_end ( out );

	}


	stock::lines_word ( out, "window" );
	stock::lines_integer ( out, made.width );
	stock::lines_integer ( out, made.height );

	if ( made.windowed )
		stock::lines_word ( out, MANIFEST_WINDOWED );

	stock::lines_end ( out );

	if ( made.players > 1 ) {

		stock::lines_word ( out, "players" );
		stock::lines_integer ( out, made.players );
		stock::lines_end ( out );

	}

	if ( made.compiler != code::build_compiler::CLANG ) {

		stock::lines_word ( out, "compiler" );
		stock::lines_word ( out, code::build_compiler_name ( made.compiler ) );
		stock::lines_end ( out );

	}

	if ( made.guarded ) {

		stock::lines_word ( out, "guard" );
		stock::lines_word ( out, "on" );
		stock::lines_end ( out );

	}

	if ( made.pictures != graphics::pack_care::GOOD ) {

		stock::lines_word ( out, "pictures" );
		stock::lines_word ( out, graphics::pack_care_names [ static_cast < int32_t > ( made.pictures ) ] );
		stock::lines_end ( out );

	}

	if ( made.sketches != play::sketch_shipped::OUT ) {

		stock::lines_word ( out, SKETCHES_WORD );
		stock::lines_word ( out, play::sketches_ways [ static_cast < int32_t > ( made.sketches ) ] );
		stock::lines_end ( out );

	}

	for ( int32_t i = 0; i < CHECKING_RULES; i++ ) {

		if ( made.checks.of [ i ] == content::check_levels ( ).of [ i ] )
			continue;

		stock::lines_word ( out, "check" );
		stock::lines_word ( out, content::checking_facts [ i ].name );
		stock::lines_word ( out, content::checking_levels [ static_cast < int32_t > ( made.checks.of [ i ] ) ] );
		stock::lines_end ( out );

	}

	content::parts_write ( made.parts, out );
	content::intros_write ( made.intros, out );
	world::tags_write ( made.tags, out );
	tools::budgets_write ( made.budgets, out );
	play::timing_write ( made.time, out );
	play::meeting_write ( made.layers, out );
	net::rules_write ( made.online, out );

}

bool workshop::project_check_read ( const stock::lines_document& document, int32_t line, content::check_levels& out ) {

	for ( int32_t rule = 0; stock::lines_tokens ( document, line ) == 3 && rule < CHECKING_RULES; rule++ )
		for ( int32_t level = 0; stock::lines_word_is ( document, line, 1, content::checking_facts [ rule ].name ) && level < CHECKING_LEVELS; level++ )
			if ( stock::lines_word_is ( document, line, 2, content::checking_levels [ level ] ) ) {

				out.of [ rule ] = static_cast < content::check_level > ( level );

				return true;

			}

	return false;

}

bool workshop::project_read ( const char* letters, int32_t size, project& out, stock::text& why ) {

	stock::lines_document document;

	out = project ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).get ( ) );

		return false;

	}

	if ( !stock::lines_heads ( document, "project" ) ) {

		why = stock::text ( "line 1: not a Lathe project" );

		return false;

	}

	if ( stock::lines_version ( document ) != PROJECT_VERSION ) {

		why = stock::text ( "line 1: a project of another version" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		stock::text problem;

		if ( !project_read_line ( document, line, out, problem ) ) {

			why = stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": " ).add ( problem ).take ( );

			return false;

		}

	}

	for ( const project_text& one : project_texts ) {

		if ( one.needed && ( out.*one.value ).empty ( ) ) {

			why = stock::text ( "a project names its game, its scene and its module" );

			return false;

		}

	}

	return true;

}

bool workshop::project_read_line ( const stock::lines_document& document, int32_t line, project& out, stock::text& why ) {

	bool fine = false;

	if ( net::rules_line ( document, line ) )
		return net::rules_read ( document, line, out.online, why );

	if ( stock::lines_word_is ( document, line, 0, "system" ) )
		return play::timing_rule_read ( document, line, out.time, why );

	if ( stock::lines_word_is ( document, line, 0, "layer" ) )
		return play::meeting_read ( document, line, out.layers, why );

	if ( stock::lines_word_is ( document, line, 0, "simulation" ) )
		return play::timing_read ( document, line, out.time, why );

	if ( stock::lines_word_is ( document, line, 0, PARTS_WORD ) )
		return content::parts_read ( document, line, out.parts, why );

	if ( stock::lines_word_is ( document, line, 0, INTROS_WORD ) )
		return content::intros_read ( document, line, out.intros, why );

	if ( stock::lines_word_is ( document, line, 0, TAGS_WORD ) )
		return world::tags_read ( document, line, out.tags, why );

	if ( stock::lines_word_is ( document, line, 0, BUDGETS_WORD ) )
		return tools::budgets_read ( document, line, out.budgets, why );

	for ( const project_text& one : project_texts )
		if ( stock::lines_word_is ( document, line, 0, one.field ) )
			fine = ship::manifest_text ( document, line, out.*one.value ) && ( !one.fits || one.fits ( out.*one.value ) );

	if ( stock::lines_word_is ( document, line, 0, "compiler" ) ) {

		bool own = stock::lines_word_is ( document, line, 1, "lathe" );

		fine = stock::lines_tokens ( document, line ) == 2 && ( own || stock::lines_word_is ( document, line, 1, "clang" ) );
		out.compiler = own ? code::build_compiler::LATHE : code::build_compiler::CLANG;

	} else if ( stock::lines_word_is ( document, line, 0, "guard" ) ) {

		out.guarded = stock::lines_word_is ( document, line, 1, "on" );
		fine = stock::lines_tokens ( document, line ) == 2 && ( out.guarded || stock::lines_word_is ( document, line, 1, "off" ) );

	} else if ( stock::lines_word_is ( document, line, 0, "pictures" ) ) {

		const stock::lines_token* said = stock::lines_token_at ( document, line, 1 );

		fine = said && stock::lines_tokens ( document, line ) == 2 && graphics::packs_care_read ( stock::text ( stock::lines_letters ( document, said ), said->text_size ), out.pictures );

	} else if ( stock::lines_word_is ( document, line, 0, SKETCHES_WORD ) ) {

		const stock::lines_token* said = stock::lines_token_at ( document, line, 1 );

		fine = said && stock::lines_tokens ( document, line ) == 2 && play::sketches_way ( stock::text ( stock::lines_letters ( document, said ), said->text_size ), out.sketches );

	} else if ( stock::lines_word_is ( document, line, 0, "window" ) ) {

		fine = project_read_whole ( document, line, 1, MANIFEST_SMALLEST, MANIFEST_LARGEST, out.width ) && project_read_whole ( document, line, 2, MANIFEST_SMALLEST, MANIFEST_LARGEST, out.height ) && ship::manifest_windowed ( document, line, out.windowed );

	} else if ( stock::lines_word_is ( document, line, 0, "players" ) ) {

		fine = project_read_whole ( document, line, 1, 1, PROJECT_PLAYERS_MOST, out.players );

	}

	if ( stock::lines_word_is ( document, line, 0, "check" ) )
		fine = project_check_read ( document, line, out.checks );

	if ( !fine )
		why = stock::writer ( ).add ( "expected name with a plain file name, scene, module, actions, style, strings, mixer, cache or vault with a path, host with a web address, language with a code, console with a key such as F1, window with a width and height and windowed for a game that starts in a window, players from 1 to " ).number ( PROJECT_PLAYERS_MOST ).add ( ", compiler lathe or clang, guard on or off, pictures plain, quick, good or best, sketches out, hidden or shown, a physics layer, check with missing, unreadable, letters, copies or parts and off, say or stop, part with a name and a folder, intro with a film, tag with a name, memory with a kind and megabytes, or simulation or network settings" ).take ( );

	return fine;

}

bool workshop::project_read_whole ( const stock::lines_document& document, int32_t line, int32_t at, int32_t least, int32_t most, int32_t& out ) {

	const stock::lines_token* token = stock::lines_token_at ( document, line, at );

	if ( !token || !token->whole || token->integer < least || token->integer > most )
		return false;

	out = static_cast < int32_t > ( token->integer );

	return true;

}

bool workshop::project_open ( const stock::text& path, project& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text problem;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read the project " ).add ( path ).get ( ) );

		return false;

	}

	if ( !project_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, problem ) ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( ", " ).add ( problem ).get ( ) );

		return false;

	}

	out.file = code::build_absolute ( path );
	out.folder = stock::path_parent ( out.file );

	return true;

}

bool workshop::project_locate ( const stock::text& path, stock::text& out, stock::text& why ) {

	if ( path.empty ( ) ) {

		why = stock::text ( "give the project's file or folder" );

		return false;

	}

	if ( !os::file_is_folder ( path ) ) {

		if ( !path.ends ( PROJECT_EXTENSION ) ) {

			why = stock::text ( stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is not a " ).add ( PROJECT_EXTENSION ).add ( " file" ).get ( ) );

			return false;

		}

		out = path;

		return true;

	}

	stock::text places [ 2 ] = { path, stock::path_join ( path, "project" ) };

	for ( const stock::text& place : places ) {

		stock::list < os::folder_entry > entries;
		stock::text found;
		int32_t count = 0;

		if ( os::folder_list ( place, entries ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& one : entries ) {

			if ( one.folder || !one.name.ends ( PROJECT_EXTENSION ) )
				continue;

			found = stock::path_join ( place, one.name );
			count++;

		}

		if ( count == 1 ) {

			out = found;

			return true;

		}

		if ( count > 1 ) {

			why = stock::text ( stock::writer ( ).add ( place ).add ( " holds more than one " ).add ( PROJECT_EXTENSION ).add ( " file; pick one" ).get ( ) );

			return false;

		}

	}

	why = stock::text ( stock::writer ( ).add ( "no " ).add ( PROJECT_EXTENSION ).add ( " file in " ).add ( path ).get ( ) );

	return false;

}

stock::text workshop::project_path ( const project& made, const stock::text& relative ) {

	if ( relative.empty ( ) || stock::path_is_absolute ( relative ) )
		return relative;

	return stock::path_join ( made.folder, relative );

}

stock::text workshop::project_vault ( const project& made ) {

	return content::web_is ( made.vault ) ? made.vault : stock::path_normalize ( project_path ( made, made.vault ) );

}

stock::text workshop::project_cache ( const project& made ) {

	return content::speaking_is ( made.cache ) ? made.cache : project_path ( made, made.cache );

}