#include "workshop/views/sharing/sharing.h"
#include "workshop/sharing/orders/orders.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tree/tree.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::views_sharing ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "sharing", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.doc || !made.at->game )
		gui::keep_start ( ui, gui::label ( ui, "Open a project to share its scene or join another", gui::tone::TEXT_DIM ) );
	else if ( made.sharing.state == share_state::OFF )
		views_sharing_start ( made, wanted );
	else
		views_sharing_people ( made, wanted );

	if ( !made.sharing.activity.empty ( ) )
		views_sharing_activity ( made );

	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_sharing_start ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;
	const char* names [ 3 ] = { "This Computer", "Network", "Relay" };
	const char* reaches [ 3 ] = { "computer", "network", "relay" };
	const char* tips [ 3 ] = { "Editors and tools on this computer can join", "Anyone who can reach this computer's address can ask to join", "Anyone with the invitation can ask to join, through the project's relay" };

	int32_t name_row = gui::row ( ui, "sharing name row", made.look.space );

	gui::align ( ui, name_row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Your name", gui::tone::TEXT_DIM ), SHARING_NAME_WIDTH, 0.0f );

	int32_t name = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "sharing name", made.sharing_name.get ( ), typed ) ) )
		made.sharing_name = typed;

	gui::field_hint ( ui, name, "What the others see" );
	gui::end ( ui );

	stock::text called = ui.nodes [ name ].focused ? ui.editing : made.sharing_name;
	stock::text named = called.empty ( ) ? stock::text ( ) : stock::writer ( ).add ( " name=" ).add ( actions_quoted ( called ) ).take ( );
	int32_t share_row = gui::row ( ui, "sharing start row", made.look.space );

	gui::align ( ui, share_row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Share this scene with", gui::tone::TEXT_DIM ), SHARING_NAME_WIDTH, 0.0f );

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::button ( ui, names [ i ] ) )
			wanted = stock::writer ( ).add ( "share_start reach=" ).add ( reaches [ i ] ).add ( named ).take ( );

		gui::tip ( ui, at, tips [ i ] );

	}

	gui::end ( ui );

	int32_t join_row = gui::row ( ui, "sharing join row", made.look.space );

	gui::align ( ui, join_row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Join with an invitation", gui::tone::TEXT_DIM ), SHARING_NAME_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "sharing invitation", made.sharing_typed.get ( ), typed ) ) )
		made.sharing_typed = typed;

	gui::field_hint ( ui, field, "KWPT-93XH/4TQ7-M2WD-R8NC" );
	gui::grow ( ui, field, 1.0f );

	stock::text invitation = ui.nodes [ field ].focused ? ui.editing : made.sharing_typed;

	if ( gui::button ( ui, "Join" ) && !invitation.empty ( ) ) {

		made.sharing_typed = invitation;
		wanted = stock::writer ( ).add ( "share_join invitation=" ).add ( actions_quoted ( invitation ) ).add ( named ).take ( );

	}

	gui::end ( ui );

	if ( made.sharing.ended != share_refusal::NONE )
		gui::keep_start ( ui, gui::label ( ui, shell_sentence ( stock::text ( words_refusal ( made.sharing.ended ) ) ).get ( ), gui::tone::WARNING ) );

}

void workshop::views_sharing_people ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	share_session& of = made.sharing;
	stock::text invite = sharing_invite ( of );
	int32_t head = gui::row ( ui, "sharing head", made.look.space );

	gui::align ( ui, head, gui::node_align::CENTER );

	if ( invite.empty ( ) ) {

		gui::grow ( ui, gui::label ( ui, of.hosting ? "Asking the relay for a code" : shell_sentence ( stock::text ( orders_state ( of ) ) ).get ( ), gui::tone::TEXT_DIM ), 1.0f );

	} else {

		gui::label ( ui, "Invitation", gui::tone::TEXT_DIM );
		gui::grow ( ui, gui::label ( ui, invite.get ( ), gui::tone::TEXT ), 1.0f );

		if ( gui::button ( ui, "Copy" ) && ui.clipboard.write ) {

			ui.clipboard.write ( ui.clipboard.given, invite );
			shell_say ( made, "copied the invitation" );

		}

	}

	int32_t stop = ui.nodes.count ( );

	if ( gui::button ( ui, of.hosting ? "Stop Sharing" : "Leave" ) )
		wanted = stock::text ( "share_stop" );

	gui::tip ( ui, stop, of.hosting ? "Everyone keeps the scene as it is and goes on alone" : "Keep the scene as it is and go on alone" );
	gui::end ( ui );

	if ( of.hosting && of.people.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, "Send the invitation to whoever should join; they appear here when they ask", gui::tone::TEXT_DIM ) );

	for ( const share_person& one : of.people )
		views_sharing_person ( made, one, wanted );

}

void workshop::views_sharing_person ( shell& made, const share_person& one, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const share_session& of = made.sharing;
	stock::text key = stock::writer ( ).add ( "sharing person " ).natural ( one.id ).take ( );
	bool waiting = one.state == share_state::WAITING;
	bool mine = !of.hosting && one.id == of.me;
	int32_t index = static_cast < int32_t > ( one.id );
	int32_t row = gui::row ( ui, key.get ( ), made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].want_height = made.look.control_height;

	int32_t named = gui::label ( ui, one.name.empty ( ) ? "Connecting" : one.name.get ( ), gui::tone::TEXT );

	gui::size ( ui, named, SHARING_NAME_WIDTH, 0.0f );
	ui.nodes [ named ].cut_end = true;
	gui::grow ( ui, gui::label ( ui, mine ? "you" : waiting ? "asks to join" : one.state == share_state::KNOCKING ? "is connecting" : !of.hosting && one.id == 0 ? "host" : one.editing ? "edits" : "watches", waiting ? gui::tone::WARNING : gui::tone::TEXT_DIM ), 1.0f );

	if ( one.state == share_state::OPEN && !mine ) {

		bool followed = of.watched == static_cast < int64_t > ( one.id ) && of.following;
		int32_t look = ui.nodes.count ( );

		if ( gui::button ( ui, "Look", index ) )
			wanted = stock::writer ( ).add ( "share_look person=" ).natural ( one.id ).take ( );

		gui::tip ( ui, look, shell_tip ( made, "share_look" ).get ( ) );

		int32_t follow = ui.nodes.count ( );

		if ( gui::button ( ui, followed ? "Stop Following" : "Follow", index ) )
			wanted = followed ? stock::text ( "share_follow" ) : stock::writer ( ).add ( "share_follow person=" ).natural ( one.id ).take ( );

		gui::tip ( ui, follow, shell_tip ( made, "share_follow" ).get ( ) );

	}

	if ( of.hosting && one.state != share_state::KNOCKING ) {

		if ( ( waiting || !one.editing ) && gui::button ( ui, "Let Edit", index ) )
			wanted = stock::writer ( ).add ( "share_allow edit=true person=" ).natural ( one.id ).take ( );

		if ( ( waiting || one.editing ) && gui::button ( ui, "Let Watch", index ) )
			wanted = stock::writer ( ).add ( "share_allow edit=false person=" ).natural ( one.id ).take ( );

		if ( gui::button ( ui, waiting ? "Refuse" : "Remove", index ) )
			wanted = stock::writer ( ).add ( "share_remove person=" ).natural ( one.id ).take ( );

	}

	gui::end ( ui );

}

void workshop::views_sharing_activity ( shell& made ) {

	gui::context& ui = made.ui;
	share_session& of = made.sharing;

	gui::keep_start ( ui, gui::label ( ui, "What people's tools did", gui::tone::TEXT_DIM ) );

	int32_t list = gui::scroller ( ui, "sharing activity", 0.0f );

	gui::grow ( ui, list, 1.0f );

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ list ].id );
	bool wide = !last || last->width >= SHARING_WIDE;

	if ( made.sharing_seen != of.activities ) {

		ui.nodes [ list ].scroll = NODES_FAR;
		made.sharing_seen = of.activities;

	}

	for ( int32_t i = 0; i < of.activity.count ( ); i++ ) {

		const share_activity& one = of.activity [ i ];
		const share_person* person = sharing_person ( of, one.person );
		stock::text key = stock::writer ( ).add ( "sharing call " ).number ( of.activities - of.activity.count ( ) + i ).take ( );
		stock::text words = stock::writer ( ).add ( wide ? "" : one.tool.get ( ) ).add ( wide ? "" : " " ).add ( one.summary ).add ( one.summary.empty ( ) ? "" : ": " ).add ( one.result ).take ( );
		stock::text who = one.actor;

		if ( person && person->name != one.actor )
			who = stock::writer ( ).add ( one.actor ).add ( " for " ).add ( person->name ).take ( );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].want_height = TREE_ROW;

		int32_t actor = gui::label ( ui, who.get ( ), gui::tone::TEXT );

		gui::size ( ui, actor, SHARING_NAME_WIDTH, 0.0f );
		ui.nodes [ actor ].cut_end = true;

		if ( wide ) {

			int32_t tool = gui::label ( ui, one.tool.get ( ), gui::tone::TEXT_DIM );

			gui::size ( ui, tool, SHARING_TOOL_WIDTH, 0.0f );
			ui.nodes [ tool ].cut_end = true;

		}

		int32_t said = gui::label ( ui, words.get ( ), one.fine ? gui::tone::TEXT : gui::tone::DANGER );

		gui::grow ( ui, said, 1.0f );
		ui.nodes [ said ].cut_end = true;
		gui::tip ( ui, said, words.get ( ) );
		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_sharing_look ( shell& made, const share_place& at, bool show ) {

	if ( at.reach <= 0.0f ) {

		made.selected = at.chosen [ 0 ];
		made.chosen.clear ( );
		made.handles.frame = true;

	} else if ( at.space ) {

		made.scene.space = true;
		made.scene.chosen = true;

		stock::bytes_copy ( made.scene.orbit.pivot, at.at, sizeof ( at.at ) );
		made.scene.orbit.yaw = at.yaw;
		made.scene.orbit.pitch = at.pitch;
		made.scene.orbit.distance = at.reach;
		made.scene.orbit.framed = true;

	} else {

		made.scene.space = false;
		made.scene.chosen = true;
		made.scene.camera.x = at.at [ 0 ];
		made.scene.camera.y = at.at [ 1 ];
		made.scene.camera.scale = static_cast < double > ( at.reach );
		made.scene.camera.framed = true;

	}

	if ( show )
		shell_show ( made, dock_view::SCENE );

}

stock::text workshop::views_sharing_choosers ( const shell& made, uint64_t id ) {

	stock::writer names;
	const share_session& of = made.sharing;

	for ( const share_person& one : of.people ) {

		if ( !of.hosting && one.id == of.me )
			continue;

		for ( uint64_t chosen : one.place.chosen )
			if ( chosen == id )
				names.add ( names.empty ( ) ? "" : ", " ).add ( one.name );

	}

	return names.take ( );

}