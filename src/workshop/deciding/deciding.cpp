#include "workshop/deciding/deciding.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::draft_kind workshop::deciding_draft = {
	.noun = "mind file",
	.maker = "mind_create",
	.component = "mind",
	.field = "mind.file",
	.size_most = MINDS_FILE_MOST
};

void workshop::deciding_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The mind file in the game's folder, such as guard.mind", .required = true };
	const argument_row step = { .name = "step", .kind = argument_kind::NUMBER, .tip = "The step, by its number in mind_read", .required = true };
	const argument_row name = { .name = "name", .tip = "What the step is called in the Mind view" };
	const argument_row word = { .name = "word", .tip = "The act's name for act, the fact for set, the file for mind, the kind of place for take, goal or about for go, and self, about or goal for find" };
	const argument_row value = { .name = "value", .kind = argument_kind::NUMBER, .tip = "What a set step sets the fact to" };
	const argument_row seconds = { .name = "seconds", .kind = argument_kind::NUMBER, .tip = "How long a wait step waits" };
	const argument_row spread = { .name = "spread", .kind = argument_kind::NUMBER, .tip = "Up to this many seconds more, picked at random" };
	const argument_row limit = { .name = "limit", .kind = argument_kind::NUMBER, .tip = "The step fails when it takes this many seconds; 0 lets it take as long as it wants" };
	const argument_row rest = { .name = "rest", .kind = argument_kind::NUMBER, .tip = "Seconds before the step can be taken again" };
	const argument_row repeat = { .name = "repeat", .kind = argument_kind::NUMBER, .tip = "How many times it is done, or -1 for ever" };
	const argument_row ends = { .name = "ends", .tip = "How its end counts: as_is, opposite, done or failed" };
	const argument_row score = { .name = "score", .tip = "The fact a best step scores it by; empty scores 0" };
	const argument_row from = { .name = "from", .kind = argument_kind::NUMBER, .tip = "The fact's value that scores 0" };
	const argument_row to = { .name = "to", .kind = argument_kind::NUMBER, .tip = "The fact's value that scores 1" };
	const argument_row keep = { .name = "keep", .kind = argument_kind::NUMBER, .tip = "How much better another step has to be before a best step leaves this one" };
	const argument_row chance = { .name = "chance", .kind = argument_kind::NUMBER, .tip = "How often an any step picks it, against the others" };
	const action_row rows [ ] = {
		{
			.name = "mind_create",
			.title = "Create mind",
			.description = "Writes a mind file to start from and gives an entity a mind that uses it. Giving it to the entity is one step; the file stays.",
			.menu = "Component/Character/Mind",
			.keywords = "ai behavior tree decide brain enemy character npc utility",
			.needs = editing,
			.run = deciding_create,
			.arguments = {
				path,
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity that thinks, as @id", .required = true }
			}
		},
		{
			.name = "mind_step_add",
			.title = "Add step to mind",
			.description = "Adds a step to a mind file. first, each, together, best, any and plan hold other steps; act, go, find, take, leave, wait, set and mind do something. It is one step to undo and gives the new step's number.",
			.keywords = "ai behavior tree node task sequence selector",
			.needs = editing,
			.run = deciding_step_add,
			.arguments = {
				path,
				{ .name = "under", .kind = argument_kind::NUMBER, .tip = "The step it goes under; a step that holds none gets it as its next neighbor", .fallback = "0" },
				{ .name = "at", .kind = argument_kind::NUMBER, .tip = "Its place there, from 0; last when left out" },
				{ .name = "kind", .tip = "first, each, together, best, any, plan, act, go, find, take, leave, wait, set or mind", .required = true },
				word, name, value, seconds
			}
		},
		{
			.name = "mind_step_set",
			.title = "Change step of mind",
			.description = "Changes a step of a mind file. What is left out stays. It is one step to undo.",
			.keywords = "ai behavior tree node",
			.needs = editing,
			.run = deciding_step_set,
			.arguments = {
				path, step,
				{ .name = "kind", .tip = "Another kind: first, each, together, best, any, plan, act, go, find, take, leave, wait, set or mind" },
				word, name, value, seconds, spread, limit, rest, repeat, ends
			}
		},
		{
			.name = "mind_step_weigh",
			.title = "Change what step of mind is picked by",
			.description = "Changes how a best or an any step weighs a step of a mind file against the others. What is left out stays. It is one step to undo.",
			.keywords = "ai utility score chance random",
			.needs = editing,
			.run = deciding_step_set,
			.arguments = {
				path, step, score, from, to,
				{ .name = "curve", .tip = "How the score grows between the two: straight, smooth, early or late" },
				{ .name = "also", .tip = "More scores it is multiplied by, as fact from to curve with a comma between them, such as fear 1 0, ammo 0 30 early" },
				keep, chance
			}
		},
		{
			.name = "mind_step_plan",
			.title = "Change what step of mind gives and wants",
			.description = "Changes what a plan step wants and what the steps under one give and cost. A plan step looks for the cheapest row of steps that makes what it wants true. What is left out stays. It is one step to undo.",
			.keywords = "ai goal planner goap effect cost",
			.needs = editing,
			.run = deciding_step_set,
			.arguments = {
				path, step,
				{ .name = "kind", .tip = "Another kind, as in mind_step_set" },
				{ .name = "want", .tip = "What a plan step wants, as tests with a comma between them, such as fed, ammo >= 5, !seen" },
				{ .name = "gives", .tip = "What is true once the step is done, such as armed = 1, ammo += 10" },
				{ .name = "cost", .kind = argument_kind::NUMBER, .tip = "How dear the step is to a plan" }
			}
		},
		{
			.name = "mind_step_find",
			.title = "Change what places step of mind looks for",
			.description = "Changes how a find step scores the places around it, and how far take looks. The place with the most points becomes the mind's goal. What is left out stays. It is one step to undo.",
			.keywords = "ai cover position query environment flee hide",
			.needs = editing,
			.run = deciding_step_set,
			.arguments = {
				path, step,
				{ .name = "least", .kind = argument_kind::NUMBER, .tip = "The nearest places it looks at, in meters" },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "The farthest places it looks at, in meters" },
				{ .name = "near_self", .kind = argument_kind::NUMBER, .tip = "Points for being near itself; below 0 for being far" },
				{ .name = "near_about", .kind = argument_kind::NUMBER, .tip = "Points for being near what it thinks about; below 0 for being far" },
				{ .name = "hidden", .kind = argument_kind::NUMBER, .tip = "Points for being out of sight of what it thinks about; below 0 for being in sight" },
				{ .name = "apart", .kind = argument_kind::NUMBER, .tip = "Points for keeping away from other minds" }
			}
		},
		{
			.name = "mind_step_move",
			.title = "Move step of mind",
			.description = "Moves a step of a mind file, with the steps it holds, under another one. It is one step to undo.",
			.keywords = "ai behavior tree node order",
			.needs = editing,
			.run = deciding_step_move,
			.arguments = {
				path, step,
				{ .name = "under", .kind = argument_kind::NUMBER, .tip = "The step it goes under", .required = true },
				{ .name = "at", .kind = argument_kind::NUMBER, .tip = "Its place there, from 0; last when left out" }
			}
		},
		{
			.name = "mind_step_remove",
			.title = "Remove step from mind",
			.description = "Takes a step out of a mind file, with the steps it holds. It is one step to undo.",
			.keywords = "ai behavior tree node delete",
			.needs = editing,
			.run = deciding_step_remove,
			.arguments = { path, step }
		},
		{
			.name = "mind_fact_set",
			.title = "Add or change fact of mind",
			.description = "Gives a mind file a fact, or changes the value one starts at. The engine keeps the facts about and distance. It is one step to undo.",
			.keywords = "ai blackboard variable key",
			.needs = editing,
			.run = deciding_fact_set,
			.arguments = {
				path,
				{ .name = "name", .tip = "The fact's name", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "The value it starts at", .fallback = "0" }
			}
		},
		{
			.name = "mind_fact_remove",
			.title = "Remove fact from mind",
			.description = "Takes a fact out of a mind file. It is refused while a step uses the fact. It is one step to undo.",
			.keywords = "ai blackboard variable delete",
			.needs = editing,
			.run = deciding_fact_remove,
			.arguments = { path, { .name = "name", .tip = "The fact's name", .required = true } }
		},
		{
			.name = "mind_test_set",
			.title = "Add or change test of step",
			.description = "Gives a step of a mind file a test, or changes one. A step is taken only while all its tests hold. It is one step to undo.",
			.keywords = "ai condition decorator when",
			.needs = editing,
			.run = deciding_test_set,
			.arguments = {
				path, step,
				{ .name = "test", .kind = argument_kind::NUMBER, .tip = "The test to change, from 0; a new one when left out" },
				{ .name = "fact", .tip = "The fact it looks at" },
				{ .name = "check", .tip = "above, below, at_least, at_most, equal, not_equal, set or unset" },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "What the fact is compared with" }
			}
		},
		{
			.name = "mind_test_remove",
			.title = "Remove test from step",
			.description = "Takes a test off a step of a mind file. It is one step to undo.",
			.keywords = "ai condition decorator delete",
			.needs = editing,
			.run = deciding_test_remove,
			.arguments = { path, step, { .name = "test", .kind = argument_kind::NUMBER, .tip = "The test, from 0", .required = true } }
		},
		{
			.name = "mind_read",
			.title = "Read mind",
			.description = "Lists the facts and the steps of a mind file, one per line, each step with its number and moved in under the one that holds it.",
			.keywords = "ai behavior tree list outline",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = deciding_read,
			.arguments = { path }
		},
		{
			.name = "mind_edit",
			.title = "Edit mind",
			.description = "Shows a mind file in the Mind view, with one of its steps selected.",
			.keywords = "ai behavior tree open view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = deciding_show,
			.arguments = { path, { .name = "step", .kind = argument_kind::NUMBER, .tip = "The step to select", .fallback = "0" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::deciding_open ( const char* path, mind_edit& out, stock::text& why ) {

	out = mind_edit ( );
	out.path = stock::text ( path );

	return drafting_load ( deciding_draft, path, out.before, why ) && play::minds_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::deciding_keep ( action_context& at, mind_edit& edit, const char* title, action_result& out ) {

	stock::text after;

	play::minds_settle ( edit.made );

	if ( !play::minds_fine ( edit.made, out.message ) )
		return false;

	play::minds_write ( edit.made, after );

	return drafting_store ( at, edit.path, edit.before, after, title, out );

}

bool workshop::deciding_step ( const mind_edit& edit, const action_values& given, const char* name, int32_t& step, action_result& out ) {

	double wanted = rigging_number ( given, name, 0.0 );

	step = wanted >= 0.0 && wanted < static_cast < double > ( edit.made.nodes.count ( ) ) ? static_cast < int32_t > ( wanted ) : MINDS_NONE;

	if ( step >= 0 )
		return true;

	out.message = stock::writer ( ).add ( edit.path ).add ( " has steps 0 to " ).number ( edit.made.nodes.count ( ) - 1 ).add ( "; mind_read lists them" ).take ( );

	return false;

}

int32_t workshop::deciding_place ( const play::mind_tree& of, int32_t under, int32_t at ) {

	int32_t place = under + 1;

	for ( int32_t i = 0; place < of.nodes [ under ].end && ( at < 0 || i < at ); i++ )
		place = of.nodes [ place ].end;

	return place;

}

bool workshop::deciding_fill ( const action_values& given, play::mind_node& into, action_result& out ) {

	const char* names [ 16 ] = { "value", "seconds", "spread", "limit", "rest", "from", "to", "keep", "chance", "cost", "least", "most", "near_self", "near_about", "hidden", "apart" };
	float* values [ 16 ] = { &into.value, &into.seconds, &into.spread, &into.limit, &into.rest, &into.from, &into.to, &into.keep, &into.chance, &into.cost, &into.least, &into.most, &into.near_self, &into.near_about, &into.hidden, &into.apart };

	if ( machining_given ( given, "kind" ) && !play::minds_kind_find ( given.get ( "kind" ), into.kind ) ) {

		out.message = stock::writer ( ).add ( "there is no kind of step called " ).add ( given.get ( "kind" ) ).add ( "; a step is first, each, together, best, any, plan, act, go, find, take, leave, wait, set or mind" ).take ( );

		return false;

	}

	if ( machining_given ( given, "kind" ) && !given.has ( "word" ) && ( into.kind == play::mind_kind::GO || play::minds_engine ( into.kind ) ) )
		into.word = stock::text ( );

	if ( machining_given ( given, "ends" ) && !play::minds_ends_find ( given.get ( "ends" ), into.ends ) ) {

		out.message = stock::text ( "a step ends as_is, opposite, done or failed" );

		return false;

	}

	if ( machining_given ( given, "curve" ) && !play::minds_curve_find ( given.get ( "curve" ), into.curve ) ) {

		out.message = stock::text ( "a curve is straight, smooth, early or late" );

		return false;

	}

	bool wants = !given.has ( "want" ) || play::minds_hear_tests ( stock::text ( given.get ( "want" ) ), into.want );
	bool gives = !given.has ( "gives" ) || play::minds_hear_gives ( stock::text ( given.get ( "gives" ) ), into.gives );
	bool also = !given.has ( "also" ) || play::minds_hear_scores ( stock::text ( given.get ( "also" ) ), into.also );

	if ( !wants || !gives || !also ) {

		out.message = stock::text ( !wants ? "write what it wants like: fed, ammo >= 5, !seen" : !gives ? "write what it gives like: armed = 1, ammo += 10" : "write more scores like: fear 1 0, ammo 0 30 early" );

		return false;

	}

	for ( int32_t v = 0; v < 16; v++ )
		*values [ v ] = static_cast < float > ( rigging_number ( given, names [ v ], static_cast < double > ( *values [ v ] ) ) );

	into.repeat = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "repeat", static_cast < double > ( into.repeat ) ), -1.0, 60000.0 ) );

	if ( given.has ( "name" ) )
		into.name = stock::text ( given.get ( "name" ) );

	if ( given.has ( "word" ) )
		into.word = stock::text ( given.get ( "word" ) );

	if ( given.has ( "score" ) )
		into.score = stock::text ( given.get ( "score" ) );

	if ( into.score.empty ( ) && ( machining_given ( given, "from" ) || machining_given ( given, "to" ) || machining_given ( given, "curve" ) || machining_given ( given, "also" ) ) ) {

		out.message = stock::text ( "give it a fact to be scored by first, as score" );

		return false;

	}

	return true;

}

bool workshop::deciding_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	play::mind_tree made;
	play::mind_node top;
	play::mind_node wait;
	stock::text written;

	if ( !drafting_free ( deciding_draft, path, out ) )
		return false;

	if ( !one.valid ( ) || !stock::text ( path ).ends ( MINDS_EXTENSION ) ) {

		out.message = stock::text ( one.valid ( ) ? "a mind file ends in .mind" : "there is no entity with that id in the document" );

		return false;

	}

	top.kind = play::mind_kind::FIRST;
	wait.kind = play::mind_kind::WAIT;
	wait.depth = 1;
	made.nodes.push ( stock::move ( top ) );
	made.nodes.push ( stock::move ( wait ) );
	play::minds_settle ( made );
	play::minds_write ( made, written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	if ( !drafting_give ( at, deciding_draft, path, id, world::world_has ( *at.doc->in, one, at.doc->in->types.mind ), out ) )
		return false;

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "wrote " ).add ( path ).add ( "; mind_edit shows it" ).take ( );

	return true;

}

bool workshop::deciding_step_add ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	play::mind_tree fresh;
	play::mind_node made;
	int32_t under = 0;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "under", under, out ) || !deciding_fill ( given, made, out ) )
		return false;

	int32_t place = 0;

	if ( play::minds_holds ( edit.made.nodes [ under ].kind ) ) {

		place = deciding_place ( edit.made, under, static_cast < int32_t > ( rigging_number ( given, "at", -1.0 ) ) );

	} else if ( under > 0 ) {

		place = edit.made.nodes [ under ].end;
		under = edit.made.nodes [ under ].parent;

	} else {

		out.message = stock::text ( "the first step holds no others; change its kind to first or each" );

		return false;

	}

	if ( made.kind == play::mind_kind::ACT && made.word.empty ( ) )
		made.word = stock::text ( "act" );

	if ( made.kind == play::mind_kind::PLAN && !edit.made.facts.empty ( ) )
		made.want.push ( { edit.made.facts [ 0 ].name } );

	if ( made.kind == play::mind_kind::SET && made.word.empty ( ) && !edit.made.facts.empty ( ) )
		made.word = edit.made.facts [ 0 ].name;

	fresh.nodes.push ( stock::move ( made ) );
	play::minds_settle ( fresh );
	play::minds_put ( edit.made, place, fresh, 0, edit.made.nodes [ under ].depth + 1 );

	if ( !deciding_keep ( at, edit, "add step to mind", out ) )
		return false;

	if ( at.deciding && at.deciding->path == edit.path )
		at.deciding->step = place;

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( "added step " ).number ( place ).add ( ", " ).add ( play::minds_title ( edit.made, place ) ).take ( );

	return true;

}

bool workshop::deciding_step_set ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	int32_t step = 0;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "step", step, out ) || !deciding_fill ( given, edit.made.nodes [ step ], out ) || !deciding_keep ( at, edit, "change step of mind", out ) )
		return false;

	out.message = stock::writer ( ).add ( "changed step " ).number ( step ).add ( ", " ).add ( play::minds_title ( edit.made, step ) ).take ( );

	return true;

}

bool workshop::deciding_step_move ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	int32_t step = 0;
	int32_t under = 0;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "step", step, out ) || !deciding_step ( edit, given, "under", under, out ) )
		return false;

	int32_t end = edit.made.nodes [ step ].end;

	if ( step == 0 || ( under >= step && under < end ) || !play::minds_holds ( edit.made.nodes [ under ].kind ) ) {

		out.message = stock::text ( step == 0 ? "the first step stays where it is" : under >= step && under < end ? "a step cannot go under itself" : "that step holds no others" );

		return false;

	}

	play::mind_tree moved = edit.made;

	for ( int32_t i = step; i < end; i++ )
		edit.made.nodes.remove ( step );

	play::minds_settle ( edit.made );
	under -= under >= end ? end - step : 0;

	int32_t place = deciding_place ( edit.made, under, static_cast < int32_t > ( rigging_number ( given, "at", -1.0 ) ) );

	play::minds_put ( edit.made, place, moved, step, edit.made.nodes [ under ].depth + 1 );

	if ( !deciding_keep ( at, edit, "move step of mind", out ) )
		return false;

	if ( at.deciding && at.deciding->path == edit.path )
		at.deciding->step = place;

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( "it is now step " ).number ( place ).take ( );

	return true;

}

bool workshop::deciding_step_remove ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	int32_t step = 0;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "step", step, out ) )
		return false;

	if ( step == 0 ) {

		out.message = stock::text ( "the first step holds all the others and stays" );

		return false;

	}

	int32_t count = edit.made.nodes [ step ].end - step;
	int32_t above = edit.made.nodes [ step ].parent;

	for ( int32_t i = 0; i < count; i++ )
		edit.made.nodes.remove ( step );

	if ( !deciding_keep ( at, edit, "remove step from mind", out ) )
		return false;

	if ( at.deciding && at.deciding->path == edit.path )
		at.deciding->step = above;

	out.message = stock::writer ( ).add ( "removed " ).number ( count ).add ( count == 1 ? " step" : " steps" ).take ( );

	return true;

}

bool workshop::deciding_fact_set ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	stock::text name ( given.get ( "name" ) );
	float value = static_cast < float > ( rigging_number ( given, "value", 0.0 ) );
	bool known = false;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) )
		return false;

	for ( play::mind_fact& one : edit.made.facts ) {

		if ( !( one.name == name ) )
			continue;

		one.value = value;
		known = true;

	}

	if ( !known )
		edit.made.facts.push ( { name, value } );

	if ( !deciding_keep ( at, edit, known ? "change fact of mind" : "add fact to mind", out ) )
		return false;

	out.message = stock::writer ( ).add ( name ).add ( " starts at " ).real ( value ).take ( );

	return true;

}

bool workshop::deciding_fact_remove ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	stock::text name ( given.get ( "name" ) );
	bool known = false;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) )
		return false;

	for ( int32_t i = edit.made.facts.count ( ) - 1; i >= 0; i-- ) {

		if ( !( edit.made.facts [ i ].name == name ) )
			continue;

		edit.made.facts.remove ( i );
		known = true;

	}

	if ( !known ) {

		out.message = stock::writer ( ).add ( edit.path ).add ( " has no fact called " ).add ( name ).take ( );

		return false;

	}

	if ( !deciding_keep ( at, edit, "remove fact from mind", out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed " ).add ( name ).take ( );

	return true;

}

bool workshop::deciding_test_set ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	int32_t step = 0;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "step", step, out ) )
		return false;

	stock::list < play::mind_test >& tests = edit.made.nodes [ step ].when;
	int32_t which = static_cast < int32_t > ( rigging_number ( given, "test", static_cast < double > ( tests.count ( ) ) ) );

	if ( which < 0 || which > tests.count ( ) || edit.made.facts.empty ( ) ) {

		out.message = stock::text ( edit.made.facts.empty ( ) ? "the mind has no facts to test; mind_fact_set adds one" : "the step has no such test" );

		return false;

	}

	if ( which == tests.count ( ) ) {

		play::mind_test fresh;

		fresh.fact = edit.made.facts [ 0 ].name;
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

	if ( !deciding_keep ( at, edit, "change test of step", out ) )
		return false;

	out.value = stock::writer ( ).number ( which ).take ( );
	out.message = stock::writer ( ).add ( "step " ).number ( step ).add ( " now has test " ).number ( which ).take ( );

	return true;

}

bool workshop::deciding_test_remove ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	int32_t step = 0;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "step", step, out ) )
		return false;

	int32_t which = static_cast < int32_t > ( rigging_number ( given, "test", -1.0 ) );

	if ( which < 0 || which >= edit.made.nodes [ step ].when.count ( ) ) {

		out.message = stock::text ( "the step has no such test" );

		return false;

	}

	edit.made.nodes [ step ].when.remove ( which );

	if ( !deciding_keep ( at, edit, "remove test from step", out ) )
		return false;

	out.message = stock::text ( "removed the test" );

	return true;

}

bool workshop::deciding_read ( action_context&, const action_values& given, action_result& out ) {

	mind_edit edit;
	stock::writer lines;

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) )
		return false;

	for ( const play::mind_fact& one : edit.made.facts )
		lines.add ( "fact " ).add ( one.name ).letter ( ' ' ).real ( one.value ).letter ( '\n' );

	for ( int32_t i = 0; i < edit.made.nodes.count ( ); i++ ) {

		const play::mind_node& one = edit.made.nodes [ i ];

		for ( int32_t d = 0; d < one.depth; d++ )
			lines.add ( "  " );

		lines.number ( i ).letter ( ' ' ).add ( play::minds_kind_name ( one.kind ) ).add ( ", " ).add ( play::minds_title ( edit.made, i ) );

		for ( const play::mind_test& test : one.when ) {

			lines.add ( ", when " ).add ( test.fact ).letter ( ' ' ).add ( play::minds_check_name ( test.check ) );

			if ( test.check != play::mind_check::SET && test.check != play::mind_check::UNSET )
				lines.letter ( ' ' ).real ( test.value );

		}

		stock::text said;

		play::minds_say_tests ( one.want, said );
		lines.add ( said.empty ( ) ? "" : ", wants " ).add ( said );
		play::minds_say_gives ( one.gives, said );
		lines.add ( said.empty ( ) ? "" : ", gives " ).add ( said );
		play::minds_say_scores ( one.also, said );
		lines.add ( said.empty ( ) ? "" : ", times " ).add ( said );
		lines.letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( edit.made.nodes.count ( ) ).add ( edit.made.nodes.count ( ) == 1 ? " step" : " steps" ).take ( );

	return true;

}

bool workshop::deciding_show ( action_context& at, const action_values& given, action_result& out ) {

	mind_edit edit;
	int32_t step = 0;

	if ( !at.deciding ) {

		out.message = stock::text ( "there is no Mind view here" );

		return false;

	}

	if ( !deciding_open ( given.get ( "path" ), edit, out.message ) || !deciding_step ( edit, given, "step", step, out ) )
		return false;

	at.deciding->path = edit.path;
	at.deciding->step = step;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::MIND ) );

	out.message = stock::writer ( ).add ( "editing " ).add ( edit.path ).take ( );

	return true;

}