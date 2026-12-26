#include "workshop/rigging/rigging.h"
#include "workshop/filling/filling.h"
#include "world/cells/cells.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/molds/molds.h"
#include "animation/skins/skins.h"
#include "animation/weights/weights.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::rigging_register ( action_registry& registry ) {

	const argument_row falloff = { .name = "falloff", .kind = argument_kind::WHOLE, .tip = "How fast a bone's pull fades with distance: each point leans on a bone by one over its distance to the power of this, 1 to 16", .fallback = "4", .least = 1.0, .most = 16.0 };
	const action_row rows [ ] = {
		{
			.name = "bone_create",
			.title = "Create bone",
			.description = "Makes a 2D bone: an entity with a bone_2d whose place, turn and length start as its rest pose, under a parent when given. It is selected and is one step.",
			.menu = "Entity/Animation/Bone",
			.keywords = "bone skeleton rig joint 2d animation",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = rigging_bone_create,
			.arguments = {
				{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity or bone to make it under, as @id; none for the top", .fallback = "none" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units from its parent", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units from its parent", .fallback = "0" },
				{ .name = "angle", .kind = argument_kind::NUMBER, .tip = "Its turn from its parent, in radians; 0 points it along its parent's x", .fallback = "0" },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long it is, in units", .fallback = "1" },
				{ .name = "name", .tip = "Its name", .fallback = "Bone" }
			}
		},
		{
			.name = "skin_bind",
			.title = "Bind skin",
			.description = "Binds a sprite to bones at the pose they are in, so it bends with them: its picture becomes a grid of points, each leaning on up to four of the bones by their distance. One bone moves it whole. It is one step.",
			.menu = "Component/Character/Bind skin",
			.keywords = "skin bind bones weights mesh deform rig attach",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = rigging_skin_bind,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the sprite_2d, as @id", .required = true },
				{ .name = "bones", .tip = "The bones it follows, 1 to 8, as @id separated by spaces", .required = true },
				{ .name = "columns", .kind = argument_kind::WHOLE, .tip = "How many cells across the sprite's mesh is cut into, 1 to 64; a mesh of its own is kept when left out", .fallback = "1", .least = 1.0, .most = 64.0 },
				{ .name = "rows", .kind = argument_kind::WHOLE, .tip = "How many cells up the sprite's mesh is cut into, 1 to 64", .fallback = "1", .least = 1.0, .most = 64.0 },
				falloff
			}
		},
		{
			.name = "skin_weights_auto",
			.title = "Automatic weights",
			.description = "Binds a skin again at the pose its bones are in and gives every point of its mesh weights from its distance to each bone, the nearest four kept. It is one step.",
			.menu = "Component/Character/Automatic weights",
			.keywords = "skin weights automatic auto distance falloff bones mesh",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = rigging_weights_auto,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the skin_2d, as @id", .required = true },
				{ .name = "columns", .kind = argument_kind::WHOLE, .tip = "How many cells across the mesh is cut into, 1 to 64; 0 keeps the skin's own", .fallback = "0", .least = 0.0, .most = 64.0 },
				{ .name = "rows", .kind = argument_kind::WHOLE, .tip = "How many cells up the mesh is cut into, 1 to 64; 0 keeps the skin's own", .fallback = "0", .least = 0.0, .most = 64.0 },
				falloff
			}
		},
		{
			.name = "ik_create",
			.title = "Add IK",
			.description = "Makes a bone reach for a target with an ik_2d: a two-bone solver for limbs or a CCD solver for longer chains, solved on every tick and in the editor. Without a target it makes one at the bone's tip, beside the chain, and selects it. It is one step.",
			.menu = "Component/Limbs/Add IK",
			.keywords = "ik inverse kinematics reach target limb chain ccd two bone",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = rigging_ik_create,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The bone whose tip reaches, as @id", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "two_bone bends the bone and its parent like a limb; ccd turns a chain of bones one after another until the tip reaches", .fallback = "two_bone", .choices = "two_bone ccd" },
				{ .name = "chain", .kind = argument_kind::WHOLE, .tip = "For ccd, how many bones from this one up the chain turn, 1 to 16", .fallback = "2", .least = 1.0, .most = 16.0 },
				{ .name = "target", .kind = argument_kind::ENTITY, .tip = "The entity it reaches for, as @id; none makes one at the bone's tip", .fallback = "none" }
			}
		},
		{
			.name = "bones_rest",
			.title = "Rest pose",
			.description = "Puts a bone and every bone under it back in its rest pose. It is one step.",
			.menu = "Entity/Animation/Rest pose",
			.keywords = "bones rest pose reset setup bind skeleton",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = rigging_rest,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "A bone, or the entity holding the bones, as @id", .required = true } }
		}
	};

	actions_rows ( registry, rows );

}

double workshop::rigging_number ( const action_values& given, const char* name, double fallback ) {

	const char* value = given.get ( name );
	double read = fallback;

	if ( !value || !value [ 0 ] || !stock::scan_real ( value, stock::length ( value ), read ).fine )
		return fallback;

	return read;

}

bool workshop::rigging_ids ( const char* list, stock::list < uint64_t >& out ) {

	stock::text all ( list ? list : "" );
	int32_t at = 0;

	out.clear ( );

	while ( at < all.size ( ) ) {

		while ( at < all.size ( ) && ( all [ at ] == ' ' || all [ at ] == ',' ) )
			at++;

		int32_t end = at;

		while ( end < all.size ( ) && all [ end ] != ' ' && all [ end ] != ',' )
			end++;

		if ( end == at )
			break;

		uint64_t id = actions_id ( all.part ( at, end - at ).get ( ) );

		if ( !id )
			return false;

		out.push ( id );
		at = end;

	}

	return !out.empty ( );

}

world::entity workshop::rigging_entity ( action_context& at, const action_values& given, const char* name, uint64_t& id, action_result& out ) {

	id = actions_id ( given.get ( name ) );

	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) )
		out.message = stock::text ( "there is no entity with that id in the document" );

	return one;

}

bool workshop::rigging_bone_make ( document& doc, uint64_t parent, const char* name, double x, double y, double angle, double length, uint64_t& id ) {

	id = journal_create ( doc );

	entity_filler made ( doc, id );

	if ( !made.text ( "name.value", stock::text ( name ? name : "Bone" ) ).fine )
		return false;

	world::entity holder = parent ? journal_entity ( doc, parent ) : world::entity ( );
	const world::entity* children = nullptr;
	int32_t order = holder.valid ( ) ? world::hierarchy_children ( *doc.in, holder, children ) : 0;

	if ( parent && !made.under ( parent, order ).fine )
		return false;

	made.place ( "position.value", x, y, 0.0 ).real ( "rotation_2d.angle", angle );
	made.real ( "bone_2d.length", stock::max ( length, 0.0 ) ).pair ( "bone_2d.rest_position", x, y ).real ( "bone_2d.rest_angle", angle );

	return made.fine;

}

bool workshop::rigging_bone_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t parent = actions_id ( given.get ( "parent" ) );
	uint64_t id = 0;
	const char* name = given.get ( "name" );

	if ( parent && !journal_entity ( *at.doc, parent ).valid ( ) ) {

		out.message = stock::text ( "there is no parent with that id in the document" );

		return false;

	}

	if ( !rigging_bone_make ( *at.doc, parent, name && name [ 0 ] ? name : "Bone", rigging_number ( given, "x", 0.0 ), rigging_number ( given, "y", 0.0 ), rigging_number ( given, "angle", 0.0 ), rigging_number ( given, "length", 1.0 ), id ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( "made bone " ).add ( name && name [ 0 ] ? name : "Bone" ).take ( );

	return true;

}

bool workshop::rigging_weights_make ( document& doc, uint64_t id, uint32_t columns, uint32_t rows, int64_t falloff, stock::text& why ) {

	world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, id );
	stock::list < animation::skin_vertex > weights;

	animation::skin_data had;

	if ( !animation::skins_read ( in, one, had, why ) || !animation::weights_auto ( in, one, columns, rows, static_cast < float > ( falloff ), weights, why ) )
		return false;

	bool kept = columns == 0 ? animation::skins_weights_keep ( in, one, had, weights ) : animation::skins_weights_write ( in, one, columns, rows, weights );

	if ( !kept ) {

		why = stock::text ( "the weights could not be stored" );

		return false;

	}

	return true;

}

bool workshop::rigging_shapes_carry ( document& doc, uint64_t id, const animation::skin_data& had, stock::text& why ) {

	world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, id );
	animation::mold_data shapes;
	animation::skin_data skin;
	animation::web before;

	if ( !animation::molds_is ( in, one ) )
		return true;

	if ( !animation::molds_read ( in, one, shapes, why ) || !animation::skins_read ( in, one, skin, why ) )
		return false;

	if ( shapes.shapes.empty ( ) || ( !had.own && !skin.own ) )
		return true;

	stock::text was = journal_capture ( in, one, in.types.morph_2d );

	animation::skins_web ( in, one, had, before );
	animation::molds_carry ( shapes, before, skin );

	if ( !animation::molds_write ( in, one, shapes ) ) {

		why = stock::text ( "the shapes could not be stored" );

		return false;

	}

	journal_record ( doc, id, in.types.morph_2d, was, "Carry shapes" );

	return true;

}

bool workshop::rigging_skin_bind ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	stock::list < uint64_t > ids;
	world::entity bones [ RIGGING_BONES_MOST ];
	world::world& in = *at.doc->in;
	stock::text why;

	if ( !one.valid ( ) )
		return false;

	if ( in.types.sprite_2d < 0 || !world::world_has ( in, one, in.types.sprite_2d ) ) {

		out.message = stock::text ( "the entity has no sprite_2d to bind" );

		return false;

	}

	if ( !rigging_ids ( given.get ( "bones" ), ids ) || ids.count ( ) > RIGGING_BONES_MOST ) {

		out.message = stock::text ( "bones are 1 to 8 entities written as @id, separated by spaces" );

		return false;

	}

	for ( int32_t i = 0; i < ids.count ( ); i++ ) {

		bones [ i ] = journal_entity ( *at.doc, ids [ i ] );

		if ( !animation::bones_is ( in, bones [ i ] ) ) {

			out.message = stock::writer ( ).letter ( '@' ).natural ( ids [ i ] ).add ( " is not a bone" ).take ( );

			return false;

		}

	}

	uint32_t columns = static_cast < uint32_t > ( rigging_number ( given, "columns", 1.0 ) );
	uint32_t rows = static_cast < uint32_t > ( rigging_number ( given, "rows", 1.0 ) );
	animation::skin_data had;

	if ( animation::skins_is ( in, one ) )
		animation::skins_read ( in, one, had, why );

	if ( had.own && !given.has ( "columns" ) && !given.has ( "rows" ) ) {

		columns = 0;
		rows = 0;

	}

	stock::text before = journal_capture ( in, one, in.types.skin_2d );

	if ( !animation::skins_bind ( in, one, bones, ids.count ( ), why ) || !rigging_weights_make ( *at.doc, id, columns, rows, static_cast < int64_t > ( rigging_number ( given, "falloff", RIGGING_FALLOFF ) ), why ) ) {

		stock::text ignored;

		if ( before.empty ( ) )
			world::world_remove ( in, one, in.types.skin_2d );
		else
			world::scene_apply ( in, journal_home ( *at.doc, id ), before.get ( ), before.size ( ), ignored );

		out.message = why;

		return false;

	}

	journal_record ( *at.doc, id, in.types.skin_2d, before, "Bind skin" );

	if ( columns != 0 && !rigging_shapes_carry ( *at.doc, id, had, out.message ) )
		return false;

	if ( columns == 0 )
		out.message = stock::writer ( ).add ( "bound " ).add ( naming_title ( in, one ) ).add ( " to " ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " bone" : " bones" ).add ( " on its own mesh of " ).number ( animation::skins_count ( had ) ).add ( " points" ).take ( );
	else
		out.message = stock::writer ( ).add ( "bound " ).add ( naming_title ( in, one ) ).add ( " to " ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " bone" : " bones" ).add ( " on a " ).natural ( columns ).add ( " by " ).natural ( rows ).add ( " mesh" ).take ( );

	return true;

}

bool workshop::rigging_weights_auto ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	world::world& in = *at.doc->in;
	animation::skin_data data;
	world::entity bones [ RIGGING_BONES_MOST ];
	int32_t count = 0;
	stock::text why;

	if ( !one.valid ( ) )
		return false;

	if ( !animation::skins_is ( in, one ) ) {

		out.message = stock::text ( "the entity has no skin_2d; bind it to bones first" );

		return false;

	}

	animation::skins_read ( in, one, data, why );

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		if ( data.bones [ s ].valid ( ) )
			bones [ count++ ] = data.bones [ s ];

	uint32_t columns = static_cast < uint32_t > ( rigging_number ( given, "columns", 0.0 ) );
	uint32_t rows = static_cast < uint32_t > ( rigging_number ( given, "rows", 0.0 ) );
	lathe::skin_2d had;

	world::cells_read ( in, one, in.types.skin_2d, had );

	bool kept = data.own && columns == 0 && rows == 0;

	columns = kept || columns ? columns : stock::clamp < uint32_t > ( had.columns, 1u, SKINS_GRID_MOST );
	rows = kept || rows ? rows : stock::clamp < uint32_t > ( had.rows, 1u, SKINS_GRID_MOST );

	stock::text before = journal_capture ( in, one, in.types.skin_2d );

	if ( count == 0 || !animation::skins_bind ( in, one, bones, count, why ) || !rigging_weights_make ( *at.doc, id, columns, rows, static_cast < int64_t > ( rigging_number ( given, "falloff", RIGGING_FALLOFF ) ), why ) ) {

		stock::text ignored;

		world::scene_apply ( in, journal_home ( *at.doc, id ), before.get ( ), before.size ( ), ignored );
		out.message = count == 0 ? stock::text ( "the skin follows no bones; bind it to some first" ) : why;

		return false;

	}

	journal_record ( *at.doc, id, in.types.skin_2d, before, "Automatic weights" );

	if ( !kept && !rigging_shapes_carry ( *at.doc, id, data, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "weighted " ).number ( kept ? animation::skins_count ( data ) : animation::skins_vertex_count ( columns, rows ) ).add ( " points of " ).add ( naming_title ( in, one ) ).add ( " across " ).number ( count ).add ( count == 1 ? " bone" : " bones" ).take ( );

	return true;

}

bool workshop::rigging_ik_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity bone = rigging_entity ( at, given, "id", id, out );
	uint64_t target = actions_id ( given.get ( "target" ) );
	const char* kind = given.get ( "kind" );
	bool ccd = kind && stock::equal ( kind, "ccd" );
	int64_t chain = static_cast < int64_t > ( rigging_number ( given, "chain", 2.0 ) );

	if ( !bone.valid ( ) )
		return false;

	world::world& in = *at.doc->in;

	if ( !animation::bones_is ( in, bone ) ) {

		out.message = stock::text ( "the entity is not a bone" );

		return false;

	}

	if ( target && ( !journal_entity ( *at.doc, target ).valid ( ) || target == id ) ) {

		out.message = stock::text ( "the target must be another entity in the scene" );

		return false;

	}

	if ( !target ) {

		world::entity root = bone;
		int32_t steps = ccd ? static_cast < int32_t > ( chain ) - 1 : 1;

		for ( int32_t i = 0; i < steps && animation::bones_parent ( in, root ).valid ( ); i++ )
			root = animation::bones_parent ( in, root );

		world::entity holder = world::hierarchy_parent ( in, root );
		double tip_x = 0.0;
		double tip_y = 0.0;
		double local_x = 0.0;
		double local_y = 0.0;
		animation::affine_2d back;

		animation::bones_tip ( in, bone, tip_x, tip_y );
		local_x = tip_x;
		local_y = tip_y;

		if ( holder.valid ( ) && animation::affine_invert ( animation::affine_placed ( world::transforms_world ( in, holder ) ), back ) )
			animation::affine_point ( back, tip_x, tip_y, local_x, local_y );

		const world::entity* children = nullptr;
		int32_t order = holder.valid ( ) ? world::hierarchy_children ( in, holder, children ) : 0;

		target = journal_create ( *at.doc );

		entity_filler made ( *at.doc, target );

		made.text ( "name.value", stock::writer ( ).add ( naming_title ( in, bone ) ).add ( " target" ).take ( ) );

		if ( holder.valid ( ) )
			made.under ( world::scene_key ( in, holder ), order );

		if ( !made.place ( "position.value", local_x, local_y, 0.0 ).fine ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	if ( !entity_filler ( *at.doc, id ).link ( "ik_2d.target", target ).set ( "ik_2d.kind", ccd ? "1" : "0" ).number ( "ik_2d.chain", ccd ? chain : 2 ).fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( target ).take ( );
	out.message = stock::writer ( ).add ( naming_title ( in, bone ) ).add ( ccd ? " reaches with CCD for " : " reaches as a limb for " ).add ( naming_title ( in, journal_entity ( *at.doc, target ) ) ).take ( );

	return true;

}

bool workshop::rigging_rest ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	stock::list < world::entity > bones;
	world::world& in = *at.doc->in;

	if ( !one.valid ( ) )
		return false;

	animation::bones_under ( in, one, bones );

	if ( bones.empty ( ) ) {

		out.message = stock::text ( "there are no bones there" );

		return false;

	}

	for ( world::entity bone : bones ) {

		animation::bone_shape shape;
		uint64_t key = world::scene_key ( in, bone );
		lathe::position at_rest;
		entity_filler made ( *at.doc, key );

		animation::bones_read ( in, bone, shape );
		world::cells_read ( in, bone, in.types.position, at_rest );
		made.place ( "position.value", { shape.rest_position [ 0 ], shape.rest_position [ 1 ], static_cast < float > ( at_rest.value.z ) } );
		made.real ( "rotation_2d.angle", shape.rest_angle ).place ( "scale.value", { shape.rest_scale [ 0 ], shape.rest_scale [ 1 ], 1.0f } );

		if ( !made.fine ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	out.message = stock::writer ( ).add ( "put " ).number ( bones.count ( ) ).add ( bones.count ( ) == 1 ? " bone" : " bones" ).add ( " back at rest" ).take ( );

	return true;

}