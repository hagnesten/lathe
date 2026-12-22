#include "workshop/gestures/gestures.h"
#include "workshop/rigging/rigging.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::gestures_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The state machine file in the game's folder, such as hero.machine", .required = true };
	const argument_row gesture = { .name = "gesture", .tip = "The gesture, by name", .required = true };
	const argument_row section = { .name = "section", .tip = "The section, by name", .required = true };
	const argument_row mask = { .name = "mask", .tip = "Joints it moves with everything under them, separated by spaces, or all" };
	const argument_row additive = { .name = "additive", .kind = argument_kind::TRUTH, .tip = "Whether it adds its change from the rest pose instead of replacing the pose" };
	const argument_row travels = { .name = "root_motion", .kind = argument_kind::TRUTH, .tip = "Whether its clips' travel moves the character" };
	const argument_row in = { .name = "blend_in", .kind = argument_kind::NUMBER, .tip = "Seconds it takes to come in", .least = 0.0 };
	const argument_row leaves = { .name = "blend_out", .kind = argument_kind::NUMBER, .tip = "Seconds it takes to go, up to its end", .least = 0.0 };
	const argument_row between = { .name = "blend", .kind = argument_kind::NUMBER, .tip = "Seconds from one section to another that does not carry straight on", .least = 0.0 };
	const argument_row from = { .name = "from", .kind = argument_kind::NUMBER, .tip = "Where in the clip it starts, in seconds", .least = 0.0 };
	const argument_row to = { .name = "to", .kind = argument_kind::NUMBER, .tip = "Where in the clip it ends, in seconds; 0 is the clip's end", .least = 0.0 };
	const argument_row speed = { .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast it plays, above 0" };
	const argument_row arrive_from = { .name = "arrive_from", .kind = argument_kind::NUMBER, .tip = "Where in the clip it starts to bend toward the character's arrive_3d, in seconds", .least = 0.0 };
	const argument_row arrive_to = { .name = "arrive_to", .kind = argument_kind::NUMBER, .tip = "Where in the clip the character has arrived, in seconds; 0 for no arrival", .least = 0.0 };
	const argument_row next = { .name = "next", .tip = "The section it goes on to, itself to repeat, or none to end the gesture" };
	const action_row rows [ ] = {
		{
			.name = "machine_gesture_add",
			.title = "Add gesture",
			.description = "Adds a gesture to a state machine: clips in sections, such as a reload or a wave, that game code plays once over whatever the states pose. It starts with one section playing a clip. It is one step.",
			.keywords = "state machine gesture one shot play once reload attack wave montage section",
			.needs = editing,
			.run = gestures_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The gesture's name, which game code plays it by", .required = true },
				{ .name = "clip", .tip = "The clip its first section plays", .required = true },
				mask, additive, travels, in, leaves, between
			}
		},
		{
			.name = "machine_gesture_set",
			.title = "Change gesture",
			.description = "Renames a gesture or changes its mask, blends, or whether it adds or moves the character; what is left out stays. It is one step.",
			.keywords = "state machine gesture rename mask additive blend root motion",
			.needs = editing,
			.run = gestures_set,
			.arguments = { path, gesture, { .name = "name", .tip = "A new name; kept when left out" }, mask, additive, travels, in, leaves, between }
		},
		{
			.name = "machine_gesture_remove",
			.title = "Remove gesture",
			.description = "Removes a gesture with its sections. It is one step.",
			.keywords = "state machine gesture remove delete",
			.needs = editing,
			.run = gestures_remove,
			.arguments = { path, gesture }
		},
		{
			.name = "machine_section_add",
			.title = "Add gesture section",
			.description = "Adds a section, a stretch of a clip, to a gesture; the section that ended the gesture goes on to it. It is one step.",
			.keywords = "state machine gesture section add loop part",
			.needs = editing,
			.run = gestures_section_add,
			.arguments = { path, gesture, { .name = "name", .tip = "The section's name", .required = true }, { .name = "clip", .tip = "The clip it plays", .required = true }, from, to, speed, arrive_from, arrive_to, next }
		},
		{
			.name = "machine_section_set",
			.title = "Change gesture section",
			.description = "Renames a section of a gesture or changes its clip, stretch, speed or what follows it; what is left out stays. It is one step.",
			.keywords = "state machine gesture section rename clip loop next speed",
			.needs = editing,
			.run = gestures_section_set,
			.arguments = { path, gesture, section, { .name = "name", .tip = "A new name; kept when left out" }, { .name = "clip", .tip = "The clip it plays; kept when left out" }, from, to, speed, arrive_from, arrive_to, next }
		},
		{
			.name = "machine_section_remove",
			.title = "Remove gesture section",
			.description = "Removes a section; those that led to it go on to what followed it. A gesture keeps one. It is one step.",
			.keywords = "state machine gesture section remove delete",
			.needs = editing,
			.run = gestures_section_remove,
			.arguments = { path, gesture, section }
		},
		{
			.name = "gesture_play",
			.title = "Play gesture",
			.description = "Plays a gesture of a character's state machine while the game plays, as a script would, or without a gesture ends the one playing.",
			.keywords = "gesture play one shot character try reload attack stop",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = gestures_play,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The playing character, as @id", .required = true },
				{ .name = "gesture", .tip = "The gesture, by name; ends the one playing when left out" },
				{ .name = "section", .tip = "The section to start from; the first when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::gestures_open ( const action_values& given, machine_edit& edit, int32_t& gesture, action_result& out ) {

	const char* name = given.get ( "gesture" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	gesture = animation::gestures_find ( edit.made, animation::machines_key ( name ) );

	if ( gesture < 0 )
		out.message = stock::writer ( ).add ( edit.path ).add ( " has no gesture named " ).add ( name ).take ( );

	return gesture >= 0;

}

bool workshop::gestures_values ( const machine_edit& edit, const action_values& given, animation::machine_gesture& into, action_result& out ) {

	if ( !machining_layer_values ( edit, given, into.layer, out ) )
		return false;

	if ( machining_given ( given, "root_motion" ) )
		into.root_motion = stock::equal ( given.get ( "root_motion" ), "true" );

	into.in = static_cast < float > ( rigging_number ( given, "blend_in", static_cast < double > ( into.in ) ) );
	into.out = static_cast < float > ( rigging_number ( given, "blend_out", static_cast < double > ( into.out ) ) );
	into.between = static_cast < float > ( rigging_number ( given, "blend", static_cast < double > ( into.between ) ) );

	return true;

}

int32_t workshop::gestures_section ( const animation::machine_gesture& gesture, const char* name, action_result& out ) {

	int32_t found = animation::gestures_section_find ( gesture, animation::machines_key ( name ) );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "gesture " ).add ( gesture.layer.name ).add ( " has no section named " ).add ( name ).take ( );

	return found;

}

bool workshop::gestures_section_values ( const action_values& given, animation::machine_gesture& gesture, animation::machine_section& into, action_result& out ) {

	const char* next = given.get ( "next" );

	if ( machining_given ( given, "clip" ) )
		into.clip = stock::text ( given.get ( "clip" ) );

	into.from = static_cast < float > ( rigging_number ( given, "from", static_cast < double > ( into.from ) ) );
	into.to = static_cast < float > ( rigging_number ( given, "to", static_cast < double > ( into.to ) ) );
	into.speed = static_cast < float > ( rigging_number ( given, "speed", static_cast < double > ( into.speed ) ) );

	into.arrive_from = static_cast < float > ( rigging_number ( given, "arrive_from", static_cast < double > ( into.arrive_from ) ) );
	into.arrive_to = static_cast < float > ( rigging_number ( given, "arrive_to", static_cast < double > ( into.arrive_to ) ) );

	if ( into.arrive_to == 0.0f && machining_given ( given, "arrive_from" ) && !machining_given ( given, "arrive_to" ) && into.arrive_from > 0.0f )
		into.arrive_to = into.to;

	if ( into.arrive_to == 0.0f && into.arrive_from > 0.0f && !machining_given ( given, "arrive_to" ) ) {

		out.message = stock::text ( "say where in the clip it has arrived with arrive_to too" );

		return false;

	}

	if ( into.to > 0.0f && !machining_given ( given, "arrive_to" ) )
		into.arrive_to = stock::min ( into.arrive_to, into.to );

	if ( !machining_given ( given, "arrive_from" ) )
		into.arrive_from = stock::max ( into.arrive_from, into.from );

	if ( into.arrive_to == 0.0f || ( into.arrive_to <= into.from && !machining_given ( given, "arrive_to" ) ) ) {

		into.arrive_from = 0.0f;
		into.arrive_to = 0.0f;

	}

	if ( !next [ 0 ] )
		return true;

	into.next = stock::equal ( next, "none" ) ? MACHINES_NONE : gestures_section ( gesture, next, out );

	return into.next >= 0 || stock::equal ( next, "none" );

}

bool workshop::gestures_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	animation::machine_gesture made;
	animation::machine_section section;
	const char* name = given.get ( "name" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( edit.made.gestures.count ( ) >= GESTURES_MOST ) {

		out.message = stock::writer ( ).add ( "a machine takes at most " ).number ( GESTURES_MOST ).add ( " gestures" ).take ( );

		return false;

	}

	if ( !machining_name_free ( edit.path, "gesture", name, animation::gestures_find ( edit.made, animation::machines_key ( name ) ) >= 0, out ) || !gestures_values ( edit, given, made, out ) )
		return false;

	made.layer.name = stock::text ( name );
	made.key = animation::machines_key ( name );
	section.clip = stock::text ( given.get ( "clip" ) );
	animation::gestures_section_name ( section, section.clip.get ( ) );
	made.sections.push ( stock::move ( section ) );
	edit.made.gestures.push ( stock::move ( made ) );
	out.value = stock::text ( name );
	out.message = stock::writer ( ).add ( "added gesture " ).add ( name ).take ( );

	return machining_store ( at, edit, "Add gesture", out );

}

bool workshop::gestures_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	int32_t found = -1;
	const char* name = given.get ( "name" );

	if ( !gestures_open ( given, edit, found, out ) )
		return false;

	animation::machine_gesture& one = edit.made.gestures [ found ];

	if ( name [ 0 ] ) {

		int32_t other = animation::gestures_find ( edit.made, animation::machines_key ( name ) );

		if ( !machining_name_free ( edit.path, "gesture", name, other >= 0 && other != found, out ) )
			return false;

		one.layer.name = stock::text ( name );
		one.key = animation::machines_key ( name );

	}

	if ( !gestures_values ( edit, given, one, out ) )
		return false;

	out.value = one.layer.name;
	out.message = stock::writer ( ).add ( "changed gesture " ).add ( one.layer.name ).take ( );

	return machining_store ( at, edit, "Change gesture", out );

}

bool workshop::gestures_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	int32_t found = -1;

	if ( !gestures_open ( given, edit, found, out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed gesture " ).add ( edit.made.gestures [ found ].layer.name ).take ( );
	edit.made.gestures.remove ( found );

	return machining_store ( at, edit, "Remove gesture", out );

}

bool workshop::gestures_section_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	animation::machine_section made;
	int32_t found = -1;
	const char* name = given.get ( "name" );

	if ( !gestures_open ( given, edit, found, out ) )
		return false;

	animation::machine_gesture& gesture = edit.made.gestures [ found ];

	if ( gesture.sections.count ( ) >= GESTURES_SECTIONS_MOST ) {

		out.message = stock::writer ( ).add ( "a gesture takes at most " ).number ( GESTURES_SECTIONS_MOST ).add ( " sections" ).take ( );

		return false;

	}

	if ( !machining_name_free ( gesture.layer.name, "section", name, animation::gestures_section_find ( gesture, animation::machines_key ( name ) ) >= 0, out ) || !gestures_section_values ( given, gesture, made, out ) )
		return false;

	animation::gestures_section_name ( made, name );

	if ( gesture.sections.back ( ).next < 0 )
		gesture.sections.back ( ).next = gesture.sections.count ( );

	gesture.sections.push ( stock::move ( made ) );
	out.value = stock::text ( name );
	out.message = stock::writer ( ).add ( "added section " ).add ( name ).add ( " to " ).add ( gesture.layer.name ).take ( );

	return machining_store ( at, edit, "Add gesture section", out );

}

bool workshop::gestures_section_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	int32_t found = -1;
	const char* name = given.get ( "name" );

	if ( !gestures_open ( given, edit, found, out ) )
		return false;

	animation::machine_gesture& gesture = edit.made.gestures [ found ];
	int32_t part = gestures_section ( gesture, given.get ( "section" ), out );

	if ( part < 0 || !gestures_section_values ( given, gesture, gesture.sections [ part ], out ) )
		return false;

	if ( name [ 0 ] ) {

		int32_t other = animation::gestures_section_find ( gesture, animation::machines_key ( name ) );

		if ( !machining_name_free ( gesture.layer.name, "section", name, other >= 0 && other != part, out ) )
			return false;

		animation::gestures_section_name ( gesture.sections [ part ], name );

	}

	out.value = gesture.sections [ part ].name;
	out.message = stock::writer ( ).add ( "changed section " ).add ( gesture.sections [ part ].name ).add ( " of " ).add ( gesture.layer.name ).take ( );

	return machining_store ( at, edit, "Change gesture section", out );

}

bool workshop::gestures_section_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	int32_t found = -1;

	if ( !gestures_open ( given, edit, found, out ) )
		return false;

	animation::machine_gesture& gesture = edit.made.gestures [ found ];
	int32_t part = gestures_section ( gesture, given.get ( "section" ), out );

	if ( part < 0 )
		return false;

	if ( gesture.sections.count ( ) <= 1 ) {

		out.message = stock::text ( "a gesture keeps at least one section" );

		return false;

	}

	int32_t after = gesture.sections [ part ].next == part ? MACHINES_NONE : gesture.sections [ part ].next;

	out.message = stock::writer ( ).add ( "removed section " ).add ( gesture.sections [ part ].name ).add ( " from " ).add ( gesture.layer.name ).take ( );

	for ( animation::machine_section& one : gesture.sections ) {

		if ( one.next == part )
			one.next = after;

		machining_shift ( one.next, part );

	}

	gesture.sections.remove ( part );

	return machining_store ( at, edit, "Remove gesture section", out );

}

bool workshop::gestures_play ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.play->in;
	world::entity one = world::scenes_find ( in, actions_id ( given.get ( "id" ) ) );
	const char* name = given.get ( "gesture" );
	const char* section = given.get ( "section" );
	play::character_work work;
	lathe::gesture_3d run;

	if ( !play::characters_work_read ( in, one, work ) || !work.made ) {

		out.message = stock::text ( "no playing character with a state machine has that id" );

		return false;

	}

	world::cells_read ( in, one, in.types.gesture_3d, run );

	if ( !name [ 0 ] ) {

		run.stop ( );
		world::cells_put ( in, one, in.types.gesture_3d, run );
		out.message = stock::text ( "ending the gesture" );

		return true;

	}

	int32_t found = animation::gestures_find ( *work.made, animation::machines_key ( name ) );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "the character's machine has no gesture named " ).add ( name ).take ( );

		return false;

	}

	if ( section [ 0 ] && gestures_section ( work.made->gestures [ found ], section, out ) < 0 )
		return false;

	run.play ( name, section );
	world::cells_put ( in, one, in.types.gesture_3d, run );
	out.message = stock::writer ( ).add ( "playing " ).add ( name ).take ( );

	return true;

}