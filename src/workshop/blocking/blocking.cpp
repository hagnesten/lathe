#include "workshop/blocking/blocking.h"
#include "workshop/errands/errands.h"
#include "workshop/grounding/grounding.h"
#include "workshop/paving/paving.h"
#include "workshop/placing/placing.h"
#include "workshop/rigging/rigging.h"
#include "code/errands/errands.h"
#include "play/drawing/drawing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"

void workshop::blocking_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	const action_row rows [ ] = {
		{
			.name = "blockout_make",
			.title = "Create blockout",
			.description = "Makes a blockout with a first box in it: a level tried out with plain blocks that are added to each other and cut out of each other, and built into one solid model. It is one step.",
			.menu = "Entity/World/New blockout",
			.keywords = "csg brush brushes bsp level greybox graybox prototype probuilder geometry room wall solid boolean",
			.needs = editing,
			.run = blocking_make,
			.arguments = {
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" }
			}
		},
		{
			.name = "block_add",
			.title = "Add block",
			.description = "Adds a block to the blockout that is selected or that the selected block is in, or cuts one out of it. It lies where the selected block is, and is one step.",
			.menu = "Entity/World/Add block",
			.keywords = "csg brush box ramp wedge cylinder cone stairs steps cut subtract hole door window level greybox",
			.needs = editing,
			.run = blocking_add,
			.arguments = {
				{ .name = "shape", .kind = argument_kind::CHOICE, .tip = "What shape it has", .required = true, .choices = "box ramp cylinder cone stairs" },
				{ .name = "cut", .kind = argument_kind::TRUTH, .tip = "Take it out of the blocks before it", .fallback = "false" },
				{ .name = "to", .kind = argument_kind::ENTITY, .tip = "The blockout or a block in it, as @id; none for the selected one", .fallback = "none" }
			}
		},
		{
			.name = "block_cut",
			.title = "Cut or fill with block",
			.description = "Turns the selected blocks from adding to cutting, or back. It is one step.",
			.menu = "Entity/World/Cut or fill with block",
			.keywords = "csg brush subtract add boolean hole door window",
			.needs = editing | ACTION_NEEDS_SELECTION,
			.run = blocking_cut
		}
	};

	actions_rows ( registry, rows );

	const char* parts [ ] = { "blockout_3d" };
	lathe::errand_info builder;

	builder.name = "build_blockout";
	builder.title = "Blockout";
	builder.parts = parts;
	builder.part_count = 1;
	builder.build = blocking_build;
	code::errands_add ( builder, &code::errands_now );

}

world::entity workshop::blocking_holder ( const world::world& in, world::entity one ) {

	while ( one.valid ( ) && in.types.blockout_3d >= 0 && !world::world_has ( in, one, in.types.blockout_3d ) )
		one = world::hierarchy_parent ( in, one );

	return in.types.blockout_3d >= 0 ? one : world::entity ( );

}

void workshop::blocking_blocks ( const world::world& in, world::entity holder, stock::list < world::entity >& out ) {

	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( in, holder, children );
	stock::list < world::entity > below;

	for ( int32_t i = 0; i < count; i++ )
		below.push ( children [ i ] );

	for ( world::entity child : below ) {

		if ( world::world_has ( in, child, in.types.blockout_3d ) || world::world_has ( in, child, in.types.built ) )
			continue;

		if ( world::world_has ( in, child, in.types.block_3d ) && world::world_shown ( in, child ) )
			out.push ( child );

		blocking_blocks ( in, child, out );

	}

}

uint32_t workshop::blocking_stamp ( const world::world& in, world::entity holder ) {

	stock::list < world::entity > blocks;
	world::placed_transform base = play::drawing_place ( in, holder );
	uint64_t hash = BLOCKING_SEED;

	blocking_blocks ( in, holder, blocks );

	for ( world::entity one : blocks ) {

		world::placed_transform placed = play::drawing_place ( in, one );
		stock::vector3 at = grounding_into ( base, placed.position );
		stock::quaternion turn = stock::conjugate ( base.rotation ) * placed.rotation;
		lathe::block_3d block;

		world::cells_read ( in, one, in.types.block_3d, block );

		const float shape [ 10 ] = { at.x, at.y, at.z, turn.x, turn.y, turn.z, turn.w, placed.scale.x / stock::max ( base.scale.x, 1.0e-6f ), placed.scale.y / stock::max ( base.scale.y, 1.0e-6f ), placed.scale.z / stock::max ( base.scale.z, 1.0e-6f ) };
		int32_t near [ 10 ] = { };
		const uint32_t rest [ 3 ] = { block.shape, block.sides, block.cut ? 1u : 0u };

		for ( int32_t i = 0; i < 10; i++ )
			near [ i ] = static_cast < int32_t > ( stock::round ( stock::clamp ( shape [ i ] * 1000.0f, -2.0e9f, 2.0e9f ) ) );

		hash = stock::hash_bytes ( near, sizeof ( near ), hash );
		hash = stock::hash_bytes ( rest, sizeof ( rest ), hash );
		hash = stock::hash_fold ( hash, stock::hash_of ( world::cells_text ( in, block.material ) ) );

	}

	return static_cast < uint32_t > ( hash ^ ( hash >> 32 ) ) | 1u;

}

void workshop::blocking_step ( document& doc ) {

	const world::world& in = *doc.in;

	if ( in.types.blockout_3d < 0 )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		lathe::blockout_3d rule;

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.blockout_3d ) || !journal_holds ( doc, world::scene_of ( in, one ) ) || !world::cells_read ( in, one, in.types.blockout_3d, rule ) )
			continue;

		uint32_t stamp = blocking_stamp ( in, one );

		if ( stamp != rule.stamp )
			journal_set ( doc, world::scene_key ( in, one ), "blockout_3d.stamp", stock::writer ( ).natural ( stamp ).get ( ) );

	}

}

void workshop::blocking_build ( lathe::desk& at, const void* const* parts ) {

	action_context& own = *static_cast < errand_visit* > ( at.self )->at;
	document& doc = *own.doc;
	const world::world& in = *doc.in;
	const lathe::blockout_3d& rule = *static_cast < const lathe::blockout_3d* > ( parts [ 0 ] );
	uint64_t owner = at.owner ( );
	world::entity holder = journal_entity ( doc, owner );
	world::placed_transform base = play::drawing_place ( in, holder );
	stock::list < world::entity > found;
	stock::list < stock::text > looks;
	stock::list < mason_block > blocks;
	stock::list < models::model > made;
	stock::text why;

	blocking_blocks ( in, holder, found );

	if ( found.count ( ) > BLOCKING_MOST ) {

		at.refuse ( "a blockout holds at most {} blocks; begin another one", BLOCKING_MOST );

		return;

	}

	for ( world::entity one : found ) {

		world::placed_transform placed = play::drawing_place ( in, one );
		lathe::block_3d block;
		mason_shape shape;

		world::cells_read ( in, one, in.types.block_3d, block );

		stock::text look ( world::cells_text ( in, block.material ) );

		if ( look.empty ( ) )
			look = stock::text ( world::cells_text ( in, rule.material ) );

		int32_t place = looks.find ( look );

		if ( place < 0 ) {

			place = looks.count ( );
			looks.push ( look );

		}

		shape.shape = block.shape;
		shape.sides = static_cast < int32_t > ( stock::clamp < uint32_t > ( block.sides, MASONRY_SIDES_LEAST, MASONRY_SIDES_MOST ) );
		shape.at = grounding_into ( base, placed.position );
		shape.turn = stock::conjugate ( base.rotation ) * placed.rotation;
		shape.size = { base.scale.x != 0.0f ? placed.scale.x / base.scale.x : 0.0f, base.scale.y != 0.0f ? placed.scale.y / base.scale.y : 0.0f, base.scale.z != 0.0f ? placed.scale.z / base.scale.z : 0.0f };
		shape.look = place;
		shape.cut = block.cut;
		masonry_add ( shape, blocks );

	}

	if ( blocks.count ( ) > BLOCKING_PIECES_MOST ) {

		at.refuse ( "the steps and blocks are {} pieces and at most {} are built; use fewer steps or another blockout", blocks.count ( ), BLOCKING_PIECES_MOST );

		return;

	}

	masonry_build ( blocks, looks.count ( ), made );

	for ( int32_t i = 0; i < made.count ( ); i++ ) {

		if ( made [ i ].indices.empty ( ) )
			continue;

		if ( paving_model ( own, owner, stock::writer ( ).add ( "blocks" ).number ( i ).get ( ), "Blocks", made [ i ], looks [ i ].get ( ), rule.solid, why ) )
			continue;

		at.refuse ( "{}", why.get ( ) );

		return;

	}

}

uint64_t workshop::blocking_block ( document& doc, uint64_t holder, const char* shape, bool cut ) {

	const char* names [ 5 ] = { "box", "ramp", "cylinder", "cone", "stairs" };
	const char* titles [ 5 ] = { "Box", "Ramp", "Cylinder", "Cone", "Stairs" };
	int32_t which = 0;

	for ( int32_t i = 0; i < 5; i++ )
		if ( stock::equal ( shape, names [ i ] ) )
			which = i;

	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", actions_quoted ( cut ? stock::writer ( ).add ( titles [ which ] ).add ( " cut" ).get ( ) : titles [ which ] ).get ( ) );

	fine = fine && journal_move ( doc, id, holder, 0 ) && journal_set ( doc, id, "block_3d.shape", stock::writer ( ).number ( which ).get ( ) );

	if ( fine && which == static_cast < int32_t > ( lathe::BLOCK_STAIRS ) )
		fine = journal_set ( doc, id, "block_3d.sides", "10" );

	if ( fine && cut )
		fine = journal_set ( doc, id, "block_3d.cut", "true" );

	return fine ? id : 0;

}

bool workshop::blocking_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"Blockout\"" ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) && journal_add ( doc, id, "blockout_3d" );
	uint64_t block = fine ? blocking_block ( doc, id, "box", false ) : 0;

	fine = block != 0 && journal_set ( doc, block, "position.value", "0 0.5 0" ) && journal_set ( doc, block, "scale.value", "4 1 4" );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( block );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "block_add adds to it and cuts from it" );

	return true;

}

bool workshop::blocking_add ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const world::world& in = *doc.in;
	uint64_t from = actions_id ( given.get ( "to" ) );
	bool cut = stock::equal ( given.get ( "cut" ), "true" );

	if ( !from && !at.selection.empty ( ) )
		from = at.selection [ 0 ];

	world::entity one = from ? journal_entity ( doc, from ) : world::entity ( );
	world::entity holder = blocking_holder ( in, one );

	if ( !holder.valid ( ) ) {

		out.message = stock::text ( "select a blockout or a block in one; blockout_make makes one" );

		return false;

	}

	stock::text at_place ( "0 0.5 0" );
	stock::text turn;
	stock::text size;

	if ( one != holder ) {

		world::placed_transform base = play::drawing_place ( in, holder );
		world::placed_transform placed = play::drawing_place ( in, one );
		stock::vector3 spot = grounding_into ( base, placed.position );
		stock::quaternion turned = stock::conjugate ( base.rotation ) * placed.rotation;

		if ( !cut )
			spot.y += base.scale.y != 0.0f ? stock::abs ( placed.scale.y / base.scale.y ) * 0.5f + 0.5f : 1.0f;

		at_place = stock::writer ( ).real ( spot.x ).letter ( ' ' ).real ( spot.y ).letter ( ' ' ).real ( spot.z ).take ( );
		turn = stock::writer ( ).real ( turned.x ).letter ( ' ' ).real ( turned.y ).letter ( ' ' ).real ( turned.z ).letter ( ' ' ).real ( turned.w ).take ( );

	}

	uint64_t id = blocking_block ( doc, world::scene_key ( in, holder ), given.get ( "shape" ), cut );
	bool fine = id != 0 && journal_set ( doc, id, "position.value", at_place.get ( ) ) && ( turn.empty ( ) || journal_set ( doc, id, "rotation.value", turn.get ( ) ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( cut ? "it cuts the blocks before it" : "added a block" );

	return true;

}

bool workshop::blocking_cut ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const world::world& in = *doc.in;
	int32_t turned = 0;

	for ( uint64_t id : at.selection ) {

		lathe::block_3d block;
		world::entity one = journal_entity ( doc, id );

		if ( !one.valid ( ) || in.types.block_3d < 0 || !world::cells_read ( in, one, in.types.block_3d, block ) )
			continue;

		if ( !journal_set ( doc, id, "block_3d.cut", block.cut ? "false" : "true" ) ) {

			out.message = doc.problem;

			return false;

		}

		turned++;

	}

	if ( turned == 0 ) {

		out.message = stock::text ( "select blocks of a blockout first" );

		return false;

	}

	out.value = stock::writer ( ).number ( turned ).take ( );

	return true;

}