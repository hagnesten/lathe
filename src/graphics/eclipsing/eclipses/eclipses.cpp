#include "graphics/eclipsing/eclipses/eclipses.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/palettes/palettes.h"
#include "graphics/reveals/reveals.h"
#include "graphics/wind/wind.h"
#include "gpu/drawing/drawing.h"
#include "stock/codecs/hashing/hashing.h"
#include "tools/profiler/marks/marks.h"

bool graphics::eclipses_begin ( mesh_drawer& drawer ) {

	eclipse_state& state = drawer.eclipse;
	sampled_pipeline* deep [ 2 ] = { &state.plain, &state.shared };
	const sampled_pipeline* from [ 2 ] = { &drawer.standing.mesh, &drawer.palettes.mesh };

	state.begun = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		deep [ i ]->desc = from [ i ]->desc;
		deep [ i ]->desc.pixel = gpu::shader ( );
		deep [ i ]->desc.color_count = 0;
		deep [ i ]->desc.name = i == 0 ? "kept depth" : "kept depth of many materials";

	}

	return sifting_begin ( state.sifts, drawer.on, state.problem ) && pyramids_begin ( state.pyramids, drawer.on, state.problem ) && bodies_begin ( drawer, state.problem ) && outfits_begin ( drawer, state.problem );

}

void graphics::eclipses_end ( mesh_drawer& drawer ) {

	eclipse_state& state = drawer.eclipse;

	if ( gpu::device_valid ( drawer.on ) ) {

		sampling_drop ( drawer.on, state.plain );
		sampling_drop ( drawer.on, state.shared );

	}

	sifting_end ( state.sifts );
	pyramids_end ( state.pyramids );
	bodies_end ( state.bodies );
	flakes_end ( drawer.on, state.flakes );
	outfits_end ( drawer.on, state.outfits );
	ledgers_end ( drawer.on, state.ledgers );
	state = eclipse_state ( );

}

void graphics::eclipses_drop ( gpu::device on, eclipse_view& of ) {

	sifting_drop ( on, of.still );
	sifting_drop ( on, of.moving );
	flakes_view_drop ( on, of.flaked );
	pyramids_drop ( on, of.pyramid );
	ledgers_drop ( on, of.ledger );
	bodies_drop ( on, of.sent );
	of = eclipse_view ( );

}

void graphics::eclipses_count ( eclipse_state& state, const sift_view& from ) {

	const uint32_t* told = from.told;

	state.left [ static_cast < int32_t > ( tools::profile_left::WEIGHED ) ] += told [ static_cast < int32_t > ( sift_count::WHOLE ) ];
	state.left [ static_cast < int32_t > ( tools::profile_left::VIEW ) ] += told [ static_cast < int32_t > ( sift_count::VIEW ) ] + told [ static_cast < int32_t > ( sift_count::LAYERS ) ];
	state.left [ static_cast < int32_t > ( tools::profile_left::SMALL ) ] += told [ static_cast < int32_t > ( sift_count::SMALL ) ];
	state.left [ static_cast < int32_t > ( tools::profile_left::BEHIND ) ] += told [ static_cast < int32_t > ( sift_count::BEHIND ) ];
	state.left [ static_cast < int32_t > ( tools::profile_left::SPARED ) ] += told [ static_cast < int32_t > ( sift_count::SPARED ) ];
	state.triangles += told [ static_cast < int32_t > ( sift_count::TRIANGLES ) ] + told [ static_cast < int32_t > ( sift_count::DEEP ) ] + ( from.nearby ? told [ static_cast < int32_t > ( sift_count::NEARBY ) ] : 0u );

}

bool graphics::eclipses_wanted ( const mesh_drawer& drawer, const eclipse_order& order ) {

	return drawer.rules.wants ( cull_rule::CARD ) && drawer.eclipse.problem.empty ( ) && ( drawer.eclipse.flakes.pool.live > 0 && drawer.rules.wants ( cull_rule::FLAKES ) ? ECLIPSE_LEAST : 0 ) + ( order.standing ? order.standing->rooms : 0 ) + order.count * ECLIPSE_ITEM >= ( drawer.rules.wants ( cull_rule::DEPTH ) && order.light->lamps.count ( ) >= ECLIPSE_LAMPS ? ECLIPSE_LEAST_LIT : ECLIPSE_LEAST ) && sifting_usable ( drawer.on ) && reveals_way ( order.light->output ) == sampling_way::PLAIN;

}

void graphics::eclipses_groups ( mesh_drawer& drawer, const solid_batch& standing, bool shared ) {

	eclipse_state& state = drawer.eclipse;

	state.kept.clear ( );
	state.merged.clear ( );
	state.glass.clear ( );
	state.glassy = false;

	for ( int32_t m = 0; m < drawer.kept_looks.count ( ); m++ ) {

		const material_slot* look = m > 0 ? materials_find ( drawer, standing.materials [ m ] ) : nullptr;
		bool glass = look && !models::material_solid ( look->look );

		state.kept.push ( drawer.kept_looks [ m ].value != 0 );
		state.merged.push ( shared && drawer.palettes.merged [ m ] );
		state.glass.push ( glass );
		state.glassy = state.glassy || glass;

	}

}

uint64_t graphics::eclipses_key ( const float* matrix, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count, bool carding ) {

	const uint64_t names [ 5 ] = { standing ? standing->serial : 0, standing ? standing->change : 0, reinterpret_cast < uint64_t > ( items ), static_cast < uint64_t > ( count ) * 2 + ( carding ? 1 : 0 ), light.sees };
	uint64_t key = stock::hash_bytes ( matrix, 64, stock::hash_bytes ( light.origin, 24, stock::hash_bytes ( eye, 12, stock::hash_bytes ( names, sizeof ( names ) ) ) ) );

	return stock::hash_bytes ( &pixels_high, 4, key );

}

bool graphics::eclipses_stand ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, eclipse_view& into, standing_view& kept ) {

	eclipse_state& state = drawer.eclipse;
	const standing_store* store = order.standing ? standing_store_find ( drawer.standing, *order.standing ) : nullptr;

	into.still.rows = 0;

	if ( !store )
		return true;

	const solid_batch& standing = *order.standing;

	if ( !materials_sets ( drawer, standing, false ) )
		return false;

	kept.batch = order.standing;
	kept.points = drawer.points;
	kept.indices = drawer.indices;
	kept.materials = &drawer.kept_looks;
	kept.pipelines = &state.pipelines;
	kept.origin = order.light->origin;
	kept.shared = palettes_set ( drawer, standing );
	kept.reach = wind_reach_most ( drawer, standing );
	eclipses_groups ( drawer, standing, kept.shared.value != 0 );
	materials_walls ( drawer, standing, drawer.walls );

	sift_table* table = sifting_table_find ( state.sifts, standing );

	table->rows_from.data = store->rows;

	if ( !sifting_spots ( state.sifts, list, *table, standing ) || !sifting_order ( state.sifts, list, *table, standing, drawer.solids, state.kept, state.merged, drawer.walls ) )
		return false;

	gpu::pipeline deep = sampling_take ( drawer.on, state.plain, order.samples );

	state.pipelines.clear ( );

	for ( int32_t m = 0; m < state.kept.count ( ); m++ )
		state.pipelines.push ( deep );

	if ( kept.shared.value )
		kept.shared_pipeline = sampling_take ( drawer.on, state.shared, order.samples );

	into.still.rows = table->rows;
	into.still.table = table;

	return true;

}

bool graphics::eclipses_deepen ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, const eclipse_view& from, const standing_view& kept, const float* constants, sift_part part ) {

	gpu::pass_desc pass;

	pass.depth.target = gpu::texture_view ( drawer.on, order.depth );
	pass.depth.load = part == sift_part::FIRST ? gpu::load_choice::CLEAR : gpu::load_choice::LOAD;
	pass.depth.clear.depth = 0.0f;
	pass.width = order.width;
	pass.height = order.height;
	pass.name = part == sift_part::FIRST ? "scene depth" : "scene depth added";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool fine = from.still.rows == 0 || sifting_draw ( drawer.on, list, from.still, kept, *standing_store_find ( drawer.standing, *order.standing ), constants, part );

	fine = fine && ( from.moving.rows == 0 || bodies_deepen ( drawer, list, from.moving, constants, part ) ) && ( !from.flaked.drawn || flakes_deepen ( drawer, list, constants, order.samples, part == sift_part::FIRST ? 0 : 1 ) );
	gpu::pass_end ( list );

	return fine;

}

bool graphics::eclipses_sift ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, eclipse_view& into, const standing_view& kept, const float* constants ) {

	eclipse_state& state = drawer.eclipse;
	sift_view& still = into.still;
	sift_view& moving = into.moving;
	bool hides = drawer.detail.hide;
	bool fine = true;

	if ( hides ) {

		fine = ( still.rows == 0 || sifting_first ( state.sifts, list, still ) ) && ( moving.rows == 0 || ( sifting_first ( state.sifts, list, moving ) && bodies_place ( drawer, list, moving, sift_part::FIRST ) ) );
		fine = fine && flakes_first ( drawer, list, into.flaked ) && eclipses_deepen ( drawer, list, order, into, kept, constants, sift_part::FIRST ) && pyramids_build ( state.pyramids, list, order.depth, order.width, order.height, order.samples, into.pyramid );

	}

	still.nearby = order.nearby && order.samples > 1;
	fine = fine && ( still.rows == 0 || sifting_second ( state.sifts, list, still, still.nearby ) ) && ( moving.rows == 0 || ( sifting_second ( state.sifts, list, moving, false ) && bodies_place ( drawer, list, moving, sift_part::ALL ) ) );

	fine = fine && flakes_second ( drawer, list, hides ? &into.pyramid : nullptr, hides, into.flaked );

	if ( fine && hides ) {

		fine = ( still.rows == 0 || sifting_gather ( state.sifts, list, still, sift_part::ADDED ) ) && ( moving.rows == 0 || ( sifting_gather ( state.sifts, list, moving, sift_part::ADDED ) && bodies_place ( drawer, list, moving, sift_part::ADDED ) ) );
		fine = fine && eclipses_deepen ( drawer, list, order, into, kept, constants, sift_part::ADDED );
		into.laid = fine;

	}

	return fine;

}

bool graphics::eclipses_draw ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, eclipse_view& into ) {

	eclipse_state& state = drawer.eclipse;
	const double nowhere [ 3 ] = { };

	into.ready = false;
	into.laid = false;
	into.ledger.told = false;

	if ( !eclipses_wanted ( drawer, order ) )
		return true;

	if ( !state.begun && !eclipses_begin ( drawer ) )
		return true;

	tools::mark_scope marked ( "culling", tools::mark_group::PASS );
	standing_view kept;
	float constants [ MESH_DRAW_DATA / 4 ];

	drawer.way = sampling_way::PLAIN;
	drawer.carding = order.carding;
	details_view ( order.matrix, order.pixels_high, drawer.detail.error, drawer.detail.fade, drawer.details );
	details_picture ( order.eye, drawer.details );
	meshes_constants ( order.matrix, order.eye, *order.light, constants );

	bool fine = meshes_samples ( drawer, order.samples ) && eclipses_stand ( drawer, list, order, into, kept ) && bodies_gather ( drawer, list, order.items, order.count, into.sent ) && outfits_send ( drawer, list );

	drawer.carding = false;
	into.moving.rows = state.bodies.table.rows;

	into.flaked.drawn = false;

	if ( !fine || into.still.rows + into.moving.rows + state.flakes.view.draws.count ( ) == 0 )
		return fine;

	int64_t placed = static_cast < int64_t > ( into.moving.rows ) * static_cast < int64_t > ( sift_part::COUNT ) * MESH_INSTANCE_BYTES;
	const pyramid_picture* pyramid = drawer.detail.hide ? &into.pyramid : nullptr;
	sift_look look;

	if ( into.pyramid.width != order.width || into.pyramid.height != order.height )
		pyramids_lay ( into.pyramid, order.width, order.height );

	look.matrix = order.matrix;
	look.eye = order.eye;
	look.origin = order.light->origin;
	look.pixels_high = order.pixels_high;
	look.reach = kept.reach;
	look.sees = order.light->sees;
	look.width = order.width;
	look.height = order.height;
	look.samples = order.samples;

	if ( into.still.rows > 0 && !sifting_ready ( state.sifts, into.still, *into.still.table, order.standing->serial, order.standing->rooms, look, pyramid ) )
		return false;

	look.origin = nowhere;
	look.reach = 0.0f;
	look.sees = BATCH_LAYERS_ALL;

	if ( into.moving.rows > 0 && !( steps_room ( drawer.on, state.bodies.placed, state.bodies.placed_room, placed, GPU_BUFFER_STORAGE | GPU_BUFFER_VERTEX, "culled instances" ) && sifting_ready ( state.sifts, into.moving, state.bodies.table, BODIES_SERIAL, order.count, look, pyramid ) ) )
		return false;

	fine = flakes_view_ready ( drawer, list, order.items, look, pyramid, into.flaked ) && eclipses_sift ( drawer, list, order, into, kept, constants );

	if ( fine && into.laid && kept.shared.value && ledgers_wanted ( drawer, *into.still.table ) )
		fine = ledgers_fill ( drawer, list, into.still, kept, *standing_store_find ( drawer.standing, *order.standing ), constants, order.depth, order.width, order.height, order.samples, into.ledger );
	else if ( into.ledger.width > 0 )
		ledgers_drop ( drawer.on, into.ledger );

	into.samples = order.samples;
	into.key = eclipses_key ( order.matrix, order.eye, order.pixels_high, *order.light, order.standing, order.items, order.count, order.carding );
	into.ready = fine;

	if ( into.flaked.drawn )
		flakes_count ( drawer, into.flaked.told );

	sift_view* views [ 2 ] = { &into.still, &into.moving };

	for ( sift_view* one : views ) {

		if ( one->rows == 0 )
			continue;

		sifting_told ( drawer.on, list, *one );
		eclipses_count ( state, *one );

	}

	return fine;

}

void graphics::eclipses_fits ( mesh_drawer& drawer, const float* matrix, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	const eclipse_view* from = drawer.eclipsed;
	eclipse_state& state = drawer.eclipse;

	state.fits = from && from->ready && drawer.way == sampling_way::PLAIN && ( sampling_points ( drawer.samples ) == from->samples || sampling_points ( drawer.samples ) == 1 ) && eclipses_key ( matrix, eye, pixels_high, light, standing, items, count, drawer.carding ) == from->key;
	state.moving = state.fits && ( from->moving.rows > 0 || from->flaked.drawn );

}

bool graphics::eclipses_still ( mesh_drawer& drawer, const standing_view& kept ) {

	const eclipse_state& state = drawer.eclipse;

	if ( !state.fits || drawer.eclipsed->still.rows == 0 || ( sampling_points ( drawer.samples ) != drawer.eclipsed->samples && !drawer.eclipsed->still.nearby ) )
		return false;

	eclipses_groups ( drawer, *kept.batch, kept.shared.value != 0 );

	return sifting_groups ( state.kept, state.merged ) == drawer.eclipsed->still.table->groups;

}