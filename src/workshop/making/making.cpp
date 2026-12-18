#include "workshop/making/making.h"
#include "workshop/journal/journal.h"
#include "stock/strings/writer/writer.h"

void workshop::making_register ( action_registry& registry ) {

	const char* kinds [ MAKING_KINDS ] = { "cube", "sphere", "plane", "cylinder", "cone", "camera", "light" };
	stock::list < action_argument > made_of;
	action_argument kind = actions_argument ( "kind", argument_kind::CHOICE, "What to make: a solid, a 3D camera or a sun", true, nullptr );
	action_definition made;
	stock::text why;

	for ( const char* one : kinds )
		kind.choices.push ( stock::text ( one ) );

	made_of.push ( kind );
	made_of.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_3d" );
	made.title = stock::text ( "Create 3D object" );
	made.description = stock::text ( "Makes a named entity ready for a 3D scene: a solid standing on the ground, a camera looking at the middle from above, or a sun shining down at a slant. It is selected and is one step." );
	made.menu = stock::text ( "Entity/3D object" );
	made.keywords = stock::text ( "cube sphere plane cylinder cone camera light sun mesh solid primitive add new" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.arguments = made_of;
	made.run = making_object;
	actions_register ( registry, made, why );

}

int32_t workshop::making_kind ( const char* name ) {

	const char* kinds [ MAKING_KINDS ] = { "cube", "sphere", "plane", "cylinder", "cone", "camera", "light" };

	for ( int32_t i = 0; i < MAKING_KINDS; i++ )
		if ( name && stock::equal ( name, kinds [ i ] ) )
			return i;

	return -1;

}

bool workshop::making_object ( action_context& at, const action_values& given, action_result& out ) {

	const char* titles [ MAKING_KINDS ] = { "\"Cube\"", "\"Sphere\"", "\"Plane\"", "\"Cylinder\"", "\"Cone\"", "\"Camera\"", "\"Sun\"" };
	int32_t kind = making_kind ( given.get ( "kind" ) );
	uint64_t parent = actions_id ( given.get ( "parent" ) );

	if ( kind < 0 ) {

		out.message = stock::text ( "the kind is cube, sphere, plane, cylinder, cone, camera or light" );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	bool fine = journal_set ( *at.doc, id, "name.value", titles [ kind ] );

	if ( kind < 5 ) {

		stock::writer shape;

		shape.number ( kind );
		fine = fine && journal_set ( *at.doc, id, "position.value", kind == 2 ? "0 0 0" : "0 0.5 0" ) && journal_set ( *at.doc, id, "mesh_3d.shape", shape.get ( ) ) && journal_set ( *at.doc, id, "mesh_3d.color", kind == 2 ? "0.45 0.47 0.5 1" : "0.82 0.82 0.84 1" );

		if ( kind == 2 )
			fine = fine && journal_set ( *at.doc, id, "scale.value", "10 1 10" );

	} else if ( kind == 5 ) {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 3 8" ) && journal_set ( *at.doc, id, "rotation.value", "-0.17 0 0 0.985" ) && journal_set ( *at.doc, id, "camera_3d.field_y", "60" );

	} else {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 6 0" ) && journal_set ( *at.doc, id, "rotation.value", "-0.4215 0.2223 0.1074 0.8721" ) && journal_set ( *at.doc, id, "light_3d.kind", "0" );

	}

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "created a " ).add ( given.get ( "kind" ) ).get ( ) );

	return true;

}