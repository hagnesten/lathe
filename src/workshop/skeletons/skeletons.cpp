#include "workshop/skeletons/skeletons.h"
#include "workshop/filling/filling.h"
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

	actions_row ( registry, {
		.name = "rig_create",
		.title = "Rig from layers",
		.description = "Adds a bone chain to a character made of sprites, such as layered art: one bone for each sprite from the joint where it meets the part it hangs from to its far end, the largest part at the root, held by a Skeleton entity under the character, and binds each sprite to its bone. It is one step.",
		.menu = "Entity/Animation/Rig from layers",
		.keywords = "rig bones skeleton layers psd character auto chain bind skin",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
		.run = skeletons_create,
		.arguments = {
			{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character: an entity holding sprites, such as one entity_create_layers made, as @id", .required = true },
			{ .name = "blend", .kind = argument_kind::TRUTH, .tip = "true also leans each part on its parent bone near the joint, by automatic weights, so joints bend smoothly; false moves each part whole with its own bone", .fallback = "false" },
			{ .name = "columns", .kind = argument_kind::WHOLE, .tip = "How many cells across each part's mesh is cut into, 1 to 64", .fallback = "1", .least = 1.0, .most = 64.0 },
			{ .name = "rows", .kind = argument_kind::WHOLE, .tip = "How many cells up each part's mesh is cut into, 1 to 64", .fallback = "1", .least = 1.0, .most = 64.0 }
		}
	} );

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

bool workshop::skeletons_bones ( document& doc, uint64_t holder, const stock::list < animation::rig_part >& parts, const stock::list < stock::text >& names, stock::list < uint64_t >& bone_ids, stock::text& why ) {

	for ( int32_t rank = 0; rank < parts.count ( ); rank++ ) {

		int32_t index = 0;

		while ( index < parts.count ( ) && parts [ index ].rank != rank )
			index++;

		const animation::rig_part& part = parts [ index ];
		uint64_t parent = part.parent < 0 ? holder : bone_ids [ part.parent ];
		world::entity above = journal_entity ( doc, parent );
		animation::affine_2d frame = animation::affine_placed ( world::transforms_world ( *doc.in, above ) );
		animation::affine_2d back;
		double local_x = 0.0;
		double local_y = 0.0;
		double grow = stock::sqrt ( stock::abs ( static_cast < double > ( frame.m [ 0 ] * frame.m [ 3 ] - frame.m [ 2 ] * frame.m [ 1 ] ) ) );
		double turn = static_cast < double > ( stock::atan2 ( frame.m [ 1 ], frame.m [ 0 ] ) );

		if ( !animation::affine_invert ( frame, back ) || !( grow > 0.0 ) ) {

			why = stock::text ( "the character is scaled to nothing" );

			return false;

		}

		animation::affine_point ( back, part.joint_x, part.joint_y, local_x, local_y );

		double angle = part.angle - turn;

		while ( angle > stock::pi )
			angle -= stock::pi * 2.0;

		while ( angle <= -stock::pi )
			angle += stock::pi * 2.0;

		if ( !rigging_bone_make ( doc, parent, names [ index ].get ( ), local_x, local_y, angle, part.length / grow, bone_ids [ index ] ) ) {

			why = doc.problem;

			return false;

		}

	}

	return true;

}

bool workshop::skeletons_skins ( document& doc, const stock::list < animation::rig_part >& parts, const stock::list < uint64_t >& sprite_ids, const stock::list < uint64_t >& bone_ids, bool blend, uint32_t columns, uint32_t rows, stock::text& why ) {

	world::world& in = *doc.in;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		world::entity sprite = journal_entity ( doc, sprite_ids [ i ] );
		world::entity bones [ 2 ];
		int32_t count = 0;

		bones [ count++ ] = journal_entity ( doc, bone_ids [ i ] );

		if ( blend && parts [ i ].parent >= 0 )
			bones [ count++ ] = journal_entity ( doc, bone_ids [ parts [ i ].parent ] );

		stock::text before = journal_capture ( in, sprite, in.types.skin_2d );

		if ( !animation::skins_bind ( in, sprite, bones, count, why ) || !rigging_weights_make ( doc, sprite_ids [ i ], columns, rows, RIGGING_FALLOFF, why ) )
			return false;

		journal_record ( doc, sprite_ids [ i ], in.types.skin_2d, before, "Bind skin" );

	}

	return true;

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

		out.message = sprites.empty ( ) ? stock::text ( "there are no sprites under it to rig" ) : stock::writer ( ).add ( "a rig has at most " ).number ( RIGS_PARTS_MOST ).add ( " parts" ).take ( );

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

	if ( !entity_filler ( *at.doc, holder ).text ( "name.value", stock::text ( SKELETONS_NAME ) ).under ( id, order ).set ( "position.value", "0 0 0" ).fine ) {

		out.message = at.doc->problem;

		return false;

	}

	if ( !skeletons_bones ( *at.doc, holder, parts, names, bone_ids, out.message ) )
		return false;

	const char* blending = given.get ( "blend" );
	bool blend = blending && stock::equal ( blending, "true" );
	uint32_t columns = static_cast < uint32_t > ( rigging_number ( given, "columns", 1.0 ) );
	uint32_t rows = static_cast < uint32_t > ( rigging_number ( given, "rows", 1.0 ) );

	if ( !skeletons_skins ( *at.doc, parts, sprite_ids, bone_ids, blend, columns, rows, out.message ) )
		return false;

	int32_t first = 0;

	while ( first < parts.count ( ) && parts [ first ].rank != 0 )
		first++;

	out.value = stock::writer ( ).letter ( '@' ).natural ( bone_ids [ first ] ).take ( );
	out.message = stock::writer ( ).add ( "rigged " ).add ( naming_title ( in, root ) ).add ( " with " ).number ( parts.count ( ) ).add ( parts.count ( ) == 1 ? " bone, " : " bones, " ).add ( names [ first ] ).add ( " at the root" ).take ( );

	return true;

}