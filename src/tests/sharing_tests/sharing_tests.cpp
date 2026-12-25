#include "tests/sharing_tests/sharing_tests.h"
#include "workshop/bodies/bodies.h"
#include "workshop/merging/merging.h"
#include "world/links/hierarchy/hierarchy.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit stock::random_state sharing_luck;

bool tests::sharing_entropy ( void* into, int64_t size ) {

	for ( int64_t i = 0; i < size; i++ )
		static_cast < uint8_t* > ( into ) [ i ] = static_cast < uint8_t > ( stock::random_next ( sharing_luck ) >> 24 );

	return true;

}

stock::text tests::sharing_bench::words ( int32_t editor, uint64_t id ) {

	const world::world& in = editors [ editor ].scene.game;

	return workshop::journal_capture ( in, world::scenes_find ( in, id ), TYPES_NONE );

}

bool tests::sharing_bench::set ( int32_t editor, uint64_t id, const char* path, const char* values ) {

	return workshop::journal_set ( editors [ editor ].scene.doc, id, path, values );

}

bool tests::sharing_open ( sharing_bench& bench, int32_t guests, check& report ) {

	const char* names [ SHARING_TEST_EDITORS ] = { "Ada", "Grace", "Edsger" };
	stock::text why;

	sharing_luck = stock::random_seeded ( 5, 1 );

	for ( int32_t i = 0; i <= guests; i++ ) {

		workshop::share_opening how;
		sharing_editor& one = bench.editors [ i ];

		how.name = stock::text ( names [ i ] );
		how.hub = &bench.hub;
		how.entropy = sharing_entropy;
		how.seed = static_cast < uint64_t > ( i + 1 );
		journal_bench_start ( one.scene );

		bool fine = i == 0 ? workshop::sharing_host ( one.session, one.scene.doc, how, bench.now, why ) : workshop::sharing_join ( one.session, one.scene.doc, workshop::sharing_invite ( bench.editors [ 0 ].session ).get ( ), how, bench.now, why );

		if ( !report.expect ( fine, why.empty ( ) ? "an editor opens" : why.get ( ) ) )
			return false;

	}

	sharing_play ( bench, 0.5 );

	for ( int32_t i = 1; i <= guests; i++ )
		workshop::sharing_let_in ( bench.editors [ 0 ].session, static_cast < uint32_t > ( i ), true );

	sharing_play ( bench, 0.5 );

	bool open = true;

	for ( int32_t i = 1; i <= guests; i++ )
		open = open && bench.editors [ i ].session.state == workshop::share_state::OPEN;

	return report.expect ( open, "the guests are let in and have the scene" );

}

void tests::sharing_play ( sharing_bench& bench, double seconds ) {

	for ( int64_t until = bench.now + static_cast < int64_t > ( seconds * 1.0e9 ); bench.now < until; bench.now += SHARING_TEST_STEP )
		for ( sharing_editor& one : bench.editors )
			workshop::sharing_update ( one.session, bench.now );

}

bool tests::sharing_agree ( const sharing_bench& bench, int32_t editors ) {

	bool same = true;

	for ( int32_t i = 1; i < editors; i++ )
		same = same && workshop::sharing_hash ( bench.editors [ i ].scene.doc ) == workshop::sharing_hash ( bench.editors [ 0 ].scene.doc ) && bench.editors [ i ].session.waiting == 0;

	return same;

}

void tests::values_changed_by_two_people_are_both_kept ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 1, report ) )
		return;

	uint64_t id = workshop::journal_create ( bench.editors [ 0 ].scene.doc );

	bench.set ( 0, id, "health.amount", "1" );
	bench.set ( 0, id, "health.armor", "1" );
	sharing_play ( bench, 0.3 );
	report.expect ( bench.words ( 1, id ) == bench.words ( 0, id ) && !bench.words ( 1, id ).empty ( ), "what the host makes appears at the guest" );
	bench.set ( 0, id, "health.amount", "7" );
	bench.set ( 1, id, "health.armor", "9" );
	report.expect ( bench.words ( 1, id ).find ( "health.armor 9" ) > 0, "a guest's own change is there at once" );
	sharing_play ( bench, 0.3 );
	report.expect ( bench.words ( 0, id ).find ( "health.amount 7" ) > 0 && bench.words ( 0, id ).find ( "health.armor 9" ) > 0 && sharing_agree ( bench, 2 ), "two values of one component set at the same moment are both kept" );
	bench.set ( 0, id, "health.amount", "20" );
	bench.set ( 1, id, "health.amount", "30" );
	sharing_play ( bench, 0.3 );
	report.expect ( bench.words ( 0, id ).find ( "health.amount 30" ) > 0 && sharing_agree ( bench, 2 ), "of one value set by both, the change that reached the host last is kept by both" );

}

void tests::sharing_edit ( sharing_editor& editor, stock::random_state& random ) {

	workshop::document& doc = editor.scene.doc;
	stock::list < uint64_t > ids;

	for ( int32_t index = 0; index < doc.in->entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( doc.in->entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) )
			ids.push ( world::scene_key ( *doc.in, one ) );

	}

	uint64_t id = ids.empty ( ) ? 0 : ids [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( ids.count ( ) ) ) ) ];
	uint64_t other = ids.empty ( ) ? 0 : ids [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( ids.count ( ) ) ) ) ];
	stock::text number = stock::writer ( ).number ( stock::random_below ( random, 100 ) ).take ( );
	uint32_t what = ids.count ( ) < 4 ? 0 : stock::random_below ( random, 12 );

	switch ( what ) {

		case 0:
		case 1:
			workshop::journal_create ( doc );
			break;

		case 2:
			workshop::journal_destroy ( doc, id );
			break;

		case 3:
		case 4:
			workshop::journal_set ( doc, id, "health.amount", number.get ( ) );
			break;

		case 5:
			workshop::journal_set ( doc, id, "health.armor", number.get ( ) );
			break;

		case 6:
		case 7:
			workshop::journal_move ( doc, id, other, 0 );
			break;

		case 8:
			workshop::journal_remove ( doc, id, "health" );
			break;

		case 9:
			workshop::journal_undo ( doc );
			break;

		case 10:
			workshop::journal_redo ( doc );
			break;

		default:
			workshop::journal_set ( doc, id, "aim.target", stock::writer ( ).letter ( '@' ).natural ( other ).take ( ).get ( ) );
			break;

	}

}

void tests::editors_far_apart_end_with_the_same_scene ( check& report ) {

	sharing_bench bench;
	stock::random_state random = stock::random_seeded ( 9, 3 );
	net::sim_settings far;

	if ( !sharing_open ( bench, 2, report ) )
		return;

	far.delay = 80000000ll;
	far.jitter = 30000000ll;
	far.loss = 0.05f;

	for ( sharing_editor& one : bench.editors ) {

		far.seed++;
		net::endpoint_simulate ( one.session.link, far );

	}

	for ( int32_t i = 0; i < 600; i++ ) {

		sharing_edit ( bench.editors [ stock::random_below ( random, SHARING_TEST_EDITORS ) ], random );
		sharing_play ( bench, 0.03 );

	}

	sharing_play ( bench, 3.0 );
	report.expect ( sharing_agree ( bench, SHARING_TEST_EDITORS ), "after 600 changes by three people, 80 ms apart with 5% of the packets lost, all three scenes are the same" );
	report.expect ( world::scenes_count ( bench.editors [ 0 ].scene.game, bench.editors [ 0 ].scene.scene ) > 10, "and not empty" );
	report.expect ( bench.editors [ 1 ].session.loads == 1 && bench.editors [ 2 ].session.loads == 1, "without the scene having been sent a second time" );

	for ( sharing_editor& one : bench.editors ) {

		stock::text last = journal_text ( one.scene );

		workshop::sharing_stop ( one.session, workshop::share_refusal::CLOSED, bench.now );

		while ( workshop::journal_undo ( one.scene.doc ) ) { }

		while ( workshop::journal_redo ( one.scene.doc ) ) { }

		report.expect ( journal_text ( one.scene ).size ( ) == last.size ( ), "the history can be walked back and forward after the session" );

	}

}

void tests::undo_takes_back_only_what_its_person_did ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 1, report ) )
		return;

	workshop::document& host = bench.editors [ 0 ].scene.doc;
	workshop::document& guest = bench.editors [ 1 ].scene.doc;
	uint64_t id = workshop::journal_create ( host );

	bench.set ( 0, id, "health.amount", "1" );
	sharing_play ( bench, 0.3 );
	bench.set ( 1, id, "health.amount", "2" );
	sharing_play ( bench, 0.3 );
	bench.set ( 0, id, "health.armor", "3" );
	sharing_play ( bench, 0.3 );
	report.expect ( workshop::journal_undo ( guest ), "the guest undoes its last step though the host has done one since" );
	sharing_play ( bench, 0.3 );
	report.expect ( bench.words ( 0, id ).find ( "health.amount 1" ) > 0 && bench.words ( 0, id ).find ( "health.armor 3" ) > 0, "which takes back the guest's value and leaves the host's" );
	report.expect ( workshop::journal_redo ( guest ) && !workshop::journal_redo ( guest ), "it can be done again, once" );
	sharing_play ( bench, 0.3 );
	report.expect ( bench.words ( 0, id ).find ( "health.amount 2" ) > 0 && sharing_agree ( bench, 2 ), "and both see it" );
	bench.set ( 0, id, "health.amount", "8" );
	sharing_play ( bench, 0.3 );
	report.expect ( !workshop::journal_undo ( guest ) && !guest.problem.empty ( ) && bench.words ( 1, id ).find ( "health.amount 8" ) > 0, "a value the host has changed since is not taken back" );
	report.expect ( !workshop::journal_undo ( guest ), "and nothing of the host's is left for the guest to undo" );

}

void tests::a_change_is_not_settled_until_it_has_arrived ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 1, report ) )
		return;

	workshop::share_session& host = bench.editors [ 0 ].session;
	workshop::share_session& guest = bench.editors [ 1 ].session;

	sharing_play ( bench, 0.3 );
	report.expect ( workshop::sharing_settled ( host ) && workshop::sharing_settled ( guest ), "with nothing under way both may leave" );

	uint64_t made = workshop::journal_create ( bench.editors [ 1 ].scene.doc );

	report.expect ( !workshop::sharing_settled ( guest ), "a guest's change that was not sent holds it" );
	workshop::sharing_update ( guest, bench.now );
	report.expect ( !workshop::sharing_settled ( guest ), "and so does one the host has not answered" );
	sharing_play ( bench, 0.3 );
	report.expect ( workshop::sharing_settled ( guest ) && workshop::journal_entity ( bench.editors [ 0 ].scene.doc, made ).valid ( ), "the guest may leave when the host has it" );
	workshop::journal_create ( bench.editors [ 0 ].scene.doc );
	workshop::sharing_update ( host, bench.now );
	report.expect ( !workshop::sharing_settled ( host ), "a host waits for its guests in the same way" );
	sharing_play ( bench, 0.3 );
	report.expect ( workshop::sharing_settled ( host ) && sharing_agree ( bench, 2 ), "until they have it" );

}

void tests::two_moves_that_make_a_circle_keep_the_first ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 1, report ) )
		return;

	uint64_t a = workshop::journal_create ( bench.editors [ 0 ].scene.doc );
	uint64_t b = workshop::journal_create ( bench.editors [ 0 ].scene.doc );

	sharing_play ( bench, 0.3 );
	report.expect ( workshop::journal_move ( bench.editors [ 0 ].scene.doc, a, b, 0 ) && workshop::journal_move ( bench.editors [ 1 ].scene.doc, b, a, 0 ), "the host puts one entity under another while the guest does the opposite" );
	sharing_play ( bench, 0.3 );

	const world::world& in = bench.editors [ 1 ].scene.game;

	report.expect ( sharing_agree ( bench, 2 ) && world::hierarchy_parent ( in, world::scenes_find ( in, a ) ) == world::scenes_find ( in, b ) && !world::hierarchy_parent ( in, world::scenes_find ( in, b ) ).valid ( ), "both end with the move that reached the host first" );
	report.same ( bench.editors [ 1 ].session.undone, 1, "and the guest is told that its own did not hold" );

}

void tests::watching_guests_cannot_change_the_scene ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 1, report ) )
		return;

	uint64_t id = workshop::journal_create ( bench.editors [ 0 ].scene.doc );

	bench.set ( 0, id, "health.amount", "1" );
	workshop::sharing_let_in ( bench.editors [ 0 ].session, 1, false );
	sharing_play ( bench, 0.3 );
	report.expect ( !bench.editors [ 1 ].session.editing, "the host lets the guest only watch" );
	bench.set ( 1, id, "health.amount", "5" );
	sharing_play ( bench, 0.3 );
	report.expect ( bench.words ( 0, id ).find ( "health.amount 1" ) > 0 && sharing_agree ( bench, 2 ), "what it changes anyway never reaches the host and goes back at the guest" );

}

void tests::nobody_gets_in_without_the_invitation_and_the_host ( check& report ) {

	sharing_bench bench;
	stock::text why;
	workshop::share_opening how;

	sharing_luck = stock::random_seeded ( 5, 1 );
	how.hub = &bench.hub;
	how.entropy = sharing_entropy;

	for ( int32_t i = 0; i < 3; i++ )
		journal_bench_start ( bench.editors [ i ].scene );

	if ( !report.expect ( workshop::sharing_host ( bench.editors [ 0 ].session, bench.editors [ 0 ].scene.doc, how, bench.now, why ), "a session opens" ) )
		return;

	stock::text invite = workshop::sharing_invite ( bench.editors [ 0 ].session );
	stock::text place = invite.part ( 0, invite.find_last ( '/' ) );

	report.expect ( !workshop::sharing_join ( bench.editors [ 1 ].session, bench.editors [ 1 ].scene.doc, place.get ( ), how, bench.now, why ), why.get ( ) );
	workshop::sharing_join ( bench.editors [ 1 ].session, bench.editors [ 1 ].scene.doc, stock::writer ( ).add ( place ).add ( "/2222-2222-2222" ).take ( ).get ( ), how, bench.now, why );
	workshop::sharing_join ( bench.editors [ 2 ].session, bench.editors [ 2 ].scene.doc, invite.get ( ), how, bench.now, why );
	sharing_play ( bench, 1.0 );
	report.expect ( bench.editors [ 1 ].session.state == workshop::share_state::OFF && bench.editors [ 1 ].session.ended == workshop::share_refusal::SECRET, "a guest with other letters is turned away" );
	report.expect ( bench.editors [ 2 ].session.state == workshop::share_state::WAITING && bench.editors [ 0 ].session.people.count ( ) == 1, "one with the invitation waits for the host" );
	workshop::sharing_remove ( bench.editors [ 0 ].session, bench.editors [ 0 ].session.people [ 0 ].id, bench.now );
	sharing_play ( bench, 1.0 );
	report.expect ( bench.editors [ 2 ].session.state == workshop::share_state::OFF && bench.editors [ 2 ].session.ended == workshop::share_refusal::NOT_WANTED && bench.editors [ 2 ].session.loads == 0, "and leaves without having seen anything when the host says no" );

}

void tests::a_scene_that_drifted_apart_is_sent_again ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 1, report ) )
		return;

	uint64_t id = workshop::journal_create ( bench.editors [ 0 ].scene.doc );

	sharing_play ( bench, 0.3 );
	world::world_add ( bench.editors [ 1 ].scene.game, world::scenes_find ( bench.editors [ 1 ].scene.game, id ), bench.editors [ 1 ].scene.types.label );
	report.expect ( !sharing_agree ( bench, 2 ), "a guest's scene that something else changed is not the host's" );
	workshop::journal_create ( bench.editors [ 0 ].scene.doc );
	sharing_play ( bench, 3.0 );
	report.expect ( sharing_agree ( bench, 2 ) && bench.editors [ 1 ].session.loads == 2, "the next check finds it, and the scene is sent once more" );

}

void tests::people_and_what_their_tools_do_are_seen_by_all ( check& report ) {

	sharing_bench bench;
	workshop::share_activity call;

	if ( !sharing_open ( bench, 2, report ) )
		return;

	bench.editors [ 1 ].session.mine.space = true;
	bench.editors [ 1 ].session.mine.at [ 1 ] = 4.5;
	bench.editors [ 1 ].session.mine.chosen.push ( 77 );
	call.actor = stock::text ( "Level Tools" );
	call.tool = stock::text ( "entity_create" );
	call.fine = true;
	workshop::sharing_tell ( bench.editors [ 1 ].session, call );
	sharing_play ( bench, 0.5 );

	const workshop::share_person* grace = workshop::sharing_person ( bench.editors [ 2 ].session, 1 );

	report.expect ( grace && grace->name == "Grace" && grace->place.space && grace->place.at [ 1 ] == 4.5 && grace->place.chosen.count ( ) == 1 && grace->place.chosen [ 0 ] == 77, "a guest sees where another guest looks and what it has selected" );
	report.expect ( bench.editors [ 2 ].session.people.count ( ) == 3, "and everyone's name, the host's among them" );

	for ( const sharing_editor& one : bench.editors )
		report.expect ( one.session.activity.count ( ) == 1 && one.session.activity [ 0 ].actor == "Level Tools" && one.session.activity [ 0 ].person == 1, "a tool's call is in everyone's feed once, under the person it works for" );

	workshop::sharing_stop ( bench.editors [ 1 ].session, workshop::share_refusal::CLOSED, bench.now );
	sharing_play ( bench, 0.5 );
	report.same ( bench.editors [ 2 ].session.people.count ( ), 2, "someone who leaves is gone from the list" );
	workshop::sharing_stop ( bench.editors [ 0 ].session, workshop::share_refusal::CLOSED, bench.now );
	sharing_play ( bench, 0.5 );
	report.expect ( bench.editors [ 2 ].session.state == workshop::share_state::OFF && bench.editors [ 2 ].session.ended == workshop::share_refusal::CLOSED && !bench.editors [ 2 ].scene.doc.shared, "and when the host stops, the guest keeps the scene for itself" );

}

void tests::a_followed_person_is_kept_in_view ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 2, report ) )
		return;

	workshop::share_session& watcher = bench.editors [ 2 ].session;
	workshop::share_session& walker = bench.editors [ 1 ].session;

	walker.mine.space = true;
	walker.mine.reach = 8.0f;
	walker.mine.at [ 0 ] = 3.0;
	sharing_play ( bench, 0.5 );
	report.expect ( !workshop::sharing_look ( watcher, 9, true ) && !workshop::sharing_look ( watcher, watcher.me, true ), "someone who is not there cannot be followed, nor can oneself" );
	report.expect ( workshop::sharing_look ( watcher, 1, false ), "another guest can be looked at" );

	const workshop::share_place* at = workshop::sharing_look_next ( watcher );

	report.expect ( at && at->at [ 0 ] == 3.0 && at->reach == 8.0f, "a look goes to where that guest looks" );
	walker.mine.at [ 0 ] = 4.0;
	sharing_play ( bench, 0.5 );
	report.expect ( !workshop::sharing_look_next ( watcher ), "and only once" );
	workshop::sharing_look ( watcher, 1, true );
	at = workshop::sharing_look_next ( watcher );
	report.expect ( at && at->at [ 0 ] == 4.0 && !workshop::sharing_look_next ( watcher ), "one who is followed and keeps still leaves the view alone" );
	walker.mine.at [ 0 ] = 5.0;
	sharing_play ( bench, 0.5 );
	at = workshop::sharing_look_next ( watcher );
	report.expect ( at && at->at [ 0 ] == 5.0, "and takes it along when moving" );

	workshop::document& doc = bench.editors [ 1 ].scene.doc;
	uint64_t made = workshop::journal_create ( doc );

	workshop::sharing_place_changed ( walker );
	sharing_play ( bench, 0.5 );
	at = workshop::sharing_look_next ( watcher );
	report.expect ( at && at->chosen.count ( ) == 1 && at->chosen [ 0 ] == made && workshop::journal_entity ( bench.editors [ 2 ].scene.doc, made ).valid ( ), "what a tool changed last is named as its place, and is there to be shown" );
	workshop::journal_add ( doc, made, "position" );
	workshop::journal_set ( doc, made, "position.value", "0 2 0" );
	workshop::sharing_place_changed ( walker );
	sharing_play ( bench, 0.5 );
	at = workshop::sharing_look_next ( watcher );
	report.expect ( at && at->chosen [ 0 ] == made && at->at [ 1 ] == 2.0, "and shown again when the tool moves it" );
	workshop::sharing_stop ( walker, workshop::share_refusal::CLOSED, bench.now );
	sharing_play ( bench, 0.5 );
	report.expect ( !workshop::sharing_look_next ( watcher ) && watcher.watched < 0, "following ends when the person leaves" );

}

void tests::a_tool_finds_the_scene_shared_on_its_computer ( check& report ) {

	journal_bench scenes [ 2 ];
	workshop::share_session sessions [ 2 ];
	workshop::action_context at [ 2 ];
	workshop::action_registry registry;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sharing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	workshop::actions_builtin ( registry );
	game.file = stock::path_join ( root, "kite.lathe" );

	for ( int32_t i = 0; i < 2; i++ ) {

		journal_bench_start ( scenes [ i ] );
		scenes [ i ].doc.name = stock::path_join ( root, "level.scene" );
		at [ i ].doc = &scenes [ i ].doc;
		at [ i ].game = &game;
		at [ i ].sharing = &sessions [ i ];

	}

	report.expect ( !workshop::actions_command ( registry, at [ 1 ], "share_join invitation=here" ).fine, "nothing is found while nobody shares" );
	report.expect ( workshop::actions_command ( registry, at [ 0 ], "share_start reach=computer port=0 name=Ada" ).fine && os::file_exists ( stock::path_join ( root, ".lathe/shared" ) ) && os::file_exists ( stock::path_join ( root, ".lathe/.gitignore" ) ), "sharing leaves the invitation in the project, where Git does not see it" );
	report.expect ( workshop::actions_command ( registry, at [ 1 ], "share_join invitation=here name=Agent" ).fine, "a tool with the same project joins without being told it" );

	int64_t now = os::clock_now ( );

	for ( int32_t i = 0; i < 2000 && ( sessions [ 0 ].people.empty ( ) || sessions [ 0 ].people [ 0 ].state != workshop::share_state::WAITING ); i++ ) {

		now += 5000000;
		workshop::sharing_update ( sessions [ i % 2 ], now );

	}

	report.expect ( sessions [ 0 ].people.count ( ) == 1 && sessions [ 0 ].people [ 0 ].name == "Agent" && sessions [ 0 ].people [ 0 ].state == workshop::share_state::WAITING, "and waits to be let in like anyone else" );
	workshop::actions_command ( registry, at [ 0 ], "share_stop" );
	report.expect ( !os::file_exists ( stock::path_join ( root, ".lathe/shared" ) ), "the invitation goes when sharing stops" );
	workshop::sharing_stop ( sessions [ 1 ], workshop::share_refusal::CLOSED, now );
	os::folder_remove_tree ( root );

}

void tests::damaged_sharing_messages_change_nothing ( check& report ) {

	workshop::journal_step step;
	workshop::journal_op op;
	stock::pack_writer whole;
	stock::random_state random = stock::random_seeded ( 4, 4 );
	int32_t taken = 0;

	op.id = 12;
	op.type = stock::text ( "health" );
	op.after = stock::text ( "@12 health.amount 3\n" );
	step.title = stock::text ( "Set health.amount" );
	step.ops.push ( op );
	report.expect ( workshop::words_op_fine ( op ), "a change of one entity's component is taken" );
	op.after = stock::text ( "@12 health.amount 3\n@13 health.amount 3\n" );
	report.expect ( !workshop::words_op_fine ( op ), "one that slips in another entity is not" );
	op.after = stock::text ( "@12 healthy.amount 3\n" );
	report.expect ( !workshop::words_op_fine ( op ), "nor one that slips in another component" );

	const char* paths [ 8 ] = { "../away.body", "C:/away.body", "/away.body", "a//b.body", "models\\away.body", "models/away.cpp", "models/con.body", "" };

	for ( const char* path : paths )
		report.expect ( !workshop::words_path_fine ( stock::text ( path ) ), path );

	report.expect ( workshop::words_path_fine ( stock::text ( "models/runner.body" ) ), "a file of the project is" );
	workshop::words_step ( whole, 3, step );
	whole.finish ( );

	for ( int32_t i = 0; i < 20000; i++ ) {

		stock::list < uint8_t > bytes = whole.bytes;
		workshop::journal_step read;
		uint32_t person = 0;

		for ( uint32_t change = 0; change <= stock::random_below ( random, 3 ); change++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		bytes.resize ( static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) + 1 );

		stock::pack_reader in ( bytes.data ( ), bytes.count ( ) );

		if ( !workshop::words_step ( in, person, read ) )
			continue;

		taken++;

		for ( const workshop::journal_op& one : read.ops )
			report.expect ( workshop::words_op_fine ( one ), "whatever is read from damaged bytes is still about one entity" );

	}

	report.expect ( taken < 20000, "and most of it is refused" );

}

void tests::sharing_tests ( suite& into ) {

	into.add ( "values_changed_by_two_people_are_both_kept", values_changed_by_two_people_are_both_kept );
	into.add ( "editors_far_apart_end_with_the_same_scene", editors_far_apart_end_with_the_same_scene );
	into.add ( "undo_takes_back_only_what_its_person_did", undo_takes_back_only_what_its_person_did );
	into.add ( "a_change_is_not_settled_until_it_has_arrived", a_change_is_not_settled_until_it_has_arrived );
	into.add ( "two_moves_that_make_a_circle_keep_the_first", two_moves_that_make_a_circle_keep_the_first );
	into.add ( "watching_guests_cannot_change_the_scene", watching_guests_cannot_change_the_scene );
	into.add ( "nobody_gets_in_without_the_invitation_and_the_host", nobody_gets_in_without_the_invitation_and_the_host );
	into.add ( "a_scene_that_drifted_apart_is_sent_again", a_scene_that_drifted_apart_is_sent_again );
	into.add ( "people_and_what_their_tools_do_are_seen_by_all", people_and_what_their_tools_do_are_seen_by_all );
	into.add ( "a_followed_person_is_kept_in_view", a_followed_person_is_kept_in_view );
	into.add ( "a_tool_finds_the_scene_shared_on_its_computer", a_tool_finds_the_scene_shared_on_its_computer );
	into.add ( "damaged_sharing_messages_change_nothing", damaged_sharing_messages_change_nothing );

}