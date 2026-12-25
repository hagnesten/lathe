#include "workshop/hairs/hairs.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/characters/characters.h"
#include "play/draping/draping.h"
#include "workshop/journal/journal.h"
#include "world/cells/cells.h"
#include "stock/strings/writer/writer.h"

void workshop::hairs_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "hair_add",
			.title = "Add hair",
			.description = "Grows hair on the ball or model an entity shows. On a character it makes an entity below it whose hair the head carries. With no entity it makes a ball with hair.",
			.menu = "Entity/Animation/Hair",
			.keywords = "physics hair fur strands locks head grass bristles ponytail wig",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = hairs_add,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to grow it on, as @id" }
			}
		}
	};

	actions_rows ( registry, rows );

}

stock::text workshop::hairs_joint ( const world::world& in, world::entity character ) {

	const animation::shelf_model* model = play::characters_model ( in, character );

	for ( int32_t i = 0; model && !model->failed && i < model->bones.joints.count ( ); i++ ) {

		const stock::text& said = model->bones.joints [ i ].name;
		stock::writer low;

		for ( int32_t c = 0; c < said.size ( ); c++ )
			low.letter ( stock::lower ( said [ c ] ) );

		stock::text name = low.get ( );

		if ( name == "head" || name.ends ( ":head" ) || name.ends ( "_head" ) )
			return said;

	}

	return stock::text ( );

}

bool workshop::hairs_add ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	bool fine = true;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	auto set = [ & ] ( const char* field, const char* value ) {

		fine = fine && journal_set ( *at.doc, id, field, value );

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && play::draping_soft ( in, one ) )
		return refuse ( "the entity is already cloth, a soft body or hair" );

	if ( !id ) {

		id = journal_create ( *at.doc );
		set ( "name.value", "\"Hair\"" );
		set ( "position.value", "0 1.5 0" );
		set ( "scale.value", HAIRS_HEAD );
		set ( "mesh_3d.shape", stock::writer ( ).number ( lathe::MESH_3D_SPHERE ).get ( ) );
		set ( "collider_3d.shape", stock::writer ( ).number ( TYPES_COLLIDER_SPHERE ).get ( ) );
		set ( "hair_3d.joint", "\"\"" );

	} else if ( world::world_has ( in, one, in.types.skeleton_3d ) ) {

		stock::text joint = hairs_joint ( in, one );
		uint64_t character = id;

		if ( joint.empty ( ) )
			return refuse ( "the character has no joint named head; add a hair_3d to an entity below it and name its joint" );

		id = journal_create ( *at.doc );
		set ( "name.value", "\"Hair\"" );
		set ( "position.value", "0 0.1 0" );
		set ( "hair_3d.size", HAIRS_HEAD );
		set ( "hair_3d.joint", actions_quoted ( joint ).get ( ) );
		fine = fine && journal_move ( *at.doc, id, character, 0 );

	} else if ( world::world_has ( in, one, in.types.model_3d ) ) {

		lathe::model_3d shown;

		world::cells_read ( in, one, in.types.model_3d, shown );
		set ( "hair_3d.model", actions_quoted ( stock::text ( world::cells_text ( in, shown.path ) ) ).get ( ) );

	} else {

		lathe::mesh_3d shown;

		if ( !world::cells_read ( in, one, in.types.mesh_3d, shown ) || shown.shape != lathe::MESH_3D_SPHERE )
			return refuse ( "the entity shows no ball or model to grow hair on" );

		set ( "hair_3d.joint", "\"\"" );

	}

	if ( !fine )
		return refuse ( at.doc->problem.get ( ) );

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "its bend and hold say how stiff it is" );

	return true;

}