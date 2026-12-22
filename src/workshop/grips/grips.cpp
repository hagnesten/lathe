#include "workshop/grips/grips.h"
#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/resting/resting.h"
#include "animation/skeletal/wiring/wiring.h"
#include "play/characters/characters.h"
#include "play/wiring/wiring.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::grips_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The rig file in the game's folder, such as hero.rig", .required = true };
	const argument_row grip = { .name = "grip", .tip = "The grip, by name", .required = true };
	const action_row rows [ ] = {
		{
			.name = "rig_grip_add",
			.title = "Add rig grip",
			.description = "Puts a grip on a joint of a rig. Dragging it in the scene view sets up to three of the rig's controls. It is one step.",
			.keywords = "rig grip handle drag scene pose control",
			.needs = editing,
			.run = grips_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The new grip's name", .required = true },
				{ .name = "joint", .tip = "The joint it sits on, by its name in the model", .required = true },
				{ .name = "x", .tip = "The control that dragging along the character's x axis sets" },
				{ .name = "y", .tip = "The control that dragging along the character's y axis sets" },
				{ .name = "z", .tip = "The control that dragging along the character's z axis sets" },
				{ .name = "travel", .tip = "How many meters along x, y and z take each control from its least to its most, such as \"1 -0.4 1\"; below 0 the other way", .fallback = "1 1 1" },
				{ .name = "offset", .tip = "How far from the joint it sits, in meters along x, y and z", .fallback = "0 0 0" }
			}
		},
		{
			.name = "rig_grip_set",
			.title = "Change rig grip",
			.description = "Renames a grip of a rig, puts it on another joint, or changes the controls it sets and how far it travels. It is one step.",
			.keywords = "rig grip handle joint travel offset control",
			.needs = editing,
			.run = grips_set,
			.arguments = {
				path,
				grip,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "joint", .tip = "The joint it sits on; kept when left out" },
				{ .name = "x", .tip = "The control along x, or none; kept when left out" },
				{ .name = "y", .tip = "The control along y, or none; kept when left out" },
				{ .name = "z", .tip = "The control along z, or none; kept when left out" },
				{ .name = "travel", .tip = "Meters from least to most along x, y and z; kept when left out" },
				{ .name = "offset", .tip = "Meters from the joint along x, y and z; kept when left out" }
			}
		},
		{
			.name = "rig_grip_remove",
			.title = "Remove rig grip",
			.description = "Removes a grip from a rig. The controls it set stay. It is one step.",
			.keywords = "rig grip handle delete",
			.needs = editing,
			.run = grips_remove,
			.arguments = { path, grip }
		}
	};

	actions_rows ( registry, rows );

}

int32_t workshop::grips_pick ( const wiring_edit& edit, const char* name, action_result& out ) {

	int32_t found = animation::grips_find ( edit.made, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "the rig has no grip named " ).add ( name ).take ( );

	return found;

}

bool workshop::grips_vector ( const action_values& given, const char* name, float* into, action_result& out ) {

	animation::wiring_input read;

	if ( !machining_given ( given, name ) )
		return true;

	if ( !wiring_numbers ( given.get ( name ), read ) || read.spread || read.value [ 3 ] != 0.0f ) {

		out.message = stock::writer ( ).add ( name ).add ( " takes three numbers, such as \"1 -0.4 1\"" ).take ( );

		return false;

	}

	for ( int32_t a = 0; a < GRIPS_AXES; a++ )
		into [ a ] = read.value [ a ];

	return true;

}

bool workshop::grips_values ( const wiring_edit& edit, const action_values& given, animation::wiring_grip& into, action_result& out ) {

	const char* axes [ GRIPS_AXES ] = { "x", "y", "z" };

	if ( machining_given ( given, "name" ) )
		into.name = stock::text ( given.get ( "name" ) );

	if ( machining_given ( given, "joint" ) )
		into.joint = stock::text ( given.get ( "joint" ) );

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		if ( !machining_given ( given, axes [ a ] ) )
			continue;

		into.controls [ a ] = stock::equal ( given.get ( axes [ a ] ), "none" ) ? -1 : wiring_control_pick ( edit, given.get ( axes [ a ] ), out );

		if ( into.controls [ a ] < 0 && !stock::equal ( given.get ( axes [ a ] ), "none" ) )
			return false;

	}

	return grips_vector ( given, "travel", into.travel, out ) && grips_vector ( given, "offset", into.offset, out );

}

bool workshop::grips_add ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;
	animation::wiring_grip made;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) || !grips_values ( edit, given, made, out ) || !animation::grips_fine ( edit.made, made, -1, out.message ) )
		return false;

	out.value = made.name;
	out.message = stock::writer ( ).add ( "added grip " ).add ( made.name ).take ( );
	edit.made.grips.push ( stock::move ( made ) );

	return wiring_store ( at, edit, "Add rig grip", out );

}

bool workshop::grips_set ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = grips_pick ( edit, given.get ( "grip" ), out );

	if ( found < 0 )
		return false;

	animation::wiring_grip made = edit.made.grips [ found ];

	if ( !grips_values ( edit, given, made, out ) || !animation::grips_fine ( edit.made, made, found, out.message ) )
		return false;

	out.value = made.name;
	out.message = stock::writer ( ).add ( "changed grip " ).add ( made.name ).take ( );
	edit.made.grips [ found ] = stock::move ( made );

	return wiring_store ( at, edit, "Change rig grip", out );

}

bool workshop::grips_remove ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = grips_pick ( edit, given.get ( "grip" ), out );

	if ( found < 0 )
		return false;

	edit.made.grips.remove ( found );
	out.message = stock::writer ( ).add ( "removed grip " ).add ( given.get ( "grip" ) ).take ( );

	return wiring_store ( at, edit, "Remove rig grip", out );

}

bool workshop::grips_begin ( const world::world& in, world::entity one, int32_t grip, grip_drag& out ) {

	const animation::shelf_wiring* kept = play::wiring_of ( in, one );
	float values [ WIRING_CONTROLS_MOST ];

	out = grip_drag ( );

	if ( !kept || kept->failed || grip < 0 || grip >= kept->made.grips.count ( ) || !world::cells_read ( in, one, in.types.rig_3d, out.posed ) )
		return false;

	const animation::wiring_grip& held = kept->made.grips [ grip ];

	play::wiring_controls ( kept->made, out.posed, values );
	out.id = world::scene_key ( in, one );
	out.grip = grip;

	for ( int32_t a = 0; a < GRIPS_AXES; a++ )
		out.start [ a ] = out.value [ a ] = held.controls [ a ] >= 0 ? values [ held.controls [ a ] ] : 0.0f;

	return true;

}

bool workshop::grips_drag ( action_context& at, grip_drag& drag, stock::vector3 moved ) {

	world::entity one = journal_entity ( *at.doc, drag.id );
	const animation::shelf_wiring* kept = one.valid ( ) ? play::wiring_of ( *at.doc->in, one ) : nullptr;
	const float along [ GRIPS_AXES ] = { moved.x, moved.y, moved.z };

	if ( !kept || kept->failed || drag.grip >= kept->made.grips.count ( ) )
		return false;

	const animation::wiring_grip& held = kept->made.grips [ drag.grip ];
	lathe::rig_3d posed = drag.posed;

	if ( !drag.moved ) {

		resting_settle ( at );
		journal_begin ( *at.doc, "Drag grip", at.actor.get ( ) );
		drag.moved = true;

	}

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		if ( held.controls [ a ] < 0 )
			continue;

		drag.value [ a ] = animation::grips_value ( kept->made, held, a, drag.start [ a ], along [ a ] );
		posed.set ( kept->made.controls [ held.controls [ a ] ].name.get ( ), drag.value [ a ] );

	}

	return figures_keys_set ( *at.doc, drag.id, "rig_3d", posed.keys, posed.values, WIRING_CONTROLS_MOST );

}

bool workshop::grips_end ( action_context& at, const grip_drag& drag, stock::text& said ) {

	journal_cancel ( *at.doc );

	world::entity one = journal_entity ( *at.doc, drag.id );
	const animation::shelf_wiring* kept = one.valid ( ) ? play::wiring_of ( *at.doc->in, one ) : nullptr;
	stock::list < part_value > parts;
	lathe::rig_3d own;
	stock::text why;

	if ( !kept || kept->failed || drag.grip >= kept->made.grips.count ( ) || !world::cells_read ( *at.doc->in, one, at.doc->in->types.rig_3d, own ) ) {

		resting_resume ( at );

		return false;

	}

	const animation::wiring_grip& held = kept->made.grips [ drag.grip ];

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		if ( held.controls [ a ] < 0 || drag.value [ a ] == drag.start [ a ] )
			continue;

		const stock::text& name = kept->made.controls [ held.controls [ a ] ].name;
		part_value part;

		own.set ( name.get ( ), drag.value [ a ] );
		part.field = stock::writer ( ).add ( "rig_3d." ).add ( name ).take ( );
		part.value = drag.value [ a ];
		parts.push ( part );

	}

	bool keyed = !parts.empty ( ) && resting_recording ( at, drag.id ) && resting_key ( at, drag.id, parts, why );
	bool fine = keyed || parts.empty ( );

	if ( !fine ) {

		journal_begin ( *at.doc, "Drag grip", at.actor.get ( ) );
		fine = figures_keys_set ( *at.doc, drag.id, "rig_3d", own.keys, own.values, WIRING_CONTROLS_MOST );
		journal_end ( *at.doc );

	}

	said = stock::writer ( ).add ( keyed ? "keyed " : "dragged " ).add ( held.name ).take ( );

	if ( !keyed && !why.empty ( ) )
		said = stock::writer ( ).add ( said ).add ( ", but no key was written: " ).add ( why ).take ( );
	else if ( !keyed && !parts.empty ( ) && resting_played ( at, drag.id, parts [ 0 ].field.get ( ) ) )
		said = stock::writer ( ).add ( said ).add ( ", but " ).add ( RESTING_PLAYED ).take ( );

	resting_resume ( at );

	return fine;

}