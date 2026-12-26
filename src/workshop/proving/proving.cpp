#include "workshop/proving/proving.h"
#include "workshop/browsing/browsing.h"
#include "workshop/bindings/bindings.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/making/making.h"
#include "workshop/playing/playing.h"
#include "workshop/rigging/rigging.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::draft_kind workshop::proving_draft = {
	.noun = "trial file",
	.maker = "trial_create",
	.component = "",
	.field = "",
	.size_most = TRIALS_FILE_MOST
};

void workshop::proving_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The trial file, such as trials/door.trial", .required = true };
	const argument_row scene = { .name = "scene", .tip = "The scene it plays, from the game's folder; the open one when left out" };
	const argument_row seconds = { .name = "seconds", .kind = argument_kind::NUMBER, .tip = "How long it plays, up to 600" };
	const argument_row faults = { .name = "faults", .kind = argument_kind::TRUTH, .tip = "true lets the game tell of faults without failing" };
	const argument_row step = { .name = "step", .kind = argument_kind::NUMBER, .tip = "The step, by its number in trial_read", .required = true };
	const argument_row act = { .name = "act", .tip = "What the step does: hold, send or expect" };
	const argument_row at = { .name = "at", .kind = argument_kind::NUMBER, .tip = "When, in seconds from the start" };
	const argument_row until = { .name = "until", .kind = argument_kind::NUMBER, .tip = "When a hold ends, or by when what is expected has to be true" };
	const argument_row word = { .name = "word", .tip = "The input action to hold, or the word to send to deeds" };
	const argument_row x = { .name = "x", .kind = argument_kind::NUMBER, .tip = "How far an axis is held, or the number sent" };
	const argument_row y = { .name = "y", .kind = argument_kind::NUMBER, .tip = "The second axis of a stick" };
	const argument_row player = { .name = "player", .kind = argument_kind::NUMBER, .tip = "Whose input it is, from 1" };
	const argument_row who = { .name = "who", .tip = "The name of the entity looked at" };
	const argument_row field = { .name = "field", .tip = "The field looked at, such as position.value.y" };
	const argument_row test = { .name = "test", .tip = "above, below, at_least, at_most, equal, not_equal, exists or gone" };
	const argument_row value = { .name = "value", .tip = "What the field is held against" };
	const argument_row always = { .name = "always", .kind = argument_kind::TRUTH, .tip = "true wants it to be true all the time from at to until" };
	const action_row rows [ ] = {
		{
			.name = "trial_create",
			.title = "Create trial",
			.description = "Writes a trial file: a scene the game plays by itself while the trial presses its input and looks whether what should happen does. The file stays when it is undone.",
			.menu = "Play/Trials/Create trial",
			.keywords = "test unit automated check regression",
			.needs = editing,
			.run = proving_create,
			.arguments = { path, scene, seconds }
		},
		{
			.name = "trial_set",
			.title = "Change trial",
			.description = "Changes the scene a trial plays, how long, and whether faults fail it. What is left out stays as it is.",
			.keywords = "test automated check",
			.needs = editing,
			.run = proving_set,
			.arguments = { path, scene, seconds, faults }
		},
		{
			.name = "trial_step_add",
			.title = "Add step to trial",
			.description = "Adds a step to a trial: hold presses an input action, send sends a word to deeds and expect looks at an entity. It is one step to undo and gives the new step's number.",
			.keywords = "test assert input automated",
			.needs = editing,
			.run = proving_step_add,
			.arguments = { path, act, at, until, word, x, y, player, who, field, test, value, always }
		},
		{
			.name = "trial_step_set",
			.title = "Change step of trial",
			.description = "Changes a step of a trial. What is left out stays as it is.",
			.keywords = "test assert input automated",
			.needs = editing,
			.run = proving_step_set,
			.arguments = { path, step, act, at, until, word, x, y, player, who, field, test, value, always }
		},
		{
			.name = "trial_step_remove",
			.title = "Remove step from trial",
			.description = "Removes a step from a trial.",
			.keywords = "test delete",
			.needs = editing,
			.run = proving_step_remove,
			.arguments = { path, step }
		},
		{
			.name = "trial_read",
			.title = "Read trial",
			.description = "Lists the steps of a trial, one per line with their numbers, or all trials of the game when path is left out.",
			.keywords = "test list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = proving_read,
			.arguments = { { .name = "path", .tip = "The trial file; all of them are listed when left out" } }
		},
		{
			.name = "trial_run",
			.title = "Run trials",
			.shape = gui::glyph::PLAY,
			.description = "Plays a trial, or every trial in the game's trials folder, as fast as the PC can and apart from the open scene, and says which fail and why.",
			.menu = "Play/Trials/Run trials",
			.keywords = "test unit automated check regression all",
			.needs = editing,
			.journaled = false,
			.run = proving_run,
			.arguments = { { .name = "path", .tip = "The trial file; all of them run when left out" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::proving_open ( const action_values& given, trial_edit& out, stock::text& why ) {

	const char* path = given.get ( "path" );

	out = trial_edit ( );
	out.path = stock::text ( path );

	return drafting_load ( proving_draft, path, out.before, why ) && play::trials_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::proving_keep ( action_context& at, trial_edit& edit, const char* title, int32_t step, action_result& out ) {

	stock::text after;

	step = play::trials_settle ( edit.made, step );

	if ( !play::trials_fine ( edit.made, out.message ) )
		return false;

	play::trials_write ( edit.made, after );

	if ( !drafting_store ( at, edit.path, edit.before, after, title, out ) )
		return false;

	if ( at.proving && at.proving->path == edit.path )
		at.proving->step = step;

	if ( step != PROVING_WHOLE )
		out.value = stock::writer ( ).number ( step ).take ( );

	return true;

}

bool workshop::proving_which ( const trial_edit& edit, const action_values& given, int32_t& step, action_result& out ) {

	double wanted = rigging_number ( given, "step", -1.0 );

	step = wanted >= 0.0 && wanted < static_cast < double > ( edit.made.steps.count ( ) ) ? static_cast < int32_t > ( wanted ) : PROVING_WHOLE;

	if ( step != PROVING_WHOLE )
		return true;

	out.message = stock::writer ( ).add ( edit.path ).add ( " has " ).number ( edit.made.steps.count ( ) ).add ( " steps, numbered from 0; trial_read lists them" ).take ( );

	return false;

}

bool workshop::proving_fill ( const action_values& given, play::trial_step& into, action_result& out ) {

	float length = into.until - into.at;

	if ( machining_given ( given, "act" ) && !play::trials_act_find ( given.get ( "act" ), into.act ) ) {

		out.message = stock::text ( "a step does hold, send or expect" );

		return false;

	}

	if ( machining_given ( given, "test" ) && !play::trials_test_find ( given.get ( "test" ), into.test ) ) {

		out.message = stock::text ( "a test is above, below, at_least, at_most, equal, not_equal, exists or gone" );

		return false;

	}

	into.at = static_cast < float > ( rigging_number ( given, "at", static_cast < double > ( into.at ) ) );
	into.until = static_cast < float > ( rigging_number ( given, "until", static_cast < double > ( into.at + length ) ) );
	into.x = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( into.x ) ) );
	into.y = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( into.y ) ) );
	into.player = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "player", static_cast < double > ( into.player ) ), 1.0, 64.0 ) );

	if ( machining_given ( given, "always" ) )
		into.always = stock::text ( given.get ( "always" ) ) == "true";

	if ( given.has ( "word" ) )
		into.word = stock::text ( given.get ( "word" ) );

	if ( given.has ( "who" ) )
		into.who = stock::text ( given.get ( "who" ) );

	if ( given.has ( "field" ) )
		into.field = stock::text ( given.get ( "field" ) );

	if ( given.has ( "value" ) )
		into.value = stock::text ( given.get ( "value" ) );

	if ( into.act != play::trial_act::EXPECT && into.word.empty ( ) )
		into.word = stock::text ( into.act == play::trial_act::HOLD ? "jump" : "word" );

	if ( into.act == play::trial_act::EXPECT && into.who.empty ( ) )
		into.who = stock::text ( "Player" );

	if ( into.act == play::trial_act::EXPECT && into.test != play::trial_test::EXISTS && into.test != play::trial_test::GONE ) {

		into.field = into.field.empty ( ) ? stock::text ( "position.value.y" ) : into.field;
		into.value = into.value.empty ( ) ? stock::text ( "0" ) : into.value;

	}

	return true;

}

void workshop::proving_files ( const stock::text& root, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( os::folder_walk ( stock::path_join ( root, PROVING_FOLDER ), found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : found )
		if ( !one.folder && one.name.ends ( TRIALS_EXTENSION ) )
			out.push ( stock::path_normalize ( stock::path_join ( stock::text ( PROVING_FOLDER ), one.name ) ) );

	stock::sort_stable ( out, [ ] ( const stock::text& a, const stock::text& b ) {

		return a < b;

	} );

}

void workshop::proving_wish ( const action_context& at, input::action_map& controls, bool controlled, play::proof_wish& out ) {

	out.stocked = at.doc->in;
	out.modules = at.modules;
	out.tags = &at.game->tags;
	out.controls = controlled ? &controls : nullptr;
	out.root = browsing_root ( *at.game );
	out.time = at.game->time;

}

bool workshop::proving_all ( action_context& at, const stock::text& only, stock::list < play::proof >& out, stock::text& why ) {

	play::play_state desk;
	play::proof_wish wish;
	stock::list < stock::text > files;

	if ( !at.modules || !at.game || !at.doc ) {

		why = stock::text ( "trials need a project with its code loaded" );

		return false;

	}

	playing_freshen ( *at.doc, *at.game );

	if ( !bindings_play ( at.game, desk, why ) )
		return false;

	proving_wish ( at, desk.controls, desk.controlled, wish );

	if ( only.empty ( ) )
		proving_files ( wish.root, files );
	else
		files.push ( only );

	if ( files.empty ( ) ) {

		why = stock::text ( "the game has no trials; trial_create makes one in its trials folder" );

		return false;

	}

	for ( const stock::text& file : files ) {

		play::proof one;
		play::trial made;
		stock::text letters;

		one.path = file;

		if ( drafting_load ( proving_draft, file.get ( ), letters, one.why ) && play::trials_read ( letters.get ( ), letters.size ( ), made, one.why ) )
			play::proving_run ( wish, made, one );

		one.ran = true;

		if ( at.proving )
			proving_note ( *at.proving, one );

		out.push ( stock::move ( one ) );

	}

	return true;

}

void workshop::proving_note ( proving_sheet& sheet, const play::proof& one ) {

	for ( play::proof& held : sheet.proofs ) {

		if ( !( held.path == one.path ) )
			continue;

		held = one;

		return;

	}

	sheet.proofs.push ( one );

}

bool workshop::proving_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	const world::scene_slot* open = world::scenes_slot ( *at.doc->set, at.doc->scene );
	play::trial made;
	stock::text written;

	if ( !drafting_free ( proving_draft, path, out ) )
		return false;

	if ( !stock::text ( path ).ends ( TRIALS_EXTENSION ) || !stock::path_normalize ( stock::text ( path ) ).starts ( PROVING_FOLDER "/" ) ) {

		out.message = stock::text ( "a trial file lies in the trials folder and ends in .trial, such as trials/door.trial" );

		return false;

	}

	if ( machining_given ( given, "scene" ) )
		made.scene = stock::text ( given.get ( "scene" ) );
	else if ( open )
		making_relative ( browsing_root ( *at.game ), open->name, made.scene );

	made.seconds = static_cast < float > ( rigging_number ( given, "seconds", static_cast < double > ( made.seconds ) ) );

	if ( !play::trials_fine ( made, out.message ) )
		return false;

	play::trials_write ( made, written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	if ( at.proving ) {

		at.proving->path = stock::text ( path );
		at.proving->step = PROVING_WHOLE;
		at.proving->looked = 0;

	}

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TRIALS ) );

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "wrote " ).add ( path ).add ( "; trial_step_add adds what it does" ).take ( );

	return true;

}

bool workshop::proving_set ( action_context& at, const action_values& given, action_result& out ) {

	trial_edit edit;

	if ( !proving_open ( given, edit, out.message ) )
		return false;

	if ( machining_given ( given, "scene" ) )
		edit.made.scene = stock::text ( given.get ( "scene" ) );

	if ( machining_given ( given, "faults" ) )
		edit.made.faults = stock::text ( given.get ( "faults" ) ) == "true";

	edit.made.seconds = static_cast < float > ( rigging_number ( given, "seconds", static_cast < double > ( edit.made.seconds ) ) );

	if ( !proving_keep ( at, edit, "change trial", PROVING_WHOLE, out ) )
		return false;

	out.message = stock::writer ( ).add ( edit.path ).add ( " plays " ).add ( edit.made.scene ).add ( " for " ).real ( edit.made.seconds ).add ( " s" ).take ( );

	return true;

}

bool workshop::proving_step_add ( action_context& at, const action_values& given, action_result& out ) {

	trial_edit edit;
	play::trial_step made;

	if ( !proving_open ( given, edit, out.message ) || !proving_fill ( given, made, out ) )
		return false;

	stock::text title = play::trials_title ( made );

	edit.made.steps.push ( stock::move ( made ) );

	if ( !proving_keep ( at, edit, "add step to trial", edit.made.steps.count ( ) - 1, out ) )
		return false;

	out.message = stock::writer ( ).add ( "added step " ).add ( out.value ).add ( ", " ).add ( title ).take ( );

	return true;

}

bool workshop::proving_step_set ( action_context& at, const action_values& given, action_result& out ) {

	trial_edit edit;
	int32_t step = 0;

	if ( !proving_open ( given, edit, out.message ) || !proving_which ( edit, given, step, out ) || !proving_fill ( given, edit.made.steps [ step ], out ) )
		return false;

	stock::text title = play::trials_title ( edit.made.steps [ step ] );

	if ( !proving_keep ( at, edit, "change step of trial", step, out ) )
		return false;

	out.message = stock::writer ( ).add ( "changed step " ).add ( out.value ).add ( ", " ).add ( title ).take ( );

	return true;

}

bool workshop::proving_step_remove ( action_context& at, const action_values& given, action_result& out ) {

	trial_edit edit;
	int32_t step = 0;

	if ( !proving_open ( given, edit, out.message ) || !proving_which ( edit, given, step, out ) )
		return false;

	edit.made.steps.remove ( step );

	if ( !proving_keep ( at, edit, "remove step from trial", PROVING_WHOLE, out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed step " ).number ( step ).take ( );

	return true;

}

bool workshop::proving_read ( action_context& at, const action_values& given, action_result& out ) {

	trial_edit edit;
	stock::writer lines;

	if ( !machining_given ( given, "path" ) ) {

		stock::list < stock::text > files;

		proving_files ( browsing_root ( *at.game ), files );

		for ( const stock::text& file : files )
			lines.add ( file ).letter ( '\n' );

		out.value = lines.take ( );
		out.message = stock::writer ( ).number ( files.count ( ) ).add ( files.count ( ) == 1 ? " trial" : " trials" ).take ( );

		return true;

	}

	if ( !proving_open ( given, edit, out.message ) )
		return false;

	for ( int32_t i = 0; i < edit.made.steps.count ( ); i++ ) {

		const play::trial_step& one = edit.made.steps [ i ];

		lines.number ( i ).add ( " at " ).real ( one.at );

		if ( one.until > one.at )
			lines.add ( one.always ? " all the time to " : " until " ).real ( one.until );

		lines.add ( ", " ).add ( play::trials_title ( one ) ).letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).add ( edit.made.scene ).add ( " for " ).real ( edit.made.seconds ).add ( " s, " ).number ( edit.made.steps.count ( ) ).add ( edit.made.steps.count ( ) == 1 ? " step" : " steps" ).take ( );

	return true;

}

bool workshop::proving_run ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < play::proof > proofs;
	stock::writer lines;
	int32_t failed = 0;

	if ( !proving_all ( at, stock::text ( given.get ( "path" ) ), proofs, out.message ) )
		return false;

	for ( const play::proof& one : proofs ) {

		failed += one.fine ? 0 : 1;
		lines.add ( one.fine ? "held " : "failed " ).add ( one.path );

		if ( !one.fine )
			lines.add ( ": " ).add ( one.why );

		lines.letter ( '\n' );

	}

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TRIALS ) );

	out.value = lines.take ( );
	out.message = failed == 0 ? stock::writer ( ).number ( proofs.count ( ) ).add ( proofs.count ( ) == 1 ? " trial held" : " trials held" ).take ( ) : stock::writer ( ).number ( failed ).add ( " of " ).number ( proofs.count ( ) ).add ( proofs.count ( ) == 1 ? " trial failed" : " trials failed" ).take ( );

	return failed == 0;

}