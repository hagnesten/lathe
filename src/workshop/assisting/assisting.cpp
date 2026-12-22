#include "workshop/assisting/assisting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/naming/naming.h"
#include "workshop/recovering/recovering.h"
#include "workshop/sharing/orders/orders.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/formats/json/json.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::assisting_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{ .name = "assistant_command", .title = "Set the assistant's command", .description = "Sets the program that answers requests to the assistant, with its arguments. It reads the request from its input; {tools} becomes the path of a file that tells it how to reach Lathe's tools.", .keywords = "ai agent mcp chat program", .needs = ACTION_NEEDS_WINDOW, .journaled = false, .run = assisting_command, .arguments = {
			{ .name = "command", .tip = "The program and its arguments, with quotes around those that hold spaces; empty for none" }
		} },
		{ .name = "assistant_ask", .title = "Ask the assistant", .description = "Starts the assistant's program on a request. It works in the open scene with Lathe's tools, in its own name, and every change is a step that undo takes back.", .keywords = "ai agent mcp chat help request prompt", .needs = ACTION_NEEDS_WINDOW | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT, .journaled = false, .run = assisting_ask, .arguments = {
			{ .name = "request", .tip = "What it should do. The open scene and the selected entities are added at its end", .required = true }
		} },
		{ .name = "assistant_stop", .title = "Stop the assistant", .description = "Ends the assistant's program. What it changed so far stays.", .keywords = "ai agent mcp chat cancel end", .needs = ACTION_NEEDS_WINDOW, .journaled = false, .run = assisting_stop }
	};

	actions_rows ( registry, rows );

}

bool workshop::assisting_command ( action_context& at, const action_values& given, action_result& out ) {

	stock::text command ( given.get ( "command" ) );
	stock::list < stock::text > words;

	if ( !assisting_words ( command, stock::text ( ), words, out.message ) )
		return false;

	at.assistant->command = command;

	if ( !assisting_keep ( *at.assistant ) ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( at.assistant->file ).take ( );

		return false;

	}

	out.message = words.empty ( ) ? stock::text ( "no program answers as the assistant" ) : stock::writer ( ).add ( words [ 0 ] ).add ( " answers as the assistant" ).take ( );

	return true;

}

bool workshop::assisting_ask ( action_context& at, const action_values& given, action_result& out ) {

	assistant_session& of = *at.assistant;
	share_session& sharing = *at.sharing;
	stock::text root = browsing_root ( *at.game );
	stock::text tools = stock::path_normalize ( stock::path_join ( root, ASSISTING_TOOLS ) );
	stock::text request ( given.get ( "request" ) );
	stock::text lathe;
	stock::text invite;
	stock::list < stock::text > words;
	os::spawn_settings settings;

	if ( of.run.started ( ) ) {

		out.message = stock::text ( "the assistant is still at work; stop it first" );

		return false;

	}

	if ( sharing.state != share_state::OFF && !sharing.hosting ) {

		out.message = stock::text ( "only the editor that shares the scene can ask an assistant to work in it" );

		return false;

	}

	if ( !assisting_words ( of.command, tools, words, out.message ) )
		return false;

	if ( words.empty ( ) ) {

		out.message = stock::text ( "name the program that answers in the Assistant view first" );

		return false;

	}

	bool shares = sharing.state == share_state::OFF;

	if ( shares ) {

		stock::text name;
		action_values host;

		actions_parse ( "share_start reach=computer name=Host port=0", name, host, out.message );

		if ( !orders_start ( at, host, out ) )
			return false;

	}

	bool fine = sharing_welcome ( sharing, invite ) && recovering_home ( stock::path_join ( root, ORDERS_HOME ) ) && os::program_path ( lathe ) == os::file_error::NONE;
	stock::text terminal = stock::writer ( ).add ( stock::path_stem ( lathe ) ).add ( ".com" ).take ( );

	terminal = stock::path_join ( stock::path_parent ( lathe ), terminal );

	stock::text described = assisting_tools ( os::file_exists ( terminal ) ? terminal : lathe, at.game->file, invite );

	of.shares = shares;
	of.tools = tools;
	of.taken = 0;
	of.activities = sharing.activities;
	settings.program = words [ 0 ];
	settings.folder = root;
	settings.input = assisting_request ( at, request );

	for ( int32_t i = 1; i < words.count ( ); i++ )
		settings.arguments.push ( words [ i ] );

	if ( !fine || os::file_replace ( tools, described.get ( ), described.size ( ) ) != os::file_error::NONE ) {

		assisting_end ( of, sharing, os::clock_now ( ) );
		out.message = stock::writer ( ).add ( "cannot write " ).add ( tools ).take ( );

		return false;

	}

	if ( !of.run.start ( settings ) ) {

		assisting_end ( of, sharing, os::clock_now ( ) );
		out.message = stock::writer ( ).add ( "cannot start " ).add ( words [ 0 ] ).take ( );

		return false;

	}

	assisting_add ( of, assistant_voice::ASKED, request );
	out.message = stock::text ( "asked the assistant" );

	return true;

}

bool workshop::assisting_stop ( action_context& at, const action_values&, action_result& out ) {

	assistant_session& of = *at.assistant;

	if ( !of.run.started ( ) ) {

		out.message = stock::text ( "the assistant is not at work" );

		return false;

	}

	of.run.kill ( );
	assisting_take ( of, true );
	assisting_end ( of, *at.sharing, os::clock_now ( ) );
	assisting_add ( of, assistant_voice::FAILED, stock::text ( "Stopped" ) );
	out.message = stock::text ( "stopped the assistant" );

	return true;

}

bool workshop::assisting_words ( const stock::text& command, const stock::text& tools, stock::list < stock::text >& out, stock::text& why ) {

	int32_t at = 0;

	out.clear ( );

	while ( at < command.size ( ) ) {

		stock::writer word;
		bool quoted = false;

		if ( command [ at ] == ' ' || command [ at ] == '\t' ) {

			at++;

			continue;

		}

		while ( at < command.size ( ) && ( quoted || ( command [ at ] != ' ' && command [ at ] != '\t' ) ) ) {

			if ( command [ at ] == '"' )
				quoted = !quoted;
			else
				word.letter ( command [ at ] );

			at++;

		}

		if ( quoted ) {

			why = stock::text ( "a quote in the command does not end" );

			return false;

		}

		stock::text whole = word.take ( );
		int32_t hole = whole.find ( "{tools}" );

		if ( hole >= 0 )
			whole = stock::writer ( ).add ( whole.part ( 0, hole ) ).add ( tools ).add ( whole.part ( hole + 7, whole.size ( ) - hole - 7 ) ).take ( );

		out.push ( whole );

	}

	return true;

}

stock::text workshop::assisting_tools ( const stock::text& lathe, const stock::text& project, const stock::text& invite ) {

	stock::json_writer made;

	stock::json_begin_object ( made );
	stock::json_key ( made, "mcpServers" );
	stock::json_begin_object ( made );
	stock::json_key ( made, "lathe" );
	stock::json_begin_object ( made );
	stock::json_key ( made, "command" );
	stock::json_write_text ( made, lathe.get ( ), lathe.size ( ) );
	stock::json_key ( made, "args" );
	stock::json_begin_list ( made );
	stock::json_write_text ( made, "--mcp" );
	stock::json_write_text ( made, "--project" );
	stock::json_write_text ( made, project.get ( ), project.size ( ) );
	stock::json_write_text ( made, "--join" );
	stock::json_write_text ( made, invite.get ( ), invite.size ( ) );
	stock::json_end ( made );
	stock::json_end ( made );
	stock::json_end ( made );
	stock::json_end ( made );

	return made.out.take ( );

}

stock::text workshop::assisting_request ( const action_context& at, const stock::text& request ) {

	stock::writer words;

	words.add ( request ).add ( "\n\nThe scene " ).add ( stock::path_name ( at.doc->name ) ).add ( " is open in Lathe." );

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( one.valid ( ) )
			words.add ( "\nSelected: " ).add ( naming_title ( *at.doc->in, one ) ).add ( " @" ).natural ( id );

	}

	return words.letter ( '\n' ).take ( );

}

bool workshop::assisting_update ( assistant_session& of, share_session& sharing, int64_t now ) {

	if ( !of.run.started ( ) )
		return false;

	bool ended = of.run.wait ( 0 );
	int64_t fresh = stock::min ( sharing.activities - of.activities, static_cast < int64_t > ( sharing.activity.count ( ) ) );

	for ( int32_t i = sharing.activity.count ( ) - static_cast < int32_t > ( fresh ); i < sharing.activity.count ( ); i++ ) {

		const share_activity& one = sharing.activity [ i ];

		if ( one.person == sharing.welcomed )
			assisting_add ( of, one.fine ? assistant_voice::DID : assistant_voice::FAILED, stock::writer ( ).add ( one.tool ).letter ( ' ' ).add ( one.summary ).add ( one.summary.empty ( ) ? "" : ": " ).add ( one.result ).take ( ) );

	}

	of.activities = sharing.activities;
	assisting_take ( of, ended );

	if ( !ended )
		return false;

	int32_t code = of.run.exit_code ( );

	if ( code != 0 ) {

		stock::text why = of.run.error_text ( );

		if ( !why.empty ( ) )
			assisting_add ( of, assistant_voice::FAILED, why );

		assisting_add ( of, assistant_voice::FAILED, stock::writer ( ).add ( "The program ended with code " ).number ( code ).take ( ) );

	}

	assisting_end ( of, sharing, now );

	return true;

}

void workshop::assisting_take ( assistant_session& of, bool ended ) {

	const stock::list < char >& said = of.run.output ( );
	int32_t end = said.count ( );

	if ( !ended )
		while ( end > of.taken && said [ end - 1 ] != '\n' )
			end--;

	if ( end > of.taken )
		assisting_add ( of, assistant_voice::SAID, stock::text ( said.data ( ) + of.taken, end - of.taken ) );

	of.taken = end;

}

void workshop::assisting_end ( assistant_session& of, share_session& sharing, int64_t now ) {

	of.run.close ( );

	if ( !of.tools.empty ( ) )
		os::file_remove ( of.tools );

	of.tools = stock::text ( );

	bool others = false;

	for ( const share_person& one : sharing.people )
		others = others || one.id != sharing.welcomed;

	if ( of.shares && !others )
		sharing_stop ( sharing, share_refusal::NONE, now );
	else
		sharing_welcome_end ( sharing, now );

	of.shares = false;

}

void workshop::assisting_add ( assistant_session& of, assistant_voice voice, const stock::text& words ) {

	assistant_line made;
	stock::writer clean;
	int32_t end = words.size ( );

	while ( end > 0 && ( words [ end - 1 ] == '\n' || words [ end - 1 ] == '\r' ) )
		end--;

	for ( int32_t i = 0; i < end; i++ )
		if ( words [ i ] == '\n' || words [ i ] == '\t' || static_cast < uint8_t > ( words [ i ] ) >= 32 )
			clean.letter ( words [ i ] );

	made.voice = voice;
	made.words = clean.take ( );

	if ( of.lines.count ( ) == ASSISTING_LINES_MOST )
		of.lines.remove ( 0 );

	of.lines.push ( stock::move ( made ) );
	of.added++;

}

void workshop::assisting_read ( assistant_session& of ) {

	stock::list < uint8_t > bytes;
	stock::lines_document kept;

	if ( os::file_load ( of.file, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), kept ) )
		return;

	for ( int32_t i = 0; i < stock::lines_count ( kept ); i++ )
		if ( stock::lines_word_is ( kept, i, 0, "command" ) && stock::lines_tokens ( kept, i ) == 2 )
			of.command = stock::text ( stock::lines_letters ( kept, stock::lines_token_at ( kept, i, 1 ) ) );

}

bool workshop::assisting_keep ( const assistant_session& of ) {

	stock::lines_writer lines;

	if ( of.file.empty ( ) )
		return true;

	stock::text folder = stock::path_parent ( of.file );

	stock::lines_word ( lines, "lathe" );
	stock::lines_word ( lines, "assistant" );
	stock::lines_integer ( lines, 1 );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "command" );
	stock::lines_text ( lines, of.command.get ( ), of.command.size ( ) );
	stock::lines_end ( lines );

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE )
		return false;

	return os::file_replace ( of.file, lines.out.get ( ), lines.out.size ( ) ) == os::file_error::NONE;

}