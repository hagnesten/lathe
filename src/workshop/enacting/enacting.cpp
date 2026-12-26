#include "workshop/enacting/enacting.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::draft_kind workshop::enacting_draft = {
	.noun = "deeds file",
	.maker = "deeds_create",
	.component = "deeds",
	.field = "deeds.file",
	.size_most = DEEDS_FILE_MOST
};

void workshop::enacting_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The deeds file in the game's folder, such as door.deeds", .required = true };
	const argument_row which = { .name = "deed", .kind = argument_kind::NUMBER, .tip = "The deed, by its number in deeds_read", .required = true };
	const argument_row step = { .name = "step", .kind = argument_kind::NUMBER, .tip = "The step of the deed, from 0", .required = true };
	const argument_row to = { .name = "to", .kind = argument_kind::NUMBER, .tip = "Its new place, from 0", .required = true };
	const argument_row when = { .name = "when", .tip = "What starts it: start, every, press, touch, leave, hear or become" };
	const argument_row name = { .name = "name", .tip = "What the deed is called in the Deeds view" };
	const argument_row word = { .name = "word", .tip = "The input action for press, the word for hear, the name or tag of the other entity for touch and leave" };
	const argument_row seconds = { .name = "seconds", .kind = argument_kind::NUMBER, .tip = "How often every starts" };
	const argument_row act = { .name = "act", .tip = "What the step does: set, add, field, grow, make, remove, on, off, send, wait, scene, say, give or take" };
	const argument_row who = { .name = "who", .tip = "The entity it does it to: self, other, parent or a name; empty is self" };
	const argument_row about = { .name = "word", .tip = "The value, the field as component.field, the pattern, the word to send or the scene" };
	const argument_row value = { .name = "value", .tip = "What field writes, such as 1 0 0, true, =score for a value, or the words of say" };
	const argument_row amount = { .name = "amount", .kind = argument_kind::NUMBER, .tip = "The number for set, add, grow and send, or the seconds of wait" };
	const argument_row place = { .name = "at", .kind = argument_kind::NUMBER, .tip = "Its place, from 0; last when left out" };
	const action_row rows [ ] = {
		{
			.name = "deeds_create",
			.title = "Create deeds",
			.description = "Writes a deeds file to start from and gives an entity deeds that use it. Giving it to the entity is one step; the file stays.",
			.menu = "Component/Logic/Deeds",
			.keywords = "visual script event trigger blueprint logic no code",
			.needs = editing,
			.run = enacting_create,
			.arguments = {
				path,
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity that does them, as @id", .required = true }
			}
		},
		{
			.name = "deed_add",
			.title = "Add deed",
			.description = "Adds a deed to a deeds file: what starts it. deed_step_add then adds what it does. It is one step to undo and gives the new deed's number.",
			.keywords = "visual script event trigger",
			.needs = editing,
			.run = enacting_add,
			.arguments = { path, when, word, seconds, name, place }
		},
		{
			.name = "deed_set",
			.title = "Change deed",
			.description = "Changes what starts a deed, or its name. What is left out stays as it is.",
			.keywords = "visual script event trigger",
			.needs = editing,
			.run = enacting_set,
			.arguments = { path, which, when, word, seconds, name }
		},
		{
			.name = "deed_move",
			.title = "Move deed",
			.description = "Moves a deed to another place in its file. Deeds that start on the same tick run from the top down.",
			.keywords = "visual script order",
			.needs = editing,
			.run = enacting_move,
			.arguments = { path, which, to }
		},
		{
			.name = "deed_remove",
			.title = "Remove deed",
			.description = "Removes a deed and its steps from a deeds file.",
			.keywords = "visual script delete",
			.needs = editing,
			.run = enacting_remove,
			.arguments = { path, which }
		},
		{
			.name = "deed_step_add",
			.title = "Add step to deed",
			.description = "Adds something a deed does. Steps run in order, and wait holds the ones after it. It is one step to undo and gives the new step's number.",
			.keywords = "visual script node action",
			.needs = editing,
			.run = enacting_step_add,
			.arguments = { path, which, act, who, about, value, amount, place }
		},
		{
			.name = "deed_step_set",
			.title = "Change step of deed",
			.description = "Changes a step of a deed. What is left out stays as it is.",
			.keywords = "visual script node action",
			.needs = editing,
			.run = enacting_step_set,
			.arguments = { path, which, step, act, who, about, value, amount }
		},
		{
			.name = "deed_step_move",
			.title = "Move step of deed",
			.description = "Moves a step to another place in its deed.",
			.keywords = "visual script order",
			.needs = editing,
			.run = enacting_step_move,
			.arguments = { path, which, step, to }
		},
		{
			.name = "deed_step_remove",
			.title = "Remove step from deed",
			.description = "Removes a step from a deed.",
			.keywords = "visual script delete",
			.needs = editing,
			.run = enacting_step_remove,
			.arguments = { path, which, step }
		},
		{
			.name = "deed_value_set",
			.title = "Set value of deeds",
			.description = "Changes what a value of a deeds file starts at, or adds the value.",
			.keywords = "visual script variable",
			.needs = editing,
			.run = enacting_value_set,
			.arguments = {
				path,
				{ .name = "name", .tip = "The value", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "What it starts at", .fallback = "0" }
			}
		},
		{
			.name = "deed_value_remove",
			.title = "Remove value from deeds",
			.description = "Removes a value from a deeds file. A value that a test or a step uses stays.",
			.keywords = "visual script variable delete",
			.needs = editing,
			.run = enacting_value_remove,
			.arguments = { path, { .name = "name", .tip = "The value", .required = true } }
		},
		{
			.name = "deed_test_set",
			.title = "Set test of deed",
			.description = "Changes a test of a deed, or adds one. A deed starts only when all its tests hold.",
			.keywords = "visual script condition if",
			.needs = editing,
			.run = enacting_test_set,
			.arguments = {
				path,
				which,
				{ .name = "test", .kind = argument_kind::NUMBER, .tip = "The test, from 0; a new one when left out" },
				{ .name = "fact", .tip = "The value it looks at" },
				{ .name = "check", .tip = "above, below, at_least, at_most, equal, not_equal, set or unset" },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "The number it is held against" }
			}
		},
		{
			.name = "deed_test_remove",
			.title = "Remove test from deed",
			.description = "Removes a test from a deed.",
			.keywords = "visual script condition delete",
			.needs = editing,
			.run = enacting_test_remove,
			.arguments = { path, which, { .name = "test", .kind = argument_kind::NUMBER, .tip = "The test, from 0", .required = true } }
		},
		{
			.name = "deeds_read",
			.title = "Read deeds",
			.description = "Lists the values and the deeds of a deeds file, one per line, each deed with its number and its steps under it.",
			.keywords = "visual script list outline",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = enacting_read,
			.arguments = { path }
		},
		{
			.name = "deeds_edit",
			.title = "Edit deeds",
			.description = "Shows a deeds file in the Deeds view, with one of its deeds selected.",
			.keywords = "visual script open view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = enacting_show,
			.arguments = { path, { .name = "deed", .kind = argument_kind::NUMBER, .tip = "The deed to select", .fallback = "0" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::enacting_open ( const action_values& given, deed_edit& out, stock::text& why ) {

	const char* path = given.get ( "path" );

	out = deed_edit ( );
	out.path = stock::text ( path );

	return drafting_load ( enacting_draft, path, out.before, why ) && play::deeds_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::enacting_keep ( action_context& at, deed_edit& edit, const char* title, int32_t deed, int32_t step, action_result& out ) {

	stock::text after;

	play::deeds_settle ( edit.made );

	if ( !play::deeds_fine ( edit.made, out.message ) )
		return false;

	play::deeds_write ( edit.made, after );

	if ( !drafting_store ( at, edit.path, edit.before, after, title, out ) )
		return false;

	if ( at.enacting && at.enacting->path == edit.path && deed >= 0 ) {

		at.enacting->deed = deed;
		at.enacting->step = step;

	}

	return true;

}

bool workshop::enacting_which ( const deed_edit& edit, const action_values& given, int32_t& deed, action_result& out ) {

	double wanted = rigging_number ( given, "deed", 0.0 );

	deed = wanted >= 0.0 && wanted < static_cast < double > ( edit.made.deeds.count ( ) ) ? static_cast < int32_t > ( wanted ) : -1;

	if ( deed >= 0 )
		return true;

	out.message = stock::writer ( ).add ( edit.path ).add ( " has " ).number ( edit.made.deeds.count ( ) ).add ( " deeds, numbered from 0; deeds_read lists them" ).take ( );

	return false;

}

bool workshop::enacting_which_step ( const deed_edit& edit, const action_values& given, int32_t& deed, int32_t& step, action_result& out ) {

	if ( !enacting_which ( edit, given, deed, out ) )
		return false;

	double wanted = rigging_number ( given, "step", -1.0 );
	int32_t count = edit.made.deeds [ deed ].steps.count ( );

	step = wanted >= 0.0 && wanted < static_cast < double > ( count ) ? static_cast < int32_t > ( wanted ) : -1;

	if ( step >= 0 )
		return true;

	out.message = stock::writer ( ).add ( "deed " ).number ( deed ).add ( " has " ).number ( count ).add ( " steps, numbered from 0; deeds_read lists them" ).take ( );

	return false;

}

int32_t workshop::enacting_place ( const action_values& given, int32_t count ) {

	double wanted = rigging_number ( given, "at", static_cast < double > ( count ) );

	return static_cast < int32_t > ( stock::clamp ( wanted, 0.0, static_cast < double > ( count ) ) );

}

bool workshop::enacting_fill ( const action_values& given, play::deed& into, action_result& out ) {

	play::deed_start was = into.start;

	if ( machining_given ( given, "when" ) && !play::deeds_start_find ( given.get ( "when" ), into.start ) ) {

		out.message = stock::writer ( ).add ( "nothing starts at " ).add ( given.get ( "when" ) ).add ( "; a deed starts at start, every, press, touch, leave, hear or become" ).take ( );

		return false;

	}

	if ( into.start != was )
		into.word = stock::text ( );

	into.seconds = static_cast < float > ( rigging_number ( given, "seconds", static_cast < double > ( into.seconds ) ) );

	if ( given.has ( "word" ) )
		into.word = stock::text ( given.get ( "word" ) );

	if ( given.has ( "name" ) )
		into.name = stock::text ( given.get ( "name" ) );

	if ( into.start == play::deed_start::PRESS && into.word.empty ( ) )
		into.word = stock::text ( "jump" );

	if ( into.start == play::deed_start::HEAR && into.word.empty ( ) )
		into.word = stock::text ( "word" );

	return true;

}

bool workshop::enacting_fill_step ( const action_values& given, const play::deed_book& of, play::deed_step& into, action_result& out ) {

	play::deed_act before = into.act;

	if ( machining_given ( given, "act" ) && !play::deeds_act_find ( given.get ( "act" ), into.act ) ) {

		out.message = stock::writer ( ).add ( "no step does " ).add ( given.get ( "act" ) ).add ( "; a step does set, add, field, grow, make, remove, on, off, send, wait, scene, say, give or take" ).take ( );

		return false;

	}

	if ( into.act != before )
		into.word = stock::text ( );

	if ( given.has ( "who" ) )
		into.who = stock::text ( given.get ( "who" ) );

	if ( given.has ( "word" ) )
		into.word = stock::text ( given.get ( "word" ) );

	if ( given.has ( "value" ) )
		into.value = stock::text ( given.get ( "value" ) );

	into.amount = static_cast < float > ( rigging_number ( given, "amount", static_cast < double > ( into.amount ) ) );

	if ( !into.word.empty ( ) )
		return true;

	if ( ( into.act == play::deed_act::SET || into.act == play::deed_act::ADD ) && !of.values.empty ( ) )
		into.word = of.values [ 0 ].name;

	if ( into.act == play::deed_act::FIELD || into.act == play::deed_act::GROW )
		into.word = stock::text ( "position.value" );

	if ( into.act == play::deed_act::FIELD && into.value.empty ( ) )
		into.value = stock::text ( "0 0 0" );

	if ( into.act == play::deed_act::MAKE )
		into.word = stock::text ( "pattern" );

	if ( into.act == play::deed_act::SEND )
		into.word = stock::text ( "word" );

	if ( into.act == play::deed_act::GIVE || into.act == play::deed_act::TAKE ) {

		into.word = into.word.empty ( ) ? stock::text ( "item" ) : into.word;
		into.amount = into.amount == 0.0f ? 1.0f : into.amount;

	}

	if ( into.act == play::deed_act::SCENE )
		into.word = stock::text ( "main" );

	return true;

}

bool workshop::enacting_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	play::deed_book made;
	play::deed first;
	play::deed_step says;
	stock::text written;

	if ( !drafting_free ( enacting_draft, path, out ) )
		return false;

	if ( !one.valid ( ) || !stock::text ( path ).ends ( DEEDS_EXTENSION ) ) {

		out.message = stock::text ( one.valid ( ) ? "a deeds file ends in .deeds" : "there is no entity with that id in the document" );

		return false;

	}

	says.act = play::deed_act::SAY;
	says.value = stock::text ( "started" );
	first.steps.push ( stock::move ( says ) );
	made.deeds.push ( stock::move ( first ) );
	play::deeds_write ( made, written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	if ( !drafting_give ( at, enacting_draft, path, id, world::world_has ( *at.doc->in, one, at.doc->in->types.deeds ), out ) )
		return false;

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "wrote " ).add ( path ).add ( "; deeds_edit shows it" ).take ( );

	return true;

}

bool workshop::enacting_add ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	play::deed made;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_fill ( given, made, out ) )
		return false;

	if ( made.start == play::deed_start::BECOME && !edit.made.values.empty ( ) ) {

		play::mind_test test;

		test.fact = edit.made.values [ 0 ].name;
		made.tests.when.push ( stock::move ( test ) );

	}

	int32_t place = enacting_place ( given, edit.made.deeds.count ( ) );
	stock::text title = play::deeds_title ( made );

	edit.made.deeds.insert ( place, stock::move ( made ) );

	if ( !enacting_keep ( at, edit, "add deed", place, ENACTING_WHOLE, out ) )
		return false;

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( "added deed " ).number ( place ).add ( ", " ).add ( title ).take ( );

	return true;

}

bool workshop::enacting_set ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which ( edit, given, deed, out ) || !enacting_fill ( given, edit.made.deeds [ deed ], out ) || !enacting_keep ( at, edit, "change deed", -1, 0, out ) )
		return false;

	out.message = stock::writer ( ).add ( "changed deed " ).number ( deed ).add ( ", " ).add ( play::deeds_title ( edit.made.deeds [ deed ] ) ).take ( );

	return true;

}

bool workshop::enacting_move ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which ( edit, given, deed, out ) )
		return false;

	int32_t to = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "to", 0.0 ), 0.0, static_cast < double > ( edit.made.deeds.count ( ) - 1 ) ) );
	play::deed moved = edit.made.deeds [ deed ];

	edit.made.deeds.remove ( deed );
	edit.made.deeds.insert ( to, stock::move ( moved ) );

	if ( !enacting_keep ( at, edit, "move deed", to, ENACTING_WHOLE, out ) )
		return false;

	out.value = stock::writer ( ).number ( to ).take ( );
	out.message = stock::writer ( ).add ( "it is now deed " ).number ( to ).take ( );

	return true;

}

bool workshop::enacting_remove ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which ( edit, given, deed, out ) )
		return false;

	edit.made.deeds.remove ( deed );

	if ( !enacting_keep ( at, edit, "remove deed", stock::max ( deed - 1, 0 ), ENACTING_WHOLE, out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed deed " ).number ( deed ).take ( );

	return true;

}

bool workshop::enacting_step_add ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	play::deed_step made;
	int32_t deed = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which ( edit, given, deed, out ) || !enacting_fill_step ( given, edit.made, made, out ) )
		return false;

	int32_t place = enacting_place ( given, edit.made.deeds [ deed ].steps.count ( ) );
	stock::text title = play::deeds_step_title ( made );

	edit.made.deeds [ deed ].steps.insert ( place, stock::move ( made ) );

	if ( !enacting_keep ( at, edit, "add step to deed", deed, place, out ) )
		return false;

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( "added step " ).number ( place ).add ( ", " ).add ( title ).take ( );

	return true;

}

bool workshop::enacting_step_set ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;
	int32_t step = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which_step ( edit, given, deed, step, out ) || !enacting_fill_step ( given, edit.made, edit.made.deeds [ deed ].steps [ step ], out ) || !enacting_keep ( at, edit, "change step of deed", -1, 0, out ) )
		return false;

	out.message = stock::writer ( ).add ( "changed step " ).number ( step ).add ( ", " ).add ( play::deeds_step_title ( edit.made.deeds [ deed ].steps [ step ] ) ).take ( );

	return true;

}

bool workshop::enacting_step_move ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;
	int32_t step = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which_step ( edit, given, deed, step, out ) )
		return false;

	stock::list < play::deed_step >& steps = edit.made.deeds [ deed ].steps;
	int32_t to = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "to", 0.0 ), 0.0, static_cast < double > ( steps.count ( ) - 1 ) ) );
	play::deed_step moved = steps [ step ];

	steps.remove ( step );
	steps.insert ( to, stock::move ( moved ) );

	if ( !enacting_keep ( at, edit, "move step of deed", deed, to, out ) )
		return false;

	out.value = stock::writer ( ).number ( to ).take ( );
	out.message = stock::writer ( ).add ( "it is now step " ).number ( to ).take ( );

	return true;

}

bool workshop::enacting_step_remove ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;
	int32_t step = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which_step ( edit, given, deed, step, out ) )
		return false;

	edit.made.deeds [ deed ].steps.remove ( step );

	if ( !enacting_keep ( at, edit, "remove step from deed", deed, step > 0 ? step - 1 : ENACTING_WHOLE, out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed step " ).number ( step ).take ( );

	return true;

}

bool workshop::enacting_value_set ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	stock::text name ( given.get ( "name" ) );
	float value = static_cast < float > ( rigging_number ( given, "value", 0.0 ) );
	bool known = false;

	if ( !enacting_open ( given, edit, out.message ) )
		return false;

	for ( play::mind_fact& one : edit.made.values ) {

		if ( !( one.name == name ) )
			continue;

		one.value = value;
		known = true;

	}

	if ( !known )
		edit.made.values.push ( { name, value } );

	if ( !enacting_keep ( at, edit, known ? "change value of deeds" : "add value to deeds", -1, 0, out ) )
		return false;

	out.message = stock::writer ( ).add ( name ).add ( " starts at " ).real ( value ).take ( );

	return true;

}

bool workshop::enacting_value_remove ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	stock::text name ( given.get ( "name" ) );
	bool known = false;

	if ( !enacting_open ( given, edit, out.message ) )
		return false;

	for ( int32_t i = edit.made.values.count ( ) - 1; i >= 0; i-- ) {

		if ( !( edit.made.values [ i ].name == name ) )
			continue;

		edit.made.values.remove ( i );
		known = true;

	}

	if ( !known ) {

		out.message = stock::writer ( ).add ( edit.path ).add ( " has no value called " ).add ( name ).take ( );

		return false;

	}

	if ( !enacting_keep ( at, edit, "remove value from deeds", -1, 0, out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed " ).add ( name ).take ( );

	return true;

}

bool workshop::enacting_test_set ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which ( edit, given, deed, out ) )
		return false;

	stock::list < play::mind_test >& tests = edit.made.deeds [ deed ].tests.when;
	int32_t which = static_cast < int32_t > ( rigging_number ( given, "test", static_cast < double > ( tests.count ( ) ) ) );

	if ( which < 0 || which > tests.count ( ) || edit.made.values.empty ( ) ) {

		out.message = stock::text ( edit.made.values.empty ( ) ? "the file has no values to test; deed_value_set adds one" : "the deed has no such test" );

		return false;

	}

	if ( which == tests.count ( ) ) {

		play::mind_test fresh;

		fresh.fact = edit.made.values [ 0 ].name;
		tests.push ( stock::move ( fresh ) );

	}

	play::mind_test& test = tests [ which ];

	if ( machining_given ( given, "check" ) && !play::minds_check_find ( given.get ( "check" ), test.check ) ) {

		out.message = stock::text ( "a test is above, below, at_least, at_most, equal, not_equal, set or unset" );

		return false;

	}

	if ( machining_given ( given, "fact" ) )
		test.fact = stock::text ( given.get ( "fact" ) );

	test.value = static_cast < float > ( rigging_number ( given, "value", static_cast < double > ( test.value ) ) );

	if ( !enacting_keep ( at, edit, "change test of deed", -1, 0, out ) )
		return false;

	out.value = stock::writer ( ).number ( which ).take ( );
	out.message = stock::writer ( ).add ( "deed " ).number ( deed ).add ( " now has test " ).number ( which ).take ( );

	return true;

}

bool workshop::enacting_test_remove ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;
	int32_t deed = 0;

	if ( !enacting_open ( given, edit, out.message ) || !enacting_which ( edit, given, deed, out ) )
		return false;

	stock::list < play::mind_test >& tests = edit.made.deeds [ deed ].tests.when;
	int32_t which = static_cast < int32_t > ( rigging_number ( given, "test", -1.0 ) );

	if ( which < 0 || which >= tests.count ( ) ) {

		out.message = stock::text ( "the deed has no such test" );

		return false;

	}

	tests.remove ( which );

	if ( !enacting_keep ( at, edit, "remove test from deed", -1, 0, out ) )
		return false;

	out.message = stock::text ( "removed the test" );

	return true;

}

bool workshop::enacting_read ( action_context&, const action_values& given, action_result& out ) {

	deed_edit edit;
	stock::writer lines;

	if ( !enacting_open ( given, edit, out.message ) )
		return false;

	for ( const play::mind_fact& one : edit.made.values )
		lines.add ( "value " ).add ( one.name ).letter ( ' ' ).real ( one.value ).letter ( '\n' );

	for ( int32_t i = 0; i < edit.made.deeds.count ( ); i++ ) {

		const play::deed& one = edit.made.deeds [ i ];

		lines.number ( i ).add ( " when " ).add ( play::deeds_start_name ( one.start ) ).add ( ", " ).add ( play::deeds_title ( one ) );

		for ( const play::mind_test& test : one.tests.when ) {

			lines.add ( ", if " ).add ( test.fact ).letter ( ' ' ).add ( play::minds_check_name ( test.check ) );

			if ( test.check != play::mind_check::SET && test.check != play::mind_check::UNSET )
				lines.letter ( ' ' ).real ( test.value );

		}

		lines.letter ( '\n' );

		for ( int32_t s = 0; s < one.steps.count ( ); s++ )
			lines.add ( "  " ).number ( s ).letter ( ' ' ).add ( play::deeds_step_title ( one.steps [ s ] ) ).letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( edit.made.deeds.count ( ) ).add ( edit.made.deeds.count ( ) == 1 ? " deed" : " deeds" ).take ( );

	return true;

}

bool workshop::enacting_show ( action_context& at, const action_values& given, action_result& out ) {

	deed_edit edit;

	if ( !at.enacting ) {

		out.message = stock::text ( "there is no Deeds view here" );

		return false;

	}

	if ( !enacting_open ( given, edit, out.message ) )
		return false;

	at.enacting->path = edit.path;
	at.enacting->deed = stock::clamp ( static_cast < int32_t > ( rigging_number ( given, "deed", 0.0 ) ), 0, stock::max ( edit.made.deeds.count ( ) - 1, 0 ) );
	at.enacting->step = ENACTING_WHOLE;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::DEEDS ) );

	out.message = stock::writer ( ).add ( "editing " ).add ( edit.path ).take ( );

	return true;

}