#include "workshop/sharing/orders/orders.h"
#include "workshop/browsing/browsing.h"
#include "workshop/playing/playing.h"
#include "workshop/recovering/recovering.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::orders_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{ .name = "share_start", .title = "Share this scene", .description = "Opens the scene to other editors, which see each other's changes as they are made. Answers with the invitation to send them. Nobody sees anything until share_allow lets them in.", .menu = "File/Share this scene", .keywords = "live together collaborate multiplayer session host invite", .needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT, .journaled = false, .run = orders_start, .arguments = {
			{ .name = "reach", .kind = argument_kind::CHOICE, .tip = "Who can join: editors on this computer, those that can reach its address, or anyone the project's relay leads here", .fallback = "computer", .choices = "computer network relay" },
			{ .name = "name", .tip = "The name the others see", .fallback = "Host" },
			{ .name = "port", .kind = argument_kind::WHOLE, .tip = "The UDP port to listen on; 0 picks a free one", .fallback = "27017", .least = 0.0, .most = 65535.0 }
		} },
		{ .name = "share_join", .title = "Join a shared scene", .description = "Joins the scene of another editor with the invitation it gave out. The game's project has to be open here too. The scene is opened once the host lets you in.", .keywords = "live together collaborate multiplayer session guest invite", .needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED, .journaled = false, .run = orders_join, .arguments = {
			{ .name = "invitation", .tip = "What the host's editor shows, such as KWPT-93XH/4TQ7-M2WD-R8NC, or here for the scene that an editor on this computer shares from the same project folder", .required = true },
			{ .name = "name", .tip = "The name the others see", .fallback = "Guest" }
		} },
		{ .name = "share_stop", .title = "Stop sharing", .description = "Leaves the shared scene. When the host does it, everyone keeps the scene as it is and goes on alone.", .menu = "File/Stop sharing", .keywords = "live together collaborate session leave end", .needs = ACTION_NEEDS_DOCUMENT, .journaled = false, .run = orders_stop },
		{ .name = "share_allow", .title = "Let someone in", .description = "Lets a person who asked to join in, or changes whether one who is in may edit. Only the host can.", .keywords = "live together session approve edit watch guest", .needs = ACTION_NEEDS_DOCUMENT, .journaled = false, .run = orders_allow, .arguments = {
			{ .name = "person", .kind = argument_kind::WHOLE, .tip = "The person's number, as share_status lists it", .required = true, .least = 1.0 },
			{ .name = "edit", .kind = argument_kind::TRUTH, .tip = "Whether the person may change the scene or only watch", .fallback = "false" }
		} },
		{ .name = "share_remove", .title = "Remove someone", .description = "Turns away a person who asked to join, or takes one who is in out of the session. Only the host can.", .keywords = "live together session kick refuse guest", .needs = ACTION_NEEDS_DOCUMENT, .journaled = false, .run = orders_remove, .arguments = {
			{ .name = "person", .kind = argument_kind::WHOLE, .tip = "The person's number, as share_status lists it", .required = true, .least = 1.0 }
		} },
		{ .name = "share_look", .title = "Look where someone looks", .description = "Moves the scene view to where a person in the shared scene looks. For a tool, which has no view, it selects and frames what the tool changed last.", .keywords = "live together session view camera person agent", .needs = ACTION_NEEDS_DOCUMENT, .journaled = false, .run = orders_look, .arguments = {
			{ .name = "person", .kind = argument_kind::WHOLE, .tip = "The person's number, as share_status lists it", .required = true, .least = 0.0 }
		} },
		{ .name = "share_follow", .title = "Follow someone", .description = "Keeps the scene view where a person in the shared scene looks, or on what a tool changes, until it is run again without a person.", .keywords = "live together session watch view camera person agent track", .needs = ACTION_NEEDS_DOCUMENT, .journaled = false, .run = orders_follow, .arguments = {
			{ .name = "person", .kind = argument_kind::WHOLE, .tip = "The person's number, as share_status lists it; without it nobody is followed", .least = 0.0 }
		} },
		{ .name = "share_status", .title = "Sharing status", .description = "Says whether the scene is shared, with the invitation when this editor is the host, and lists who is there with their number and whether they may edit.", .keywords = "live together session people who list", .needs = ACTION_NEEDS_DOCUMENT, .journaled = false, .run = orders_status }
	};

	actions_rows ( registry, rows );

}

bool workshop::orders_ready ( action_context& at, share_opening& how, action_result& out ) {

	if ( !at.sharing ) {

		out.message = stock::text ( "sharing needs the editor or lathe --mcp" );

		return false;

	}

	if ( !at.doc->beside.empty ( ) ) {

		out.message = stock::text ( "close the scenes open beside this one first; a scene is shared on its own" );

		return false;

	}

	stock::text root = browsing_root ( *at.game );

	how.relay = at.game->online.relay;

	if ( stock::path_relative_to ( stock::path_normalize ( at.doc->name ), root, how.file ) && words_scene_fine ( how.file ) )
		return true;

	out.message = stock::text ( "save the scene in the project's folder first" );

	return false;

}

bool workshop::orders_start ( action_context& at, const action_values& given, action_result& out ) {

	share_opening how;
	stock::text reach ( given.get ( "reach" ) );

	if ( !orders_ready ( at, how, out ) )
		return false;

	if ( reach == "relay" && how.relay.empty ( ) ) {

		out.message = stock::text ( "the project names no relay; set one on the Project page of Settings" );

		return false;

	}

	if ( reach != "relay" )
		how.relay = stock::text ( );

	how.name = stock::text ( given.get ( "name" ) );
	how.everywhere = reach == "network";
	how.port = static_cast < int32_t > ( playing_whole ( given.get ( "port" ) ) );

	if ( reach == "computer" && recovering_home ( stock::path_join ( browsing_root ( *at.game ), ORDERS_HOME ) ) )
		how.note = stock::path_join ( browsing_root ( *at.game ), ORDERS_NOTE );

	if ( !sharing_host ( *at.sharing, *at.doc, how, os::clock_now ( ), out.message ) )
		return false;

	out.value = sharing_invite ( *at.sharing );
	out.message = out.value.empty ( ) ? stock::text ( "asking the relay for a code" ) : stock::writer ( ).add ( "sharing; the invitation is " ).add ( out.value ).take ( );

	return true;

}

bool workshop::orders_join ( action_context& at, const action_values& given, action_result& out ) {

	share_opening how;

	if ( !orders_ready ( at, how, out ) )
		return false;

	stock::text invite ( given.get ( "invitation" ) );
	stock::list < uint8_t > kept;

	if ( invite == "here" ) {

		if ( os::file_load ( stock::path_join ( browsing_root ( *at.game ), ORDERS_NOTE ), kept ) != os::file_error::NONE ) {

			out.message = stock::text ( "no editor on this computer shares a scene of this project" );

			return false;

		}

		invite = stock::text ( reinterpret_cast < const char* > ( kept.data ( ) ), kept.count ( ) );

	}

	how.name = stock::text ( given.get ( "name" ) );
	how.open = orders_open;
	how.given = &at;

	if ( !sharing_join ( *at.sharing, *at.doc, invite.get ( ), how, os::clock_now ( ), out.message ) )
		return false;

	out.message = stock::text ( "asking to join" );

	return true;

}

bool workshop::orders_stop ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.sharing || at.sharing->state == share_state::OFF ) {

		out.message = stock::text ( "the scene is not shared" );

		return false;

	}

	sharing_stop ( *at.sharing, share_refusal::NONE, os::clock_now ( ) );
	out.message = stock::text ( "stopped sharing" );

	return true;

}

bool workshop::orders_allow ( action_context& at, const action_values& given, action_result& out ) {

	bool edit = stock::text ( given.get ( "edit" ) ) == "true";

	if ( !at.sharing || !sharing_let_in ( *at.sharing, static_cast < uint32_t > ( playing_whole ( given.get ( "person" ) ) ), edit ) ) {

		out.message = stock::text ( "nobody with that number is waiting or here" );

		return false;

	}

	out.message = stock::text ( edit ? "let in to edit" : "let in to watch" );

	return true;

}

bool workshop::orders_remove ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.sharing || !sharing_remove ( *at.sharing, static_cast < uint32_t > ( playing_whole ( given.get ( "person" ) ) ), os::clock_now ( ) ) ) {

		out.message = stock::text ( "nobody with that number is waiting or here" );

		return false;

	}

	out.message = stock::text ( "removed" );

	return true;

}

bool workshop::orders_look ( action_context& at, const action_values& given, action_result& out ) {

	uint32_t person = static_cast < uint32_t > ( playing_whole ( given.get ( "person" ) ) );

	if ( !at.sharing || !sharing_look ( *at.sharing, person, false ) ) {

		out.message = stock::text ( "nobody else with that number is in the scene" );

		return false;

	}

	out.message = stock::writer ( ).add ( "looking where " ).add ( sharing_person ( *at.sharing, person )->name ).add ( " looks" ).take ( );

	return true;

}

bool workshop::orders_follow ( action_context& at, const action_values& given, action_result& out ) {

	stock::text wanted ( given.get ( "person" ) );

	if ( at.sharing && wanted.empty ( ) ) {

		at.sharing->watched = -1;
		out.message = stock::text ( "following nobody" );

		return true;

	}

	uint32_t person = static_cast < uint32_t > ( playing_whole ( wanted.get ( ) ) );

	if ( !at.sharing || !sharing_look ( *at.sharing, person, true ) ) {

		out.message = stock::text ( "nobody else with that number is in the scene" );

		return false;

	}

	out.message = stock::writer ( ).add ( "following " ).add ( sharing_person ( *at.sharing, person )->name ).take ( );

	return true;

}

bool workshop::orders_status ( action_context& at, const action_values& given, action_result& out ) {

	stock::writer lines;

	if ( !at.sharing ) {

		out.message = stock::text ( "sharing needs the editor or lathe --mcp" );

		return false;

	}

	const share_session& of = *at.sharing;
	stock::text invite = sharing_invite ( of );

	out.message = stock::text ( orders_state ( of ) );

	if ( !invite.empty ( ) )
		lines.add ( "invitation " ).add ( invite ).letter ( '\n' );

	for ( const share_person& one : of.people )
		lines.number ( one.id ).letter ( ' ' ).add ( one.name ).add ( one.state == share_state::WAITING ? " waits to be let in" : one.state == share_state::KNOCKING ? " is connecting" : one.editing ? " edits" : " watches" ).letter ( '\n' );

	out.value = lines.take ( );

	return true;

}

bool workshop::orders_open ( void* given, const stock::text& file, stock::text& why ) {

	action_context& at = *static_cast < action_context* > ( given );
	stock::text path = stock::path_normalize ( stock::path_join ( browsing_root ( *at.game ), file ) );
	const char* empty = "lathe scene 1\n";

	if ( path == stock::path_normalize ( at.doc->name ) )
		return true;

	if ( !os::file_exists ( path ) && os::file_replace ( path, empty, stock::length ( empty ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	return at.opener && at.opener ( at.opener_given, path.get ( ), why );

}

const char* workshop::orders_state ( const share_session& of ) {

	switch ( of.state ) {

		case share_state::KNOCKING:
			return "connecting to the host";

		case share_state::WAITING:
			return "waiting for the host to let you in";

		case share_state::LOADING:
			return "receiving the scene";

		case share_state::OPEN:
			return of.hosting ? "sharing the scene" : of.editing ? "in a shared scene, editing" : "in a shared scene, watching";

		default:
			return of.ended != share_refusal::NONE ? words_refusal ( of.ended ) : "the scene is not shared";

	}

}