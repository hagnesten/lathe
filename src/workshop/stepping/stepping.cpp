#include "workshop/stepping/stepping.h"
#include "workshop/chopping/chopping.h"
#include "workshop/machining/machining.h"
#include "workshop/playing/playing.h"
#include "workshop/rigging/rigging.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

void workshop::stepping_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The cloth or soft body entity, as @id", .required = true };
	const argument_row index = { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which step, from 0", .required = true, .least = 0.0, .most = 63.0 };
	const argument_row from = { .name = "from", .tip = "Three numbers from 0 to 1: where the part begins across, up and along the model's box" };
	const argument_row to = { .name = "to", .tip = "Three numbers from 0 to 1: where the part ends across, up and along the model's box" };
	const argument_row facing = { .name = "facing", .tip = "Three numbers: only what faces this way, within 45 degrees; 0 0 0 for all of it" };
	const argument_row amount = { .name = "amount", .kind = argument_kind::NUMBER, .tip = "How many times as firm, hard to bend, heavy or strong; how many times finer divides", .least = 0.001, .most = 1000.0 };
	const argument_row fade = { .name = "fade", .kind = argument_kind::NUMBER, .tip = "How far beyond the part its effect fades out, in shares of the box", .least = 0.0, .most = 1.0 };
	const argument_row rim = { .name = "rim", .kind = argument_kind::TRUTH, .tip = "Only the open edges of a cloth" };
	const action_row rows [ ] = {
		{
			.name = "soft_steps_show",
			.title = "Show Soft Steps",
			.description = "Opens the Soft Steps view, where parts of a cloth or a soft body are held, made firmer, heavier or weaker, or cut away.",
			.menu = "Window/Soft Steps",
			.keywords = "cloth soft body paint weight pin attach stiffness tear seam hole subdivide",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stepping_show,
			.arguments = { { .name = "index", .kind = argument_kind::WHOLE, .tip = "The step to pick, from 0", .least = 0.0, .most = 63.0 } }
		},
		{
			.name = "soft_step_add",
			.title = "Add soft step",
			.description = "Does something to a part of a cloth or a soft body: holds it at its entity or lets it go, makes it firmer, harder to bend, heavier or stronger, cuts it out, or divides a model finer. The part is given in shares of the model's box, so the step runs again when the model changes.",
			.keywords = "cloth soft body pin attach stiffness weight tear seam hole subdivide",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stepping_add,
			.arguments = { id, { .name = "way", .kind = argument_kind::CHOICE, .tip = "What to do", .required = true, .choices = "hold free firm bend weigh strong cut finer" }, from, to, facing, amount, fade, rim }
		},
		{
			.name = "soft_step_change",
			.title = "Change soft step",
			.description = "Changes one step of a cloth or a soft body.",
			.keywords = "cloth soft body edit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stepping_change,
			.arguments = { id, index, from, to, facing, amount, fade, rim }
		},
		{
			.name = "soft_step_move",
			.title = "Move soft step",
			.description = "Puts a step before or after others. A later hold or free wins over an earlier one.",
			.keywords = "cloth soft body order",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stepping_move,
			.arguments = { id, index, { .name = "place", .kind = argument_kind::WHOLE, .tip = "Its new place, from 0", .required = true, .least = 0.0, .most = 63.0 } }
		},
		{
			.name = "soft_step_remove",
			.title = "Remove soft step",
			.description = "Takes one step of a cloth or a soft body away again.",
			.keywords = "cloth soft body delete",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stepping_remove,
			.arguments = { id, index }
		},
		{
			.name = "soft_steps_clear",
			.title = "Remove all soft steps",
			.description = "Takes every step of a cloth or a soft body away, so all of it is alike again.",
			.keywords = "cloth soft body reset",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stepping_clear,
			.arguments = { id }
		},
		{
			.name = "soft_steps_read",
			.title = "Read soft steps",
			.description = "Gives the steps of a cloth or a soft body as JSON, how many points each of them reaches, and the points, held points, faces and kilograms they leave.",
			.keywords = "cloth soft body json",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = stepping_read,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::stepping_look_up ( const world::world& in, world::entity one, stepping_edit& out ) {

	out.cloth = one.valid ( ) && world::world_has ( in, one, in.types.cloth_3d );

	if ( !out.cloth && !( one.valid ( ) && world::world_has ( in, one, in.types.soft_body_3d ) ) )
		return false;

	play::draping_look_up ( in, one, out.what );

	return true;

}

bool workshop::stepping_make ( stepping_edit& edit, stock::text& why ) {

	edit.what.want.steps = physics::tailoring_write ( edit.steps );

	if ( play::forming_find_cloth ( edit.what.model, edit.what.want, edit.made ) )
		return true;

	why = edit.made.problem;

	return false;

}

bool workshop::stepping_open ( action_context& at, const action_values& given, stepping_edit& out, action_result& result ) {

	out.id = actions_id ( given.get ( "id" ) );

	world::entity one = journal_entity ( *at.doc, out.id );

	if ( !stepping_look_up ( *at.doc->in, one, out ) ) {

		result.message = stock::text ( one.valid ( ) ? "the entity is no cloth or soft body; cloth_add and soft_add make one" : "there is no entity with that id in the document" );

		return false;

	}

	return physics::tailoring_read ( out.what.want.steps.get ( ), out.steps, result.message );

}

bool workshop::stepping_store ( action_context& at, stepping_edit& edit, action_result& out ) {

	if ( !stepping_make ( edit, out.message ) )
		return false;

	if ( !journal_set ( *at.doc, edit.id, edit.cloth ? "cloth_3d.steps" : "soft_body_3d.steps", stock::writer ( ).letter ( '"' ).add ( edit.what.want.steps ).letter ( '"' ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	return true;

}

bool workshop::stepping_given ( const action_values& given, physics::tailor_step& into, action_result& out ) {

	into.amount = static_cast < float > ( rigging_number ( given, "amount", into.amount ) );
	into.fade = static_cast < float > ( rigging_number ( given, "fade", into.fade ) );

	if ( machining_given ( given, "rim" ) )
		into.rim = stock::equal ( given.get ( "rim" ), "true" );

	return chopping_vector ( given, "from", into.from, out ) && chopping_vector ( given, "to", into.to, out ) && chopping_vector ( given, "facing", into.facing, out ) && physics::tailoring_fits ( into, out.message );

}

bool workshop::stepping_index ( const stepping_edit& edit, const action_values& given, int32_t& index, action_result& out ) {

	index = static_cast < int32_t > ( playing_whole ( given.get ( "index" ) ) );

	if ( index >= 0 && index < edit.steps.count ( ) )
		return true;

	out.message = edit.steps.empty ( ) ? stock::text ( "it has no steps" ) : stock::writer ( ).add ( "it has steps 0 to " ).number ( edit.steps.count ( ) - 1 ).take ( );

	return false;

}

int32_t workshop::stepping_reached ( const stepping_edit& edit, const physics::tailor_step& step ) {

	const physics::soft_form& form = *edit.made.form.get ( );
	physics::tailor_base base;
	int32_t count = 0;

	physics::tailoring_measure ( form, base );

	for ( int32_t i = 0; i < form.rest.count ( ); i++ )
		count += physics::tailoring_reach ( step, base, form, i ) > 0.0f ? 1 : 0;

	return count;

}

float workshop::stepping_mass ( const stepping_edit& edit ) {

	float mass = 0.0f;

	for ( float light : edit.made.form.get ( )->light )
		mass += light > 0.0f ? 1.0f / light : 0.0f;

	return mass;

}

bool workshop::stepping_add ( action_context& at, const action_values& given, action_result& out ) {

	stepping_edit edit;
	physics::tailor_step step;

	if ( !stepping_open ( at, given, edit, out ) )
		return false;

	for ( int32_t i = 0; i < TAILORING_WAYS; i++ )
		if ( stock::equal ( given.get ( "way" ), physics::tailoring_ways [ i ] ) )
			step.way = static_cast < physics::tailor_way > ( i );

	if ( !stepping_given ( given, step, out ) || !stepping_make ( edit, out.message ) )
		return false;

	int32_t reached = stepping_reached ( edit, step );

	if ( reached == 0 ) {

		out.message = stock::text ( "the step reaches none of its points" );

		return false;

	}

	if ( edit.steps.count ( ) == TAILORING_STEPS_MOST ) {

		out.message = stock::text ( "there are 64 steps already" );

		return false;

	}

	edit.steps.push ( step );

	if ( !stepping_store ( at, edit, out ) )
		return false;

	out.value = stock::writer ( ).number ( edit.steps.count ( ) - 1 ).take ( );
	out.message = stock::writer ( ).add ( "reaches " ).number ( reached ).add ( reached == 1 ? " point" : " points" ).take ( );

	return true;

}

bool workshop::stepping_change ( action_context& at, const action_values& given, action_result& out ) {

	stepping_edit edit;
	int32_t index = 0;

	return stepping_open ( at, given, edit, out ) && stepping_index ( edit, given, index, out ) && stepping_given ( given, edit.steps [ index ], out ) && stepping_store ( at, edit, out );

}

bool workshop::stepping_move ( action_context& at, const action_values& given, action_result& out ) {

	stepping_edit edit;
	int32_t index = 0;
	int32_t place = static_cast < int32_t > ( playing_whole ( given.get ( "place" ) ) );

	if ( !stepping_open ( at, given, edit, out ) || !stepping_index ( edit, given, index, out ) )
		return false;

	if ( place < 0 || place >= edit.steps.count ( ) || place == index ) {

		out.message = stock::text ( place == index ? "the step is there already" : "there is no such place" );

		return false;

	}

	for ( int32_t i = index; i != place; i += place > index ? 1 : -1 )
		stock::swap ( edit.steps [ i ], edit.steps [ place > index ? i + 1 : i - 1 ] );

	return stepping_store ( at, edit, out );

}

bool workshop::stepping_remove ( action_context& at, const action_values& given, action_result& out ) {

	stepping_edit edit;
	int32_t index = 0;

	if ( !stepping_open ( at, given, edit, out ) || !stepping_index ( edit, given, index, out ) )
		return false;

	edit.steps.remove ( index );

	return stepping_store ( at, edit, out );

}

bool workshop::stepping_clear ( action_context& at, const action_values& given, action_result& out ) {

	stepping_edit edit;

	if ( !stepping_open ( at, given, edit, out ) && !stepping_look_up ( *at.doc->in, journal_entity ( *at.doc, edit.id ), edit ) )
		return false;

	edit.steps.clear ( );
	out.message = stock::text ( );

	return stepping_store ( at, edit, out );

}

bool workshop::stepping_read ( action_context& at, const action_values& given, action_result& out ) {

	stepping_edit edit;
	stock::json_writer to;
	int32_t held = 0;

	if ( !stepping_open ( at, given, edit, out ) || !stepping_make ( edit, out.message ) )
		return false;

	const physics::soft_form& form = *edit.made.form.get ( );

	for ( int32_t i = 0; i < form.rest.count ( ); i++ )
		held += play::draping_held ( edit.what, edit.made, i ) ? 1 : 0;

	stock::json_begin_object ( to );
	stock::json_key ( to, "steps" );
	stock::json_begin_list ( to );

	for ( const physics::tailor_step& step : edit.steps ) {

		stock::writer line;

		physics::tailoring_write_step ( step, line );
		stock::json_begin_object ( to );
		stock::json_key ( to, "step" );
		stock::json_write_text ( to, line.get ( ) );
		stock::json_key ( to, "reaches" );
		stock::json_write_integer ( to, stepping_reached ( edit, step ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "points" );
	stock::json_write_integer ( to, form.rest.count ( ) );
	stock::json_key ( to, "held" );
	stock::json_write_integer ( to, held );
	stock::json_key ( to, "faces" );
	stock::json_write_integer ( to, form.faces.count ( ) );
	stock::json_key ( to, "mass" );
	stock::json_write_number ( to, stepping_mass ( edit ) );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = stock::writer ( ).number ( edit.steps.count ( ) ).add ( edit.steps.count ( ) == 1 ? " step" : " steps" ).take ( );

	return true;

}

bool workshop::stepping_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.stepping || !at.layout ) {

		out.message = stock::text ( "the Soft Steps view is part of the editor" );

		return false;

	}

	if ( machining_given ( given, "index" ) )
		at.stepping->step = static_cast < int32_t > ( playing_whole ( given.get ( "index" ) ) );

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::STEPS ) );
	out.message = stock::text ( "shown in the Soft Steps view" );

	return true;

}