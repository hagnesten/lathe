#include "workshop/rigging/rigging.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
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

	action_definition made;
	stock::text why;
	action_argument columns = actions_argument ( "columns", argument_kind::WHOLE, "How many cells across the sprite's mesh is cut into, 1 to 64", false, "1" );
	action_argument rows = actions_argument ( "rows", argument_kind::WHOLE, "How many cells up the sprite's mesh is cut into, 1 to 64", false, "1" );
	action_argument falloff = actions_argument ( "falloff", argument_kind::WHOLE, "How fast a bone's pull fades with distance: each point leans on a bone by one over its distance to the power of this, 1 to 16", false, "4" );

	columns.least = 1.0;
	columns.most = 64.0;
	rows.least = 1.0;
	rows.most = 64.0;
	falloff.least = 1.0;
	falloff.most = 16.0;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity or bone to make it under, as @id; none for the top", false, "none" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across, in units from its parent", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where up, in units from its parent", false, "0" ) );
	made.arguments.push ( actions_argument ( "angle", argument_kind::NUMBER, "Its turn from its parent, in radians; 0 points it along its parent's x", false, "0" ) );
	made.arguments.push ( actions_argument ( "length", argument_kind::NUMBER, "How long it is, in units", false, "1" ) );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "Its name", false, "Bone" ) );
	made.name = stock::text ( "bone_create" );
	made.title = stock::text ( "Create bone" );
	made.description = stock::text ( "Makes a 2D bone: an entity with a bone_2d whose place, turn and length start as its rest pose, under a parent when given. It is selected and is one step." );
	made.menu = stock::text ( "Entity/Bone" );
	made.keywords = stock::text ( "bone skeleton rig joint 2d animation" );
	made.run = rigging_bone_create;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with the sprite_2d, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "bones", argument_kind::TEXT, "The bones it follows, 1 to 8, as @id separated by spaces", true, nullptr ) );
	made.arguments.push ( columns );
	made.arguments.push ( rows );
	made.arguments.push ( falloff );
	made.name = stock::text ( "skin_bind" );
	made.title = stock::text ( "Bind skin" );
	made.description = stock::text ( "Binds a sprite to bones at the pose they are in, so it bends with them: its picture becomes a grid of points, each leaning on up to four of the bones by their distance. One bone moves it whole. It is one step." );
	made.menu = stock::text ( "Component/Bind skin" );
	made.keywords = stock::text ( "skin bind bones weights mesh deform rig attach" );
	made.run = rigging_skin_bind;
	actions_register ( registry, made, why );

	columns.fallback = stock::text ( "0" );
	rows.fallback = stock::text ( "0" );
	columns.least = 0.0;
	rows.least = 0.0;
	columns.tip = stock::text ( "How many cells across the mesh is cut into, 1 to 64; 0 keeps the skin's own" );
	rows.tip = stock::text ( "How many cells up the mesh is cut into, 1 to 64; 0 keeps the skin's own" );
	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with the skin_2d, as @id", true, nullptr ) );
	made.arguments.push ( columns );
	made.arguments.push ( rows );
	made.arguments.push ( falloff );
	made.name = stock::text ( "skin_weights_auto" );
	made.title = stock::text ( "Automatic weights" );
	made.description = stock::text ( "Binds a skin again at the pose its bones are in and gives every point of its mesh weights from its distance to each bone, the nearest four kept. It is one step." );
	made.menu = stock::text ( "Component/Automatic weights" );
	made.keywords = stock::text ( "skin weights automatic auto distance falloff bones mesh" );
	made.run = rigging_weights_auto;
	actions_register ( registry, made, why );

	action_argument kind = actions_argument ( "kind", argument_kind::CHOICE, "two_bone bends the bone and its parent like a limb; ccd turns a chain of bones one after another until the tip reaches", false, "two_bone" );
	action_argument chain = actions_argument ( "chain", argument_kind::WHOLE, "For ccd, how many bones from this one up the chain turn, 1 to 16", false, "2" );

	kind.choices.push ( stock::text ( "two_bone" ) );
	kind.choices.push ( stock::text ( "ccd" ) );
	chain.least = 1.0;
	chain.most = 16.0;
	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The bone whose tip reaches, as @id", true, nullptr ) );
	made.arguments.push ( kind );
	made.arguments.push ( chain );
	made.arguments.push ( actions_argument ( "target", argument_kind::ENTITY, "The entity it reaches for, as @id; none makes one at the bone's tip", false, "none" ) );
	made.name = stock::text ( "ik_create" );
	made.title = stock::text ( "Add IK" );
	made.description = stock::text ( "Makes a bone reach for a target with an ik_2d: a two-bone solver for limbs or a CCD solver for longer chains, solved on every tick and in the editor. Without a target it makes one at the bone's tip, beside the chain, and selects it. It is one step." );
	made.menu = stock::text ( "Component/Add IK" );
	made.keywords = stock::text ( "ik inverse kinematics reach target limb chain ccd two bone" );
	made.run = rigging_ik_create;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "A bone, or the entity holding the bones, as @id", true, nullptr ) );
	made.name = stock::text ( "bones_rest" );
	made.title = stock::text ( "Rest pose" );
	made.description = stock::text ( "Puts a bone and every bone under it back in its rest pose. It is one step." );
	made.menu = stock::text ( "Entity/Rest pose" );
	made.keywords = stock::text ( "bones rest pose reset setup bind skeleton" );
	made.run = rigging_rest;
	actions_register ( registry, made, why );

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

	stock::writer place;
	stock::writer turn;
	stock::writer span;
	stock::writer rest;

	id = journal_create ( doc );
	place.real ( x ).letter ( ' ' ).real ( y ).add ( " 0" );
	turn.real ( angle );
	span.real ( stock::max ( length, 0.0 ) );
	rest.real ( x ).letter ( ' ' ).real ( y );

	if ( !journal_set ( doc, id, "name.value", actions_quoted ( stock::text ( name ? name : "Bone" ) ).get ( ) ) )
		return false;

	world::entity holder = parent ? journal_entity ( doc, parent ) : world::entity ( );
	const world::entity* children = nullptr;
	int32_t order = holder.valid ( ) ? world::hierarchy_children ( *doc.in, holder, children ) : 0;

	if ( parent && !journal_move ( doc, id, parent, order ) )
		return false;

	return journal_set ( doc, id, "position.value", place.get ( ) ) && journal_set ( doc, id, "rotation_2d.angle", turn.get ( ) ) && journal_set ( doc, id, "bone_2d.length", span.get ( ) ) && journal_set ( doc, id, "bone_2d.rest_position", rest.get ( ) ) && journal_set ( doc, id, "bone_2d.rest_angle", turn.get ( ) );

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

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made bone " ).add ( name && name [ 0 ] ? name : "Bone" ).get ( ) );

	return true;

}

bool workshop::rigging_weights_make ( document& doc, uint64_t id, uint32_t columns, uint32_t rows, int64_t falloff, stock::text& why ) {

	world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, id );
	stock::list < animation::skin_vertex > weights;

	if ( !animation::weights_auto ( in, one, columns, rows, static_cast < float > ( falloff ), weights, why ) )
		return false;

	if ( !animation::skins_weights_write ( in, one, columns, rows, weights ) ) {

		why = stock::text ( "the weights could not be stored" );

		return false;

	}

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

			out.message = stock::text ( stock::writer ( ).letter ( '@' ).natural ( ids [ i ] ).add ( " is not a bone" ).get ( ) );

			return false;

		}

	}

	uint32_t columns = static_cast < uint32_t > ( rigging_number ( given, "columns", 1.0 ) );
	uint32_t rows = static_cast < uint32_t > ( rigging_number ( given, "rows", 1.0 ) );
	stock::text before = journal_capture ( in, one, in.types.skin_2d );

	if ( !animation::skins_bind ( in, one, bones, ids.count ( ), why ) || !rigging_weights_make ( *at.doc, id, columns, rows, static_cast < int64_t > ( rigging_number ( given, "falloff", RIGGING_FALLOFF ) ), why ) ) {

		stock::text ignored;

		if ( before.empty ( ) )
			world::world_remove ( in, one, in.types.skin_2d );
		else
			world::scene_apply ( in, at.doc->scene, before.get ( ), before.size ( ), ignored );

		out.message = why;

		return false;

	}

	journal_record ( *at.doc, id, in.types.skin_2d, before, "Bind skin" );
	out.message = stock::text ( stock::writer ( ).add ( "bound " ).add ( naming_title ( in, one ) ).add ( " to " ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " bone" : " bones" ).add ( " on a " ).natural ( columns ).add ( " by " ).natural ( rows ).add ( " mesh" ).get ( ) );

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
	const uint8_t* cell = world::world_read ( in, one, in.types.skin_2d );
	uint32_t had [ 2 ] = { 1, 1 };

	stock::bytes_copy ( had, cell + 80, 8 );
	columns = columns ? columns : stock::clamp < uint32_t > ( had [ 0 ], 1u, SKINS_GRID_MOST );
	rows = rows ? rows : stock::clamp < uint32_t > ( had [ 1 ], 1u, SKINS_GRID_MOST );

	stock::text before = journal_capture ( in, one, in.types.skin_2d );

	if ( count == 0 || !animation::skins_bind ( in, one, bones, count, why ) || !rigging_weights_make ( *at.doc, id, columns, rows, static_cast < int64_t > ( rigging_number ( given, "falloff", RIGGING_FALLOFF ) ), why ) ) {

		stock::text ignored;

		world::scene_apply ( in, at.doc->scene, before.get ( ), before.size ( ), ignored );
		out.message = count == 0 ? stock::text ( "the skin follows no bones; bind it to some first" ) : why;

		return false;

	}

	journal_record ( *at.doc, id, in.types.skin_2d, before, "Automatic weights" );
	out.message = stock::text ( stock::writer ( ).add ( "weighted " ).number ( animation::skins_vertex_count ( columns, rows ) ).add ( " points of " ).add ( naming_title ( in, one ) ).add ( " across " ).number ( count ).add ( count == 1 ? " bone" : " bones" ).get ( ) );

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
		stock::writer place;
		stock::writer named;

		place.real ( local_x ).letter ( ' ' ).real ( local_y ).add ( " 0" );
		named.add ( naming_title ( in, bone ) ).add ( " target" );
		target = journal_create ( *at.doc );

		if ( !journal_set ( *at.doc, target, "name.value", actions_quoted ( stock::text ( named.get ( ) ) ).get ( ) ) || ( holder.valid ( ) && !journal_move ( *at.doc, target, world::scene_key ( in, holder ), order ) ) || !journal_set ( *at.doc, target, "position.value", place.get ( ) ) ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	stock::writer link;
	stock::writer length;

	link.letter ( '@' ).natural ( target );
	length.number ( ccd ? chain : 2 );

	if ( !journal_set ( *at.doc, id, "ik_2d.target", link.get ( ) ) || !journal_set ( *at.doc, id, "ik_2d.kind", ccd ? "1" : "0" ) || !journal_set ( *at.doc, id, "ik_2d.chain", length.get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( link.get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( naming_title ( in, bone ) ).add ( ccd ? " reaches with CCD for " : " reaches as a limb for " ).add ( naming_title ( in, journal_entity ( *at.doc, target ) ) ).get ( ) );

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
		float depth = 0.0f;
		stock::writer place;
		stock::writer turn;
		stock::writer size;

		animation::bones_read ( in, bone, shape );

		if ( world::world_has ( in, bone, in.types.position ) ) {

			double value [ 3 ] = { };

			stock::bytes_copy ( value, world::world_read ( in, bone, in.types.position ), 24 );
			depth = static_cast < float > ( value [ 2 ] );

		}

		place.real ( shape.rest_position [ 0 ] ).letter ( ' ' ).real ( shape.rest_position [ 1 ] ).letter ( ' ' ).real ( depth );
		turn.real ( shape.rest_angle );
		size.real ( shape.rest_scale [ 0 ] ).letter ( ' ' ).real ( shape.rest_scale [ 1 ] ).add ( " 1" );

		if ( !journal_set ( *at.doc, key, "position.value", place.get ( ) ) || !journal_set ( *at.doc, key, "rotation_2d.angle", turn.get ( ) ) || !journal_set ( *at.doc, key, "scale.value", size.get ( ) ) ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	out.message = stock::text ( stock::writer ( ).add ( "put " ).number ( bones.count ( ) ).add ( bones.count ( ) == 1 ? " bone" : " bones" ).add ( " back at rest" ).get ( ) );

	return true;

}