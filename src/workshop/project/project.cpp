#include "workshop/project/project.h"
#include "ship/manifest/manifest.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::project_write ( const project& made, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "project" );
	stock::lines_integer ( out, PROJECT_VERSION );
	stock::lines_end ( out );
	stock::lines_word ( out, "name" );
	stock::lines_text ( out, made.name.get ( ), made.name.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "scene" );
	stock::lines_text ( out, made.scene.get ( ), made.scene.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "module" );
	stock::lines_text ( out, made.module.get ( ), made.module.size ( ) );
	stock::lines_end ( out );

	if ( !made.actions.empty ( ) ) {

		stock::lines_word ( out, "actions" );
		stock::lines_text ( out, made.actions.get ( ), made.actions.size ( ) );
		stock::lines_end ( out );

	}

	if ( !made.style.empty ( ) ) {

		stock::lines_word ( out, "style" );
		stock::lines_text ( out, made.style.get ( ), made.style.size ( ) );
		stock::lines_end ( out );

	}

	if ( !made.strings.empty ( ) ) {

		stock::lines_word ( out, "strings" );
		stock::lines_text ( out, made.strings.get ( ), made.strings.size ( ) );
		stock::lines_end ( out );

	}

	if ( !made.language.empty ( ) ) {

		stock::lines_word ( out, "language" );
		stock::lines_text ( out, made.language.get ( ), made.language.size ( ) );
		stock::lines_end ( out );

	}

	if ( !made.mixer.empty ( ) ) {

		stock::lines_word ( out, "mixer" );
		stock::lines_text ( out, made.mixer.get ( ), made.mixer.size ( ) );
		stock::lines_end ( out );

	}

	stock::lines_word ( out, "window" );
	stock::lines_integer ( out, made.width );
	stock::lines_integer ( out, made.height );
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

	play::timing_write ( made.time, out );
	net::rules_write ( made.online, out );

}

bool workshop::project_read ( const char* letters, int32_t size, project& out, stock::text& why ) {

	stock::lines_document document;

	out = project ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).get ( ) );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( document, 0, 2 );

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "project" ) ) {

		why = stock::text ( "line 1: not a Lathe project" );

		return false;

	}

	if ( !version || version->kind != stock::lines_kind::NUMBER || version->integer != PROJECT_VERSION ) {

		why = stock::text ( "line 1: a project of another version" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		bool fine = true;

		if ( stock::lines_word_is ( document, line, 0, "name" ) ) {

			fine = ship::manifest_text ( document, line, out.name ) && ship::manifest_file_name ( out.name );

		} else if ( stock::lines_word_is ( document, line, 0, "scene" ) ) {

			fine = ship::manifest_text ( document, line, out.scene ) && !out.scene.empty ( );

		} else if ( stock::lines_word_is ( document, line, 0, "module" ) ) {

			fine = ship::manifest_text ( document, line, out.module ) && !out.module.empty ( );

		} else if ( stock::lines_word_is ( document, line, 0, "actions" ) ) {

			fine = ship::manifest_text ( document, line, out.actions );

		} else if ( stock::lines_word_is ( document, line, 0, "style" ) ) {

			fine = ship::manifest_text ( document, line, out.style );

		} else if ( stock::lines_word_is ( document, line, 0, "strings" ) ) {

			fine = ship::manifest_text ( document, line, out.strings );

		} else if ( stock::lines_word_is ( document, line, 0, "language" ) ) {

			fine = ship::manifest_text ( document, line, out.language ) && !out.language.empty ( );
		} else if ( stock::lines_word_is ( document, line, 0, "mixer" ) ) {

			fine = ship::manifest_text ( document, line, out.mixer );

		} else if ( stock::lines_word_is ( document, line, 0, "compiler" ) ) {

			fine = stock::lines_tokens ( document, line ) == 2 && ( stock::lines_word_is ( document, line, 1, "lathe" ) || stock::lines_word_is ( document, line, 1, "clang" ) );
			out.compiler = stock::lines_word_is ( document, line, 1, "lathe" ) ? code::build_compiler::LATHE : code::build_compiler::CLANG;

		} else if ( stock::lines_word_is ( document, line, 0, "window" ) ) {

			const stock::lines_token* wide = stock::lines_token_at ( document, line, 1 );
			const stock::lines_token* tall = stock::lines_token_at ( document, line, 2 );

			fine = wide && tall && wide->whole && tall->whole && wide->integer >= MANIFEST_SMALLEST && tall->integer >= MANIFEST_SMALLEST && wide->integer <= MANIFEST_LARGEST && tall->integer <= MANIFEST_LARGEST;

			if ( fine ) {

				out.width = static_cast < int32_t > ( wide->integer );
				out.height = static_cast < int32_t > ( tall->integer );

			}

		} else if ( stock::lines_word_is ( document, line, 0, "players" ) ) {

			const stock::lines_token* many = stock::lines_token_at ( document, line, 1 );

			fine = many && many->whole && many->integer >= 1 && many->integer <= PROJECT_PLAYERS_MOST;

			if ( fine )
				out.players = static_cast < int32_t > ( many->integer );

		} else if ( stock::lines_word_is ( document, line, 0, "simulation" ) || stock::lines_word_is ( document, line, 0, "system" ) || stock::lines_word_is ( document, line, 0, "network" ) ) {

			stock::text problem;
			bool read = false;

			if ( stock::lines_word_is ( document, line, 0, "network" ) )
				read = net::rules_read ( document, line, out.online, problem );
			else if ( stock::lines_word_is ( document, line, 0, "system" ) )
				read = play::timing_rule_read ( document, line, out.time, problem );
			else
				read = play::timing_read ( document, line, out.time, problem );

			if ( !read ) {

				why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": " ).add ( problem ).get ( ) );

				return false;

			}

		} else {

			fine = false;

		}

		if ( !fine ) {

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": expected name with a plain file name, scene, module, actions, style, strings or mixer with a path, language with a code, window with a width and height, players from 1 to 4, compiler lathe or clang, or simulation or network settings" ).get ( ) );

			return false;

		}

	}

	if ( out.name.empty ( ) || out.scene.empty ( ) || out.module.empty ( ) ) {

		why = stock::text ( "a project names its game, its scene and its module" );

		return false;

	}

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