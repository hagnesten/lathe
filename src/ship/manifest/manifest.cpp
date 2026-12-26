#include "ship/manifest/manifest.h"
#include "ship/prompting/prompting.h"
#include "world/tags/tags.h"
#include "content/fetching/downloads/downloads.h"
#include "stock/strings/writer/writer.h"

void ship::manifest_write ( const game_manifest& game, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "game" );
	stock::lines_integer ( out, MANIFEST_VERSION );
	stock::lines_end ( out );
	stock::lines_word ( out, "name" );
	stock::lines_text ( out, game.name.get ( ), game.name.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "scene" );
	stock::lines_text ( out, game.scene.get ( ), game.scene.size ( ) );
	stock::lines_end ( out );

	if ( !game.scene_path.empty ( ) && !( game.scene_path == game.scene ) ) {

		stock::lines_word ( out, "scene_path" );
		stock::lines_text ( out, game.scene_path.get ( ), game.scene_path.size ( ) );
		stock::lines_end ( out );

	}

	stock::lines_word ( out, "module" );
	stock::lines_text ( out, game.module.get ( ), game.module.size ( ) );
	stock::lines_end ( out );

	if ( !game.actions.empty ( ) ) {

		stock::lines_word ( out, "actions" );
		stock::lines_text ( out, game.actions.get ( ), game.actions.size ( ) );
		stock::lines_end ( out );

	}

	if ( !game.style.empty ( ) ) {

		stock::lines_word ( out, "style" );
		stock::lines_text ( out, game.style.get ( ), game.style.size ( ) );
		stock::lines_end ( out );

	}

	if ( !game.strings.empty ( ) ) {

		stock::lines_word ( out, "strings" );
		stock::lines_text ( out, game.strings.get ( ), game.strings.size ( ) );
		stock::lines_end ( out );

	}

	if ( !game.language.empty ( ) ) {

		stock::lines_word ( out, "language" );
		stock::lines_text ( out, game.language.get ( ), game.language.size ( ) );
		stock::lines_end ( out );

	}

	if ( !game.mixer.empty ( ) ) {

		stock::lines_word ( out, "mixer" );
		stock::lines_text ( out, game.mixer.get ( ), game.mixer.size ( ) );
		stock::lines_end ( out );

	}

	stock::lines_word ( out, "window" );
	stock::lines_integer ( out, game.width );
	stock::lines_integer ( out, game.height );

	if ( game.windowed )
		stock::lines_word ( out, MANIFEST_WINDOWED );

	stock::lines_end ( out );

	if ( !game.console.empty ( ) ) {

		stock::lines_word ( out, "console" );
		stock::lines_text ( out, game.console.get ( ), game.console.size ( ) );
		stock::lines_end ( out );

	}

	if ( game.sketches != play::sketch_shipped::OUT ) {

		stock::lines_word ( out, SKETCHES_WORD );
		stock::lines_word ( out, play::sketches_ways [ static_cast < int32_t > ( game.sketches ) ] );
		stock::lines_end ( out );

	}

	content::parts_write ( game.parts, out );
	content::intros_write ( game.intros, out );
	world::tags_write ( game.tags, out );

	if ( !game.host.empty ( ) ) {

		stock::lines_word ( out, "host" );
		stock::lines_text ( out, game.host.get ( ), game.host.size ( ) );
		stock::lines_end ( out );

	}

	for ( const manifest_pack& one : game.packs ) {

		stock::text sum = content::download_sum_text ( one.sum );

		stock::lines_word ( out, "pack" );
		stock::lines_text ( out, one.part.get ( ), one.part.size ( ) );
		stock::lines_integer ( out, one.number );
		stock::lines_integer ( out, one.size );
		stock::lines_text ( out, sum.get ( ), sum.size ( ) );
		stock::lines_end ( out );

	}
	play::timing_write ( game.time, out );
	play::meeting_write ( game.layers, out );
	net::rules_write ( game.rules, out );

	if ( game.server ) {

		stock::lines_word ( out, "server" );
		stock::lines_end ( out );

	}

}

bool ship::manifest_windowed ( const stock::lines_document& document, int32_t line, bool& out ) {

	int32_t words = stock::lines_tokens ( document, line );

	out = words == 4 && stock::lines_word_is ( document, line, 3, MANIFEST_WINDOWED );

	return words == 3 || out;

}

bool ship::manifest_read ( const char* letters, int32_t size, game_manifest& out, stock::text& why ) {

	stock::lines_document document;

	out = game_manifest ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( document, "game" ) ) {

		why = stock::text ( "line 1: not a Lathe game" );

		return false;

	}

	if ( stock::lines_version ( document ) != MANIFEST_VERSION ) {

		why = stock::text ( "line 1: a game of another version" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		stock::writer said;
		bool fine = true;

		if ( stock::lines_word_is ( document, line, 0, "name" ) ) {

			fine = manifest_text ( document, line, out.name );

		} else if ( stock::lines_word_is ( document, line, 0, "scene" ) ) {

			fine = manifest_text ( document, line, out.scene ) && manifest_file_name ( out.scene );

		} else if ( stock::lines_word_is ( document, line, 0, "scene_path" ) ) {

			fine = manifest_text ( document, line, out.scene_path ) && !out.scene_path.empty ( );

		} else if ( stock::lines_word_is ( document, line, 0, "module" ) ) {

			fine = manifest_text ( document, line, out.module ) && manifest_file_name ( out.module );

		} else if ( stock::lines_word_is ( document, line, 0, "actions" ) ) {

			fine = manifest_text ( document, line, out.actions ) && manifest_file_name ( out.actions );

		} else if ( stock::lines_word_is ( document, line, 0, "style" ) ) {

			fine = manifest_text ( document, line, out.style ) && manifest_file_name ( out.style );

		} else if ( stock::lines_word_is ( document, line, 0, "strings" ) ) {

			fine = manifest_text ( document, line, out.strings ) && manifest_file_name ( out.strings );

		} else if ( stock::lines_word_is ( document, line, 0, "language" ) ) {

			fine = manifest_text ( document, line, out.language ) && !out.language.empty ( );

		} else if ( stock::lines_word_is ( document, line, 0, "console" ) ) {

			fine = manifest_text ( document, line, out.console ) && prompting_key ( out.console );

		} else if ( stock::lines_word_is ( document, line, 0, SKETCHES_WORD ) ) {

			const stock::lines_token* said = stock::lines_token_at ( document, line, 1 );

			fine = said && play::sketches_way ( stock::text ( stock::lines_letters ( document, said ), said->text_size ), out.sketches );

		} else if ( stock::lines_word_is ( document, line, 0, "mixer" ) ) {

			fine = manifest_text ( document, line, out.mixer ) && manifest_file_name ( out.mixer );

		} else if ( stock::lines_word_is ( document, line, 0, "host" ) ) {

			fine = manifest_text ( document, line, out.host );

		} else if ( stock::lines_word_is ( document, line, 0, "pack" ) ) {

			fine = manifest_pack_read ( document, line, out );

		} else if ( stock::lines_word_is ( document, line, 0, "window" ) ) {

			const stock::lines_token* wide = stock::lines_token_at ( document, line, 1 );
			const stock::lines_token* tall = stock::lines_token_at ( document, line, 2 );

			fine = wide && tall && wide->whole && tall->whole && wide->integer >= MANIFEST_SMALLEST && tall->integer >= MANIFEST_SMALLEST && wide->integer <= MANIFEST_LARGEST && tall->integer <= MANIFEST_LARGEST && manifest_windowed ( document, line, out.windowed );

			if ( fine ) {

				out.width = static_cast < int32_t > ( wide->integer );
				out.height = static_cast < int32_t > ( tall->integer );

			}

		} else if ( stock::lines_word_is ( document, line, 0, "simulation" ) || stock::lines_word_is ( document, line, 0, "system" ) || stock::lines_word_is ( document, line, 0, "layer" ) || stock::lines_word_is ( document, line, 0, PARTS_WORD ) || stock::lines_word_is ( document, line, 0, INTROS_WORD ) || stock::lines_word_is ( document, line, 0, TAGS_WORD ) || net::rules_line ( document, line ) ) {

			stock::text problem;
			bool read = false;

			if ( net::rules_line ( document, line ) )
				read = net::rules_read ( document, line, out.rules, problem );
			else if ( stock::lines_word_is ( document, line, 0, "layer" ) )
				read = play::meeting_read ( document, line, out.layers, problem );
			else if ( stock::lines_word_is ( document, line, 0, "system" ) )
				read = play::timing_rule_read ( document, line, out.time, problem );
			else if ( stock::lines_word_is ( document, line, 0, PARTS_WORD ) )
				read = content::parts_read ( document, line, out.parts, problem );
			else if ( stock::lines_word_is ( document, line, 0, INTROS_WORD ) )
				read = content::intros_read ( document, line, out.intros, problem );
			else if ( stock::lines_word_is ( document, line, 0, TAGS_WORD ) )
				read = world::tags_read ( document, line, out.tags, problem );
			else
				read = play::timing_read ( document, line, out.time, problem );

			if ( !read ) {

				why = stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": " ).add ( problem ).take ( );

				return false;

			}

		} else if ( stock::lines_word_is ( document, line, 0, "server" ) ) {

			fine = stock::lines_tokens ( document, line ) == 1;
			out.server = fine;

		} else {

			fine = false;

		}

		if ( !fine ) {

			said.add ( "line " ).number ( document.lines [ line ].number ).add ( ": expected name, scene, module, actions, style, strings or mixer with a file name beside the game, language with a code, window with a width and height, a part with a name and a folder, a tag with a name, host with a web address, a pack with its part, number, size and sum, a physics layer, simulation or network settings, or server alone" );
			why = stock::text ( said.get ( ), said.size ( ) );

			return false;

		}

	}

	if ( out.scene.empty ( ) || out.module.empty ( ) ) {

		why = stock::text ( "a game names its scene and its module" );

		return false;

	}

	return true;

}

bool ship::manifest_pack_read ( const stock::lines_document& document, int32_t line, game_manifest& out ) {

	const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );
	const stock::lines_token* number = stock::lines_token_at ( document, line, 2 );
	const stock::lines_token* size = stock::lines_token_at ( document, line, 3 );
	const stock::lines_token* sum = stock::lines_token_at ( document, line, 4 );
	manifest_pack made;

	if ( !name || !number || !size || !sum || name->kind != stock::lines_kind::TEXT || sum->kind != stock::lines_kind::TEXT || !number->whole || !size->whole || sum->text_size != MANIFEST_SUM * 2 )
		return false;

	made.part = stock::text ( stock::lines_letters ( document, name ), name->text_size );
	made.size = size->integer;

	if ( content::parts_find ( out.parts, made.part ) < 0 || number->integer < 0 || number->integer >= MANIFEST_PACKS_MOST || made.size <= 0 )
		return false;

	made.number = static_cast < int32_t > ( number->integer );

	if ( !content::download_sum_read ( stock::text ( stock::lines_letters ( document, sum ), sum->text_size ), made.sum ) )
		return false;

	out.packs.push ( made );

	return true;

}

bool ship::manifest_text ( const stock::lines_document& document, int32_t line, stock::text& out ) {

	const stock::lines_token* token = stock::lines_token_at ( document, line, 1 );

	if ( !token || token->kind != stock::lines_kind::TEXT || stock::lines_tokens ( document, line ) != 2 )
		return false;

	out = stock::text ( stock::lines_letters ( document, token ), token->text_size );

	return true;

}

bool ship::manifest_file_name ( const stock::text& name ) {

	if ( name.empty ( ) || name == "." || name == ".." )
		return false;

	for ( int32_t i = 0; i < name.size ( ); i++ )
		if ( name [ i ] == '/' || name [ i ] == '\\' || name [ i ] == ':' || static_cast < uint8_t > ( name [ i ] ) < 32 )
			return false;

	return true;

}