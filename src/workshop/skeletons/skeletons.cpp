#include "workshop/skeletons/skeletons.h"
#include "workshop/rigging/rigging.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/affine/affine.h"
#include "animation/bones/bones.h"
#include "animation/skins/skins.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::skeletons_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument columns = actions_argument ( "columns", argument_kind::WHOLE, "How many cells across each part's mesh is cut into, 1 to 64", false, "1" );
	action_argument rows = actions_argument ( "rows", argument_kind::WHOLE, "How many cells up each part's mesh is cut into, 1 to 64", false, "1" );

	columns.least = 1.0;
	columns.most = 64.0;
	rows.least = 1.0;
	rows.most = 64.0;
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The character: an entity holding sprites, such as one entity_create_layers made, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "blend", argument_kind::TRUTH, "true also leans each part on its parent bone near the joint, by automatic weights, so joints bend smoothly; false moves each part whole with its own bone", false, "false" ) );
	made.arguments.push ( columns );
	made.arguments.push ( rows );
	made.name = stock::text ( "rig_create" );
	made.title = stock::text ( "Rig from layers" );
	made.description = stock::text ( "Adds a bone chain to a character made of sprites, such as layered art: one bone for each sprite from the joint where it meets the part it hangs from to its far end, the largest part at the root, held by a Skeleton entity under the character, and binds each sprite to its bone. It is one step." );
	made.menu = stock::text ( "Entity/Rig from layers" );
	made.keywords = stock::text ( "rig bones skeleton layers psd character auto chain bind skin" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.run = skeletons_create;
	actions_register ( registry, made, why );

}

void workshop::skeletons_sprites ( const world::world& in, world::entity root, stock::list < world::entity >& out ) {

	stock::list < world::entity > waiting;
	stock::list < int32_t > depths;

	out.clear ( );
	waiting.push ( root );
	depths.push ( 0 );

	while ( !waiting.empty ( ) ) {

		world::entity at = waiting.back ( );
		int32_t depth = depths.back ( );

		waiting.pop ( );
		depths.pop ( );

		if ( at != root && in.types.sprite_2d >= 0 && world::world_has ( in, at, in.types.sprite_2d ) && !animation::bones_is ( in, at ) )
			out.push ( at );

		if ( depth >= SKELETONS_DEPTH )
			continue;

		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, at, children );

		for ( int32_t i = count - 1; i >= 0; i-- ) {

			if ( !world::entities_alive ( in.entities, children [ i ] ) || world::hierarchy_parent ( in, children [ i ] ) != at )
				continue;

			waiting.push ( children [ i ] );
			depths.push ( depth + 1 );

		}

	}

}

animation::rig_part workshop::skeletons_part ( const world::world& in, world::entity sprite ) {

	animation::rig_part made;
	animation::affine_2d place = animation::affine_placed ( world::transforms_world ( in, sprite ) );
	float size [ 2 ] = { };
	float pivot [ 2 ] = { };

	animation::skins_sprite ( in, sprite, size, pivot );

	const double corners [ 4 ] [ 2 ] = { { -pivot [ 0 ] * size [ 0 ], -pivot [ 1 ] * size [ 1 ] }, { ( 1.0f - pivot [ 0 ] ) * size [ 0 ], -pivot [ 1 ] * size [ 1 ] }, { ( 1.0f - pivot [ 0 ] ) * size [ 0 ], ( 1.0f - pivot [ 1 ] ) * size [ 1 ] }, { -pivot [ 0 ] * size [ 0 ], ( 1.0f - pivot [ 1 ] ) * size [ 1 ] } };

	for ( int32_t c = 0; c < 4; c++ ) {

		double x = 0.0;
		double y = 0.0;

		animation::affine_point ( place, corners [ c ] [ 0 ], corners [ c ] [ 1 ], x, y );
		made.left = c == 0 ? x : stock::min ( made.left, x );
		made.right = c == 0 ? x : stock::max ( made.right, x );
		made.bottom = c == 0 ? y : stock::min ( made.bottom, y );
		made.top = c == 0 ? y : stock::max ( made.top, y );

	}

	return made;

}

stock::text workshop::skeletons_bone_name ( const world::world& in, world::entity sprite ) {

	const uint8_t* cell = in.types.name >= 0 ? world::world_read ( in, sprite, in.types.name ) : nullptr;
	world::store_handle handle;
	stock::writer named;

	if ( cell )
		stock::bytes_copy ( &handle, cell, 8 );

	const char* letters = cell ? world::store_text ( in.data, handle ) : "";

	if ( !letters || !letters [ 0 ] )
		return stock::text ( "Bone" );

	for ( int32_t i = 0; letters [ i ]; i++ )
		named.letter ( letters [ i ] == '/' ? '-' : letters [ i ] );

	return stock::text ( named.get ( ) );

}

bool workshop::skeletons_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity root = rigging_entity ( at, given, "id", id, out );
	stock::list < world::entity > existing;
	stock::list < world::entity > sprites;
	stock::list < animation::rig_part > parts;
	stock::list < uint64_t > sprite_ids;
	stock::list < uint64_t > bone_ids;
	stock::list < stock::text > names;

	if ( !root.valid ( ) )
		return false;

	world::world& in = *at.doc->in;

	animation::bones_under ( in, root, existing );

	if ( !existing.empty ( ) ) {

		out.message = stock::text ( "the character already has bones; undo or destroy them first" );

		return false;

	}

	skeletons_sprites ( in, root, sprites );

	if ( sprites.empty ( ) || sprites.count ( ) > RIGS_PARTS_MOST ) {

		out.message = stock::text ( sprites.empty ( ) ? "there are no sprites under it to rig" : "a rig has at most 256 parts" );

		return false;

	}

	for ( world::entity sprite : sprites ) {

		parts.push ( skeletons_part ( in, sprite ) );
		sprite_ids.push ( world::scene_key ( in, sprite ) );
		names.push ( skeletons_bone_name ( in, sprite ) );

	}

	animation::rigs_plan ( parts );
	bone_ids.fill ( parts.count ( ), 0 );

	const world::entity* children = nullptr;
	int32_t order = world::hierarchy_children ( in, root, children );
	uint64_t holder = journal_create ( *at.doc );

	if ( !journal_set ( *at.doc, holder, "name.value", "\"" SKELETONS_NAME "\"" ) || !journal_move ( *at.doc, holder, id, order ) || !journal_set ( *at.doc, holder, "position.value", "0 0 0" ) ) {

		out.message = at.doc->problem;

		return false;

	}

	for ( int32_t rank = 0; rank < parts.count ( ); rank++ ) {

		int32_t index = 0;

		while ( index < parts.count ( ) && parts [ index ].rank != rank )
			index++;

		const animation::rig_part& part = parts [ index ];
		uint64_t parent = part.parent < 0 ? holder : bone_ids [ part.parent ];
		world::entity above = journal_entity ( *at.doc, parent );
		animation::affine_2d frame = animation::affine_placed ( world::transforms_world ( in, above ) );
		animation::affine_2d back;
		double local_x = 0.0;
		double local_y = 0.0;
		double grow = stock::sqrt ( stock::abs ( static_cast < double > ( frame.m [ 0 ] * frame.m [ 3 ] - frame.m [ 2 ] * frame.m [ 1 ] ) ) );
		double turn = static_cast < double > ( stock::atan2 ( frame.m [ 1 ], frame.m [ 0 ] ) );

		if ( !animation::affine_invert ( frame, back ) || !( grow > 0.0 ) ) {

			out.message = stock::text ( "the character is scaled to nothing" );

			return false;

		}

		animation::affine_point ( back, part.joint_x, part.joint_y, local_x, local_y );

		double angle = part.angle - turn;
		const double half = 3.14159265358979323846;

		while ( angle > half )
			angle -= half * 2.0;

		while ( angle <= -half )
			angle += half * 2.0;

		if ( !rigging_bone_make ( *at.doc, parent, names [ index ].get ( ), local_x, local_y, angle, part.length / grow, bone_ids [ index ] ) ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	const char* blending = given.get ( "blend" );
	bool blend = blending && stock::equal ( blending, "true" );
	uint32_t columns = static_cast < uint32_t > ( rigging_number ( given, "columns", 1.0 ) );
	uint32_t rows = static_cast < uint32_t > ( rigging_number ( given, "rows", 1.0 ) );
	stock::text why;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		world::entity sprite = journal_entity ( *at.doc, sprite_ids [ i ] );
		world::entity bones [ 2 ];
		int32_t count = 0;

		bones [ count++ ] = journal_entity ( *at.doc, bone_ids [ i ] );

		if ( blend && parts [ i ].parent >= 0 )
			bones [ count++ ] = journal_entity ( *at.doc, bone_ids [ parts [ i ].parent ] );

		stock::text before = journal_capture ( in, sprite, in.types.skin_2d );

		if ( !animation::skins_bind ( in, sprite, bones, count, why ) || !rigging_weights_make ( *at.doc, sprite_ids [ i ], columns, rows, RIGGING_FALLOFF, why ) ) {

			out.message = why;

			return false;

		}

		journal_record ( *at.doc, sprite_ids [ i ], in.types.skin_2d, before, "Bind skin" );

	}

	int32_t first = 0;

	while ( first < parts.count ( ) && parts [ first ].rank != 0 )
		first++;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( bone_ids [ first ] ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "rigged " ).add ( naming_title ( in, root ) ).add ( " with " ).number ( parts.count ( ) ).add ( parts.count ( ) == 1 ? " bone, " : " bones, " ).add ( names [ first ] ).add ( " at the root" ).get ( ) );

	return true;

}