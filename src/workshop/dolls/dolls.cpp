#include "workshop/dolls/dolls.h"
#include "workshop/bodies/bodies.h"
#include "workshop/figures/figures.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/hitboxes/hitboxes.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "os/files/files/files.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::dolls_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true };
	const argument_row joint = { .name = "joint", .tip = "The joint the part belongs to", .required = true };
	const argument_row mirror = { .name = "mirror", .kind = argument_kind::TRUTH, .tip = "Does the same to the part on the other side of the body", .fallback = "false" };
	const action_row rows [ ] = {
		{
			.name = "ragdoll_part_set",
			.title = "Change ragdoll part",
			.description = "Changes the shape, the mass or the joint of one part of a character's ragdoll. What is left out is kept. Kept in the ragdoll file; it is one step.",
			.keywords = "ragdoll capsule body joint limit swing hinge mass radius fit",
			.needs = editing,
			.run = dolls_part_set,
			.arguments = {
				id,
				joint,
				{ .name = "a", .tip = "One end of its capsule, three numbers in the joint's space" },
				{ .name = "b", .tip = "The other end" },
				{ .name = "radius", .kind = argument_kind::NUMBER, .tip = "The capsule's radius in meters", .least = 0.02, .most = 100.0 },
				{ .name = "mass", .kind = argument_kind::NUMBER, .tip = "Its mass in kilograms", .least = 0.001, .most = 10000.0 },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "A ball joint turns any way within swing, a hinge about its axis between lower and upper", .choices = "ball hinge" },
				{ .name = "swing", .kind = argument_kind::NUMBER, .tip = "How far a ball joint turns from rest, in degrees", .least = 0.0, .most = 180.0 },
				{ .name = "axis", .tip = "What a hinge turns about, three numbers in the joint's space" },
				{ .name = "muscle", .kind = argument_kind::NUMBER, .tip = "How strong its muscle is next to the others; 0 leaves it limp", .least = 0.0, .most = 4.0 },
				{ .name = "lower", .kind = argument_kind::NUMBER, .tip = "A hinge's least angle from rest, in degrees", .least = -180.0, .most = 180.0 },
				{ .name = "upper", .kind = argument_kind::NUMBER, .tip = "A hinge's most angle from rest, in degrees", .least = -180.0, .most = 180.0 },
				mirror
			}
		},
		{
			.name = "ragdoll_part_add",
			.title = "Add ragdoll part",
			.description = "Gives a joint of a character a part in its ragdoll, a capsule fitted to the skin the joint moves. It is one step.",
			.keywords = "ragdoll capsule body bone add",
			.needs = editing,
			.run = dolls_part_add,
			.arguments = { id, joint, mirror }
		},
		{
			.name = "ragdoll_part_remove",
			.title = "Remove ragdoll part",
			.description = "Takes a part out of a character's ragdoll. The parts below it hang from the next one above. It is one step.",
			.keywords = "ragdoll capsule body bone delete",
			.needs = editing,
			.run = dolls_part_remove,
			.arguments = { id, joint, mirror }
		},
		{
			.name = "ragdoll_fit",
			.title = "Fit ragdoll to skin",
			.description = "Fits the capsules of a character's ragdoll to the skin each joint moves; masses and joints are kept. It is one step.",
			.keywords = "ragdoll capsule fit skin mesh size",
			.needs = editing,
			.run = dolls_fit,
			.arguments = {
				id,
				{ .name = "joint", .tip = "One joint's part; empty for all of them" },
				mirror
			}
		},
		{
			.name = "ragdoll_read",
			.title = "Read ragdoll",
			.description = "Gives a character's ragdoll as JSON: the file it is in and every part with its shape, mass, joint and the part it hangs from.",
			.keywords = "ragdoll parts capsules joints list",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = dolls_read,
			.arguments = { id }
		},
		{
			.name = "ragdoll_edit",
			.title = "Show ragdoll",
			.description = "Shows a character's ragdoll in the Animation view and over it in the scene, where its parts can be picked and dragged, in place of its keys.",
			.keywords = "ragdoll parts capsules joints view edit",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = dolls_show,
			.arguments = {
				{ .name = "shown", .kind = argument_kind::TRUTH, .tip = "false goes back to the keys", .fallback = "true" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character whose joint to pick, as @id", .fallback = "none" },
				{ .name = "joint", .tip = "The joint whose part to pick" }
			}
		}
	};

	actions_rows ( registry, rows );

}

const char* workshop::dolls_path ( const world::world& in, world::entity one ) {

	lathe::ragdoll_3d what;
	world::store_handle described;

	if ( !world::cells_read ( in, one, in.types.ragdoll_3d, what ) )
		return "";

	stock::bytes_copy ( &described, &what.description, 8 );

	return world::store_text ( in.data, described );

}

bool workshop::dolls_open ( action_context& at, const action_values& given, doll_edit& out, action_result& result ) {

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	stock::list < uint8_t > bytes;

	if ( !one.valid ( ) ) {

		result.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	out.model = figures_model ( *at.doc->in, one, result );
	out.path = stock::text ( dolls_path ( *at.doc->in, one ) );

	if ( !out.model )
		return false;

	if ( out.path.empty ( ) || os::file_load ( animation::shelf_full ( out.path.get ( ) ), bytes ) != os::file_error::NONE ) {

		result.message = stock::text ( "the character has no ragdoll file; ragdoll_create makes one" );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return animation::ragdolls_read ( out.before.get ( ), out.before.size ( ), *out.model, out.plan, result.message );

}

bool workshop::dolls_store ( action_context& at, doll_edit& edit, const char* title, action_result& out ) {

	stock::text after;

	edit.plan.mass = 0.0f;

	for ( const animation::ragdoll_part& part : edit.plan.parts )
		edit.plan.mass += part.mass;

	animation::ragdolls_write ( edit.plan, *edit.model, after );

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, bodies_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

int32_t workshop::dolls_find ( const animation::ragdoll_plan& plan, int32_t joint ) {

	for ( int32_t p = 0; p < plan.parts.count ( ); p++ )
		if ( plan.parts [ p ].joint == joint )
			return p;

	return -1;

}

int32_t workshop::dolls_part ( const doll_edit& edit, const action_values& given, action_result& out ) {

	const char* name = given.get ( "joint" );
	int32_t found = dolls_find ( edit.plan, animation::skeletons_find ( edit.model->bones, name ) );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "the ragdoll has no part for a joint named " ).add ( name ).take ( );

	return found;

}

int32_t workshop::dolls_partner ( const animation::shelf_model& model, const animation::ragdoll_plan& plan, int32_t part ) {

	int32_t joint = plan.parts [ part ].joint;
	int32_t other = joint < model.body.partners.count ( ) ? model.body.partners [ joint ] : -1;

	return other < 0 || other == joint ? -1 : dolls_find ( plan, other );

}

void workshop::dolls_mirror ( const animation::shelf_model& model, const animation::ragdoll_part& from, animation::ragdoll_part& into ) {

	stock::list < stock::transform > places;
	animation::pose rest;
	int32_t joint = into.joint;

	animation::skeletons_rest ( model.bones, rest );
	animation::skeletons_places ( model.bones, rest, places );

	const stock::transform& given = places [ from.joint ];
	stock::transform back = stock::transform_inverse ( places [ joint ] );

	auto across = [ & ] ( stock::vector3 point ) {

		stock::vector3 there = stock::transform_point ( given, point );

		return stock::transform_point ( back, { -there.x, there.y, there.z } );

	};

	stock::vector3 axis = stock::rotate ( given.rotation, from.axis );
	stock::vector3 a = across ( from.a );
	stock::vector3 b = across ( from.b );

	into = from;
	into.joint = joint;
	into.a = a;
	into.b = b;
	into.axis = stock::rotate ( back.rotation, { axis.x, -axis.y, -axis.z } );

}

bool workshop::dolls_vector ( const action_values& given, const char* name, stock::vector3& into, action_result& out ) {

	stock::list < float > numbers;

	if ( !machining_given ( given, name ) )
		return true;

	if ( !keyframes_times ( given.get ( name ), numbers ) || numbers.count ( ) != 3 ) {

		out.message = stock::writer ( ).add ( name ).add ( " is three numbers separated by spaces" ).take ( );

		return false;

	}

	into = { numbers [ 0 ], numbers [ 1 ], numbers [ 2 ] };

	return true;

}

bool workshop::dolls_fitted ( const animation::shelf_model& model, int32_t joint, animation::ragdoll_part& into ) {

	stock::list < animation::bone_capsule > bones;

	animation::hitboxes_bones ( model, bones );

	for ( const animation::bone_capsule& bone : bones ) {

		if ( bone.joint != joint )
			continue;

		into.joint = joint;
		into.a = bone.a;
		into.b = bone.b;
		into.radius = bone.radius;

		return true;

	}

	return false;

}

bool workshop::dolls_part_set ( action_context& at, const action_values& given, action_result& out ) {

	doll_edit edit;

	if ( !dolls_open ( at, given, edit, out ) )
		return false;

	int32_t part = dolls_part ( edit, given, out );

	if ( part < 0 )
		return false;

	animation::ragdoll_part& one = edit.plan.parts [ part ];

	auto angle = [ & ] ( const char* name, float now ) {

		return machining_given ( given, name ) ? stock::radians ( static_cast < float > ( rigging_number ( given, name, 0.0 ) ) ) : now;

	};

	if ( !dolls_vector ( given, "a", one.a, out ) || !dolls_vector ( given, "b", one.b, out ) || !dolls_vector ( given, "axis", one.axis, out ) )
		return false;

	one.radius = static_cast < float > ( rigging_number ( given, "radius", one.radius ) );
	one.mass = static_cast < float > ( rigging_number ( given, "mass", one.mass ) );
	one.muscle = static_cast < float > ( rigging_number ( given, "muscle", one.muscle ) );
	one.swing = angle ( "swing", one.swing );
	one.lower = angle ( "lower", one.lower );
	one.upper = angle ( "upper", one.upper );

	if ( machining_given ( given, "kind" ) )
		one.kind = stock::equal ( given.get ( "kind" ), "hinge" ) ? RAGDOLLS_HINGE : RAGDOLLS_BALL;

	if ( one.lower > one.upper || stock::length_squared ( one.axis ) == 0.0f ) {

		out.message = stock::text ( one.lower > one.upper ? "a hinge's lower angle is not above its upper" : "a hinge's axis has a direction" );

		return false;

	}

	int32_t partner = stock::equal ( given.get ( "mirror" ), "true" ) ? dolls_partner ( *edit.model, edit.plan, part ) : -1;

	if ( partner >= 0 )
		dolls_mirror ( *edit.model, one, edit.plan.parts [ partner ] );

	if ( !dolls_store ( at, edit, "Change ragdoll part", out ) )
		return false;

	out.message = stock::writer ( ).add ( "changed the part of " ).add ( given.get ( "joint" ) ).add ( partner >= 0 ? " and its mirror" : "" ).take ( );

	return true;

}

bool workshop::dolls_part_add ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "joint" );
	doll_edit edit;

	if ( !dolls_open ( at, given, edit, out ) )
		return false;

	int32_t joint = animation::skeletons_find ( edit.model->bones, name );

	if ( joint < 0 || dolls_find ( edit.plan, joint ) >= 0 ) {

		out.message = stock::writer ( ).add ( joint < 0 ? "the model has no joint named " : "the ragdoll already has a part for " ).add ( name ).take ( );

		return false;

	}

	int32_t other = stock::equal ( given.get ( "mirror" ), "true" ) && joint < edit.model->body.partners.count ( ) ? edit.model->body.partners [ joint ] : -1;
	const int32_t joints [ 2 ] = { joint, other == joint || ( other >= 0 && dolls_find ( edit.plan, other ) >= 0 ) ? -1 : other };

	for ( int32_t one : joints ) {

		animation::ragdoll_part made;

		if ( one < 0 )
			continue;

		if ( !dolls_fitted ( *edit.model, one, made ) || edit.plan.parts.count ( ) >= RAGDOLLS_PARTS_MOST ) {

			out.message = stock::text ( edit.plan.parts.count ( ) >= RAGDOLLS_PARTS_MOST ? "a ragdoll takes 64 parts at most" : "the joint moves no skin a part could be fitted to" );

			return false;

		}

		edit.plan.parts.push ( made );

	}

	return dolls_store ( at, edit, "Add ragdoll part", out );

}

bool workshop::dolls_part_remove ( action_context& at, const action_values& given, action_result& out ) {

	doll_edit edit;

	if ( !dolls_open ( at, given, edit, out ) )
		return false;

	int32_t part = dolls_part ( edit, given, out );

	if ( part < 0 )
		return false;

	int32_t partner = stock::equal ( given.get ( "mirror" ), "true" ) ? dolls_partner ( *edit.model, edit.plan, part ) : -1;

	if ( edit.plan.parts.count ( ) <= ( partner >= 0 ? 2 : 1 ) ) {

		out.message = stock::text ( "a ragdoll keeps at least one part" );

		return false;

	}

	edit.plan.parts.remove ( stock::max ( part, partner ) );

	if ( partner >= 0 )
		edit.plan.parts.remove ( stock::min ( part, partner ) );

	return dolls_store ( at, edit, "Remove ragdoll part", out );

}

bool workshop::dolls_fit ( action_context& at, const action_values& given, action_result& out ) {

	doll_edit edit;

	if ( !dolls_open ( at, given, edit, out ) )
		return false;

	int32_t only = machining_given ( given, "joint" ) ? dolls_part ( edit, given, out ) : -1;

	if ( machining_given ( given, "joint" ) && only < 0 )
		return false;

	int32_t partner = only >= 0 && stock::equal ( given.get ( "mirror" ), "true" ) ? dolls_partner ( *edit.model, edit.plan, only ) : -1;
	int32_t fitted = 0;

	for ( int32_t p = 0; p < edit.plan.parts.count ( ); p++ )
		if ( only < 0 || p == only || p == partner )
			fitted += dolls_fitted ( *edit.model, edit.plan.parts [ p ].joint, edit.plan.parts [ p ] ) ? 1 : 0;

	if ( !dolls_store ( at, edit, "Fit ragdoll to skin", out ) )
		return false;

	out.message = stock::writer ( ).add ( "fitted " ).number ( fitted ).add ( fitted == 1 ? " part to the skin" : " parts to the skin" ).take ( );

	return true;

}

bool workshop::dolls_read ( action_context& at, const action_values& given, action_result& out ) {

	doll_edit edit;
	stock::json_writer to;

	if ( !dolls_open ( at, given, edit, out ) )
		return false;

	const stock::list < animation::skeleton_joint >& joints = edit.model->bones.joints;

	stock::json_begin_object ( to );
	stock::json_key ( to, "path" );
	stock::json_write_text ( to, edit.path.get ( ) );
	stock::json_key ( to, "mass" );
	stock::json_write_number ( to, edit.plan.mass );
	stock::json_key ( to, "parts" );
	stock::json_begin_list ( to );

	for ( const animation::ragdoll_part& part : edit.plan.parts ) {

		const char* names [ 3 ] = { "a", "b", "axis" };
		const stock::vector3* points [ 3 ] = { &part.a, &part.b, &part.axis };
		const char* sizes [ 6 ] = { "radius", "mass", "muscle", "swing", "lower", "upper" };
		const float values [ 6 ] = { part.radius, part.mass, part.muscle, stock::degrees ( part.swing ), stock::degrees ( part.lower ), stock::degrees ( part.upper ) };

		stock::json_begin_object ( to );
		stock::json_key ( to, "joint" );
		stock::json_write_text ( to, joints [ part.joint ].name.get ( ) );
		stock::json_key ( to, "from" );
		stock::json_write_text ( to, part.parent >= 0 ? joints [ edit.plan.parts [ part.parent ].joint ].name.get ( ) : "" );
		stock::json_key ( to, "kind" );
		stock::json_write_text ( to, part.kind == RAGDOLLS_HINGE ? "hinge" : "ball" );

		for ( int32_t v = 0; v < 3; v++ ) {

			const float ends [ 3 ] = { points [ v ]->x, points [ v ]->y, points [ v ]->z };

			stock::json_key ( to, names [ v ] );
			stock::json_begin_list ( to );

			for ( float one : ends )
				stock::json_write_number ( to, one );

			stock::json_end ( to );

		}

		for ( int32_t v = 0; v < 6; v++ ) {

			stock::json_key ( to, sizes [ v ] );
			stock::json_write_number ( to, values [ v ] );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = out.value;

	return true;

}

bool workshop::dolls_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.animation ) {

		out.message = stock::text ( "there is no Animation view here" );

		return false;

	}

	if ( machining_given ( given, "joint" ) ) {

		doll_edit edit;

		if ( !dolls_open ( at, given, edit, out ) )
			return false;

		int32_t part = dolls_part ( edit, given, out );

		if ( part < 0 )
			return false;

		at.animation->doll.joint = edit.plan.parts [ part ].joint;
		at.animation->doll.revealing = true;

	}

	at.animation->page = stock::equal ( given.get ( "shown" ), "true" ) ? figure_page::RAGDOLL : figure_page::KEYS;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	return true;

}