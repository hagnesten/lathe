#include "workshop/faces/faces.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::faces_register ( action_registry& registry ) {

	const char* channels = "weight turn_x turn_y turn_z move_x move_y move_z";
	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character that plays the performance, as @id", .required = true };
	const argument_row path = { .name = "path", .tip = "The model it borrows the performance from, as body_read lists it", .required = true };
	const argument_row to = { .name = "to", .tip = "The morph target or joint of the character that moves", .required = true };
	const argument_row channel = { .name = "channel", .kind = argument_kind::CHOICE, .tip = "weight for a morph target; for a joint, how it turns or moves in the model's own space", .fallback = "weight", .choices = channels };
	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;

	const action_row rows [ ] = {
		{
			.name = "face_map_set",
			.title = "Set face control",
			.description = "Drives one control of a character's face, a morph target or a joint, by one of the model it borrows clips from. The value read, held between low and high, sets least to most; several sources add up. Kept in the .body file beside the model; it is one step.",
			.keywords = "face facial performance map table morph blend shape jaw eye brow retarget",
			.needs = editing,
			.run = faces_set,
			.arguments = {
				id,
				path,
				to,
				channel,
				{ .name = "from", .tip = "The morph target or joint it reads", .required = true },
				{ .name = "from_channel", .kind = argument_kind::CHOICE, .tip = "weight for a morph target; for a joint, how it turns or moves in the model's own space", .fallback = "weight", .choices = channels },
				{ .name = "low", .kind = argument_kind::NUMBER, .tip = "The value read that sets least; a weight, degrees or meters. Kept when left out" },
				{ .name = "high", .kind = argument_kind::NUMBER, .tip = "The value read that sets most; it can be below low. Kept when left out" },
				{ .name = "least", .kind = argument_kind::NUMBER, .tip = "What low sets; a weight, degrees or meters. Kept when left out" },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "What high sets. Kept when left out" }
			}
		},
		{
			.name = "face_map_remove",
			.title = "Remove face control",
			.description = "Takes a control out of a character's face table, or only one of the sources that drive it. It is one step.",
			.keywords = "face facial map table remove source control",
			.needs = editing,
			.run = faces_remove,
			.arguments = {
				id,
				path,
				to,
				channel,
				{ .name = "from", .tip = "The source to take out; all of them when left out" },
				{ .name = "from_channel", .kind = argument_kind::CHOICE, .tip = "The channel of that source", .fallback = "weight", .choices = channels }
			}
		},
		{
			.name = "face_map_reset",
			.title = "Pair face by names",
			.description = "Drops a character's face table for one model, so its controls are paired by the words in their names again. It is one step.",
			.keywords = "face facial map table reset names automatic",
			.needs = editing,
			.run = faces_reset,
			.arguments = { id, path }
		},
		{
			.name = "face_map_read",
			.title = "Read face table",
			.description = "Gives a character's face table for one model as JSON: the rows, whether they were set by hand, and every control that moves in the other model's clips with the range it moves over.",
			.keywords = "face facial map table list controls morph targets ranges",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = faces_list,
			.arguments = { id, path }
		},
		{
			.name = "face_map_edit",
			.title = "Show face table",
			.description = "Shows the face table for a borrowed model in the Animation view's Body page, in place of the body's parts.",
			.keywords = "face facial map table view edit",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = faces_show,
			.arguments = { { .name = "path", .tip = "The model borrowed from; empty goes back to the parts" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::faces_open ( action_context& at, const action_values& given, face_edit& out, action_result& result ) {

	const char* path = given.get ( "path" );

	if ( !bodies_open ( at, given, out.body, result ) )
		return false;

	out.face = animation::shelf_face_find ( *out.body.model, path );

	if ( !out.face ) {

		result.message = out.body.body.borrowed.find ( stock::text ( path ) ) >= 0 ? out.body.model->body_problem : stock::writer ( ).add ( "the model borrows no clips from " ).add ( path ).take ( );

		return false;

	}

	out.map = out.face->map;

	return true;

}

bool workshop::faces_store ( action_context& at, face_edit& edit, const char* title, action_result& out ) {

	stock::list < animation::face_map >& kept = edit.body.body.faces;
	int32_t found = animation::faces_find ( kept, edit.map.path.get ( ) );

	if ( found >= 0 )
		kept [ found ] = edit.map;
	else
		kept.push ( edit.map );

	return bodies_store ( at, edit.body, title, out );

}

bool workshop::faces_control ( const action_values& given, const char* name, const char* channel, animation::face_control& out, action_result& result ) {

	out.name = stock::text ( given.get ( name ) );

	if ( animation::faces_channel_find ( given.get ( channel ), out.channel ) )
		return true;

	result.message = stock::text ( "a control's channel is weight, turn_x, turn_y, turn_z, move_x, move_y or move_z" );

	return false;

}

animation::face_source workshop::faces_usual ( const animation::shelf_face& face, const animation::face_control& of, animation::face_channel to ) {

	bool weight = of.channel == animation::face_channel::WEIGHT;
	bool turns = animation::faces_turns ( of.channel );
	float reach = turns ? FACES_TURN_REACH : FACES_MOVE_REACH;
	animation::face_source made;

	made.of = of;
	made.high = weight ? 1.0f : turns ? FACES_TURN_USUAL : FACES_MOVE_USUAL;
	made.most = to == animation::face_channel::WEIGHT ? 1.0f : animation::faces_turns ( to ) ? FACES_TURN_USUAL : FACES_MOVE_USUAL;

	if ( weight )
		return made;

	if ( to != animation::face_channel::WEIGHT && turns == animation::faces_turns ( to ) )
		return { .of = of, .low = -reach, .high = reach, .least = -reach, .most = reach };

	for ( const animation::face_reach& one : face.from )
		if ( animation::faces_same ( one.of, of ) )
			made.high = stock::abs ( one.high ) >= stock::abs ( one.low ) ? one.high : one.low;

	return made;

}

stock::text workshop::faces_said ( const animation::face_control& of ) {

	stock::writer out;

	out.add ( of.name );

	if ( of.channel != animation::face_channel::WEIGHT )
		out.letter ( ' ' ).add ( animation::faces_channel_title ( of.channel ) );

	return out.take ( );

}

bool workshop::faces_set ( action_context& at, const action_values& given, action_result& out ) {

	face_edit edit;
	animation::face_control to;
	animation::face_control of;

	if ( !faces_open ( at, given, edit, out ) || !faces_control ( given, "to", "channel", to, out ) || !faces_control ( given, "from", "from_channel", of, out ) )
		return false;

	const animation::shelf_model* source = animation::shelf_model_find ( edit.map.path.get ( ) );

	if ( !source || source->failed || !animation::faces_bind_control ( to, edit.body.model->bones, "this model", out.message ) || !animation::faces_bind_control ( of, source->bones, "the model it reads", out.message ) )
		return false;

	int32_t row = animation::faces_row_find ( edit.map, to );

	if ( row < 0 ) {

		row = edit.map.rows.count ( );
		edit.map.rows.push ( { .to = to } );

	}

	stock::list < animation::face_source >& from = edit.map.rows [ row ].from;
	int32_t held = animation::faces_source_find ( edit.map.rows [ row ], of );

	if ( edit.map.rows.count ( ) > FACES_ROWS_MOST || ( held < 0 && from.count ( ) >= FACES_SOURCES_MOST ) ) {

		out.message = stock::writer ( ).add ( "a face table holds " ).number ( FACES_ROWS_MOST ).add ( " controls with " ).number ( FACES_SOURCES_MOST ).add ( " sources each" ).take ( );

		return false;

	}

	animation::face_source made = held >= 0 ? from [ held ] : faces_usual ( *edit.face, of, to.channel );
	const char* names [ 4 ] = { "low", "high", "least", "most" };
	float* values [ 4 ] = { &made.low, &made.high, &made.least, &made.most };

	for ( int32_t v = 0; v < 4; v++ ) {

		double value = machining_given ( given, names [ v ] ) ? rigging_number ( given, names [ v ], 0.0 ) : static_cast < double > ( *values [ v ] );

		if ( !( stock::abs ( value ) <= static_cast < double > ( FACES_VALUE_MOST ) ) ) {

			out.message = stock::writer ( ).add ( names [ v ] ).add ( " is too large" ).take ( );

			return false;

		}

		*values [ v ] = static_cast < float > ( value );

	}

	if ( made.low == made.high ) {

		out.message = stock::text ( "low and high must differ" );

		return false;

	}

	if ( held >= 0 )
		from [ held ] = made;
	else
		from.push ( made );

	if ( !faces_store ( at, edit, "Set face control", out ) )
		return false;

	out.message = stock::writer ( ).add ( faces_said ( of ) ).add ( " drives " ).add ( faces_said ( to ) ).take ( );

	return true;

}

bool workshop::faces_remove ( action_context& at, const action_values& given, action_result& out ) {

	face_edit edit;
	animation::face_control to;
	animation::face_control of;

	if ( !faces_open ( at, given, edit, out ) || !faces_control ( given, "to", "channel", to, out ) || !faces_control ( given, "from", "from_channel", of, out ) )
		return false;

	int32_t row = animation::faces_row_find ( edit.map, to );
	int32_t held = row >= 0 && !of.name.empty ( ) ? animation::faces_source_find ( edit.map.rows [ row ], of ) : -1;

	if ( row < 0 || ( !of.name.empty ( ) && held < 0 ) ) {

		out.message = stock::writer ( ).add ( row < 0 ? "nothing" : faces_said ( of ).get ( ) ).add ( row < 0 ? " drives " : " does not drive " ).add ( faces_said ( to ) ).take ( );

		return false;

	}

	if ( held >= 0 )
		edit.map.rows [ row ].from.remove ( held );

	if ( held < 0 || edit.map.rows [ row ].from.empty ( ) )
		edit.map.rows.remove ( row );

	return faces_store ( at, edit, "Remove face control", out );

}

bool workshop::faces_reset ( action_context& at, const action_values& given, action_result& out ) {

	face_edit edit;

	if ( !bodies_open ( at, given, edit.body, out ) )
		return false;

	int32_t found = animation::faces_find ( edit.body.body.faces, given.get ( "path" ) );

	if ( found < 0 ) {

		out.message = stock::text ( "the face is paired by names already" );

		return false;

	}

	edit.body.body.faces.remove ( found );

	return bodies_store ( at, edit.body, "Pair face by names", out );

}

bool workshop::faces_list ( action_context& at, const action_values& given, action_result& out ) {

	face_edit edit;
	stock::list < animation::face_map > one;
	stock::json_writer to;

	if ( !faces_open ( at, given, edit, out ) )
		return false;

	one.push ( edit.map );
	stock::json_begin_object ( to );
	stock::json_key ( to, "by_hand" );
	stock::json_write_truth ( to, edit.face->own );
	stock::json_key ( to, "faces" );
	animation::faces_write ( one, to );
	stock::json_key ( to, "moving" );
	stock::json_begin_list ( to );

	for ( const animation::face_reach& reach : edit.face->from ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "of" );
		stock::json_write_text ( to, reach.of.name.get ( ) );
		stock::json_key ( to, "channel" );
		stock::json_write_text ( to, animation::faces_channel_name ( reach.of.channel ) );
		stock::json_key ( to, "low" );
		stock::json_write_number ( to, static_cast < double > ( reach.low ) );
		stock::json_key ( to, "high" );
		stock::json_write_number ( to, static_cast < double > ( reach.high ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = out.value;

	return true;

}

bool workshop::faces_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.animation ) {

		out.message = stock::text ( "there is no Animation view here" );

		return false;

	}

	at.animation->face = face_sheet ( );
	at.animation->face.path = stock::text ( given.get ( "path" ) );
	at.animation->fit = stock::text ( );
	at.animation->page = figure_page::BODY;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	return true;

}