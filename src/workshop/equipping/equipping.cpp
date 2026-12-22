#include "workshop/equipping/equipping.h"
#include "play/drawing/drawing.h"
#include "play/forming/forming.h"
#include "world/store/store.h"
#include "workshop/journal/journal.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::equipping_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;

	action_argument kind_of_body = actions_argument ( "kind", argument_kind::CHOICE, "How the body moves: dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves", false, "dynamic" );

	kind_of_body.choices.push ( stock::text ( "dynamic" ) );
	kind_of_body.choices.push ( stock::text ( "kinematic" ) );
	kind_of_body.choices.push ( stock::text ( "static" ) );
	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to give a body, as @id", true, nullptr ) );
	made.arguments.push ( kind_of_body );
	made.name = stock::text ( "body_add" );
	made.title = stock::text ( "Add physics body" );
	made.description = stock::text ( "Gives an entity a rigid body and a collider fitted to what it shows: a box for a cube, a ball for a sphere, a cylinder, cone or capsule for those, a flat cylinder for a torus, a thin box for a card, a thin static box for a plane, a model's own triangles when it is static and a hull around it when it moves, and a box or a circle for a 2D shape. It is one step." );
	made.menu = stock::text ( "Entity/Physics body" );
	made.keywords = stock::text ( "physics rigid body collider collision gravity fall dynamic static kinematic" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.run = equipping_body;
	actions_register ( registry, made, why );

	const char* joints [ EQUIPPING_JOINT_KINDS ] = { "fixed", "hinge", "slider", "ball", "distance", "spring", "cone", "pull", "gear", "wheel", "per_axis" };
	action_argument kind_of_joint = actions_argument ( "kind", argument_kind::CHOICE, "What the joint leaves free: hinge turns about an axis, slider moves along one, ball turns every way, cone turns within a cone, wheel turns and springs, per_axis is set axis by axis, distance and spring hold a length, pull draws to a point, gear turns one joint with another, fixed leaves nothing", false, "hinge" );

	for ( const char* one : joints )
		kind_of_joint.choices.push ( stock::text ( one ) );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity whose body to join, as @id; for a gear, one that carries a hinge, wheel or slider", true, nullptr ) );
	made.arguments.push ( kind_of_joint );
	made.arguments.push ( actions_argument ( "to", argument_kind::ENTITY, "The entity to join it to, as @id; none for the world", false, "none" ) );
	made.name = stock::text ( "joint_add" );
	made.title = stock::text ( "Add joint" );
	made.description = stock::text ( "Joins an entity with a physics body to another or to the world, at the entity's center until the joint's anchor is moved. A gear is made as an entity of its own. A 2D body takes fixed, hinge, slider, distance, spring, gear and wheel. It is one step." );
	made.menu = stock::text ( "Entity/Joint" );
	made.keywords = stock::text ( "physics joint hinge door slider rope spring ball cone gear wheel motor limit connect attach" );
	made.run = equipping_joint;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity that walks, its origin at its feet, as @id; none to make one", false, "none" ) );
	made.name = stock::text ( "walker_add" );
	made.title = stock::text ( "Add walker" );
	made.description = stock::text ( "Makes an entity walk, jump, climb steps and stand on what carries it, as a capsule from its origin up. With no entity it makes one 1.8 meters tall, shown as a cylinder. It is one step." );
	made.menu = stock::text ( "Entity/Walker" );
	made.keywords = stock::text ( "physics walker player character move walk jump crouch steps slope feet capsule" );
	made.run = equipping_walker;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to throw, as @id", true, nullptr ) );
	made.name = stock::text ( "thrown_add" );
	made.title = stock::text ( "Add thrown object" );
	made.description = stock::text ( "Makes an entity fly, bounce, slide and come to rest as a ball that fits what it shows, thrown at the velocity set in the inspector. It is one step." );
	made.menu = stock::text ( "Entity/Thrown object" );
	made.keywords = stock::text ( "physics thrown throw grenade ball projectile arc bounce fly launch" );
	made.run = equipping_thrown;
	actions_register ( registry, made, why );

}

const char* workshop::equipping_model_of ( const world::world& in, world::entity one ) {

	world::store_handle handle;

	if ( in.types.model_3d < 0 || !world::world_has ( in, one, in.types.model_3d ) )
		return "";

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.model_3d ), 8 );

	return world::store_text ( in.data, handle );

}

bool workshop::equipping_body ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* kinds [ 3 ] = { "dynamic", "kinematic", "static" };
	const char* asked = given.get ( "kind" );
	int32_t kind = 0;

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	for ( int32_t i = 0; i < 3; i++ )
		if ( asked && stock::equal ( asked, kinds [ i ] ) )
			kind = i;

	const world::world& in = *at.doc->in;
	bool flat = ( in.types.shape_2d >= 0 && world::world_has ( in, one, in.types.shape_2d ) ) || ( in.types.position_2d >= 0 && world::world_has ( in, one, in.types.position_2d ) );
	stock::writer chosen;
	bool fine = true;

	chosen.number ( kind );

	if ( flat ) {

		uint32_t look = 0;

		if ( world::world_has ( in, one, in.types.shape_2d ) )
			stock::bytes_copy ( &look, world::world_read ( in, one, in.types.shape_2d ), 4 );

		fine = journal_set ( *at.doc, id, "rigid_body_2d.kind", chosen.get ( ) ) && journal_set ( *at.doc, id, "collider_2d.shape", look == lathe::SHAPE_2D_CIRCLE ? "1" : "0" );
		out.message = stock::text ( stock::writer ( ).add ( "gave it a " ).add ( kinds [ kind ] ).add ( look == lathe::SHAPE_2D_CIRCLE ? " 2D body with a circle collider" : " 2D body with a box collider" ).get ( ) );

	} else if ( equipping_model_of ( in, one ) [ 0 ] ) {

		bool still = kind == 2;
		play::forming_form form;

		if ( !play::forming_find ( equipping_model_of ( in, one ), { 1.0f, 1.0f, 1.0f }, !still, form ) ) {

			out.message = form.problem;

			return false;

		}

		fine = journal_set ( *at.doc, id, "rigid_body_3d.kind", chosen.get ( ) ) && journal_set ( *at.doc, id, "collider_3d.shape", still ? "5" : "6" );
		out.message = stock::text ( stock::writer ( ).add ( "gave it a " ).add ( kinds [ kind ] ).add ( still ? " body with its model's triangles as the collider" : " body with a hull around its model as the collider" ).get ( ) );

	} else {

		uint32_t look = lathe::MESH_3D_CUBE;
		const char* shapes [ 8 ] = { "0", "1", "0", "3", "4", "2", "3", "0" };
		const char* names [ 8 ] = { "box", "ball", "thin box", "cylinder", "cone", "capsule", "flat cylinder", "thin box" };

		if ( in.types.mesh_3d >= 0 && world::world_has ( in, one, in.types.mesh_3d ) )
			stock::bytes_copy ( &look, world::world_read ( in, one, in.types.mesh_3d ), 4 );

		if ( look > lathe::MESH_3D_CARD )
			look = lathe::MESH_3D_CUBE;

		if ( look == lathe::MESH_3D_PLANE ) {

			chosen.clear ( );
			chosen.number ( 2 );

		}

		fine = journal_set ( *at.doc, id, "rigid_body_3d.kind", chosen.get ( ) ) && journal_set ( *at.doc, id, "collider_3d.shape", shapes [ look ] );

		if ( fine && look == lathe::MESH_3D_PLANE )
			fine = journal_set ( *at.doc, id, "collider_3d.size", "1 0.02 1" ) && journal_set ( *at.doc, id, "collider_3d.center", "0 -0.01 0" );
		else if ( fine && look == lathe::MESH_3D_CAPSULE )
			fine = journal_set ( *at.doc, id, "collider_3d.radius", "0.25" );
		else if ( fine && look == lathe::MESH_3D_TORUS )
			fine = journal_set ( *at.doc, id, "collider_3d.height", "0.25" );
		else if ( fine && look == lathe::MESH_3D_CARD )
			fine = journal_set ( *at.doc, id, "collider_3d.size", "1 1 0.02" );

		out.message = stock::text ( stock::writer ( ).add ( "gave it a " ).add ( look == lathe::MESH_3D_PLANE ? "static" : kinds [ kind ] ).add ( " body with a " ).add ( names [ look ] ).add ( " collider" ).get ( ) );

	}

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );

	return true;

}

bool workshop::equipping_walker ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( id && !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( id && ( world::world_has ( in, one, in.types.walker ) || world::world_has ( in, one, in.types.rigid_body_3d ) || world::world_has ( in, one, in.types.rigid_body_2d ) ) ) {

		out.message = stock::text ( "the entity already walks or has a physics body, which would move it too" );

		return false;

	}

	bool fine = true;

	if ( !id ) {

		id = journal_create ( *at.doc );

		uint64_t look = journal_create ( *at.doc );

		fine = journal_set ( *at.doc, id, "name.value", "\"Walker\"" ) && journal_set ( *at.doc, id, "position.value", "0 0 0" );
		fine = fine && journal_set ( *at.doc, look, "name.value", "\"Body\"" ) && journal_set ( *at.doc, look, "position.value", "0 0.9 0" ) && journal_set ( *at.doc, look, "scale.value", "0.7 1.8 0.7" );
		fine = fine && journal_set ( *at.doc, look, "mesh_3d.shape", "3" ) && journal_set ( *at.doc, look, "mesh_3d.color", "0.82 0.82 0.84 1" ) && journal_move ( *at.doc, look, id, 0 );

	}

	if ( !fine || !journal_add ( *at.doc, id, "walker" ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "it walks when a system sets its wish" );

	return true;

}

bool workshop::equipping_thrown ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( world::world_has ( in, one, in.types.thrown ) || world::world_has ( in, one, in.types.rigid_body_3d ) || world::world_has ( in, one, in.types.rigid_body_2d ) ) {

		out.message = stock::text ( "the entity is already thrown or has a physics body, which would move it too" );

		return false;

	}

	stock::vector3 sizes = stock::abs ( play::drawing_place ( in, one ).scale );
	stock::writer radius;

	radius.fixed ( static_cast < double > ( stock::max ( stock::max ( sizes.x, sizes.y ), sizes.z ) ) * 0.5, 3 );

	if ( !journal_set ( *at.doc, id, "thrown.radius", radius.get ( ) ) || !journal_set ( *at.doc, id, "thrown.velocity", "4 5 0" ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "it is thrown as a ball of radius " ).add ( radius.get ( ) ).get ( ) );

	return true;

}

bool workshop::equipping_joint ( action_context& at, const action_values& given, action_result& out ) {

	const char* solid_words [ EQUIPPING_JOINT_KINDS ] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" };
	const char* flat_words [ EQUIPPING_JOINT_KINDS ] = { "0", "1", "2", nullptr, "3", "4", nullptr, nullptr, "5", "6", nullptr };
	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	uint64_t to = actions_id ( given.get ( "to" ) );
	world::entity one = journal_entity ( *at.doc, id );
	world::entity other = journal_entity ( *at.doc, to );
	const char* asked = given.get ( "kind" );
	int32_t kind = lathe::JOINT_HINGE;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	if ( !one.valid ( ) || ( to && !other.valid ( ) ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id == to )
		return refuse ( "a body cannot be joined to itself" );

	bool flat = world::world_has ( in, one, in.types.rigid_body_2d );

	if ( !flat && !world::world_has ( in, one, in.types.rigid_body_3d ) )
		return refuse ( "the entity has no physics body; add one first" );

	for ( int32_t i = 0; i < EQUIPPING_JOINT_KINDS; i++ )
		if ( asked && stock::equal ( asked, world::types_at ( in.types, in.types.joint_3d )->fields [ 2 ].names [ i ].get ( ) ) )
			kind = i;

	const char* word = flat ? flat_words [ kind ] : solid_words [ kind ];
	int32_t type = flat ? in.types.joint_2d : in.types.joint_3d;
	bool gear = kind == lathe::JOINT_GEAR;

	if ( !word )
		return refuse ( "a 2D joint is fixed, hinge, slider, distance, spring, gear or wheel" );

	if ( gear && ( !other.valid ( ) || !world::world_has ( in, one, type ) || !world::world_has ( in, other, type ) ) )
		return refuse ( "a gear joins two entities that each carry a hinge, wheel or slider" );

	if ( !gear && world::world_has ( in, one, type ) )
		return refuse ( "the entity already carries a joint" );

	uint64_t holder = gear ? journal_create ( *at.doc ) : id;
	stock::vector3d place = play::drawing_place ( in, one ).position;

	auto set = [ & ] ( const char* field, const char* value ) {

		return journal_set ( *at.doc, holder, stock::writer ( ).add ( flat ? "joint_2d." : "joint_3d." ).add ( field ).get ( ), value );

	};

	auto named = [ ] ( uint64_t which ) {

		return stock::text ( stock::writer ( ).letter ( '@' ).natural ( which ).get ( ) );

	};

	bool fine = ( !gear || ( journal_set ( *at.doc, holder, "name.value", "\"Gear\"" ) && set ( "body", named ( id ).get ( ) ) ) ) && set ( "kind", word );

	if ( fine && to )
		fine = set ( "to", named ( to ).get ( ) );

	if ( fine && !to && ( kind == lathe::JOINT_DISTANCE || kind == lathe::JOINT_SPRING || kind == lathe::JOINT_PULL ) ) {

		stock::writer above;

		above.fixed ( place.x, 3 ).letter ( ' ' ).fixed ( place.y + 1.0, 3 );

		if ( !flat )
			above.letter ( ' ' ).fixed ( place.z, 3 );

		fine = set ( "far_end", above.get ( ) );

	}

	if ( fine && kind == lathe::JOINT_WHEEL )
		fine = set ( "limited", "true" ) && set ( "lower", "-0.1" ) && set ( "upper", "0.1" ) && ( flat || ( set ( "axis", "0 0 1" ) && set ( "side", "0 1 0" ) ) );

	if ( fine && kind == lathe::JOINT_CONE )
		fine = set ( "swing", "30 30" );

	if ( fine && kind == lathe::JOINT_PER_AXIS )
		fine = journal_add ( *at.doc, holder, "joint_axes_3d" );

	if ( !fine )
		return false;

	out.value = named ( holder );
	out.message = stock::text ( stock::writer ( ).add ( "joined it with a " ).add ( asked ).add ( to ? " joint to the other body" : " joint to the world" ).get ( ) );

	return true;

}