#include "graphics/eclipsing/eclipses/eclipses.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/palettes/palettes.h"
#include "graphics/reveals/reveals.h"
#include "graphics/wind/wind.h"
#include "gpu/drawing/drawing.h"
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

	return sifting_begin ( state.sifts, drawer.on, state.problem ) && pyramids_begin ( state.pyramids, drawer.on, state.problem );

}

void graphics::eclipses_end ( mesh_drawer& drawer ) {

	eclipse_state& state = drawer.eclipse;

	if ( gpu::device_valid ( drawer.on ) ) {

		sampling_drop ( drawer.on, state.plain );
		sampling_drop ( drawer.on, state.shared );

	}

	sifting_end ( state.sifts );
	pyramids_end ( state.pyramids );
	state = eclipse_state ( );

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

	return drawer.rules.wants ( cull_rule::CARD ) && drawer.eclipse.problem.empty ( ) && order.standing && order.standing->rooms >= ECLIPSE_LEAST && sifting_usable ( drawer.on ) && reveals_way ( order.light->output ) == sampling_way::PLAIN;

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

bool graphics::eclipses_deepen ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, const sift_view& from, standing_view& kept, const float* constants, sift_part part ) {

	gpu::pass_desc pass;

	pass.depth.target = gpu::texture_view ( drawer.on, order.depth );
	pass.depth.load = part == sift_part::FIRST ? gpu::load_choice::CLEAR : gpu::load_choice::LOAD;
	pass.depth.clear.depth = 0.0f;
	pass.width = order.width;
	pass.height = order.height;
	pass.name = part == sift_part::FIRST ? "scene depth" : "scene depth added";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool fine = sifting_draw ( drawer.on, list, from, kept, *standing_store_find ( drawer.standing, *order.standing ), constants, part );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::eclipses_draw ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, sift_view& into ) {

	eclipse_state& state = drawer.eclipse;

	into.ready = false;
	into.laid = false;

	if ( !eclipses_wanted ( drawer, order ) )
		return true;

	if ( !state.begun && !eclipses_begin ( drawer ) )
		return true;

	tools::mark_scope marked ( "culling", tools::mark_group::PASS );
	const solid_batch& standing = *order.standing;
	const standing_store* store = standing_store_find ( drawer.standing, standing );

	drawer.way = sampling_way::PLAIN;

	if ( !store || !meshes_samples ( drawer, order.samples ) || !materials_sets ( drawer, standing, false ) )
		return store == nullptr;

	standing_view kept;
	float constants [ MESH_DRAW_DATA / 4 ];

	kept.shared = palettes_set ( drawer, standing );
	eclipses_groups ( drawer, standing, kept.shared.value != 0 );
	materials_walls ( drawer, standing, drawer.walls );
	meshes_constants ( order.matrix, order.eye, *order.light, constants );

	sift_table* table = sifting_table_find ( state.sifts, standing );

	if ( !sifting_spots ( state.sifts, list, *table, standing ) || !sifting_order ( state.sifts, list, *table, standing, drawer.solids, state.kept, state.merged, drawer.walls ) )
		return false;

	if ( table->rows == 0 )
		return true;

	sift_look look;

	look.matrix = order.matrix;
	look.eye = order.eye;
	look.origin = order.light->origin;
	look.pixels_high = order.pixels_high;
	look.reach = wind_reach_most ( drawer, standing );
	look.sees = order.light->sees;
	look.width = order.width;
	look.height = order.height;
	look.samples = order.samples;
	look.hides = drawer.detail.hide;

	if ( !sifting_ready ( state.sifts, into, *table, standing, look ) )
		return false;

	bool fine = true;

	if ( look.hides ) {

		gpu::pipeline deep = sampling_take ( drawer.on, state.plain, order.samples );

		state.pipelines.clear ( );

		for ( int32_t m = 0; m < state.kept.count ( ); m++ )
			state.pipelines.push ( deep );

		kept.batch = order.standing;
		kept.points = drawer.points;
		kept.indices = drawer.indices;
		kept.materials = &drawer.kept_looks;
		kept.pipelines = &state.pipelines;
		kept.origin = order.light->origin;

		if ( kept.shared.value )
			kept.shared_pipeline = sampling_take ( drawer.on, state.shared, order.samples );

		fine = sifting_first ( state.sifts, list, into, *store ) && eclipses_deepen ( drawer, list, order, into, kept, constants, sift_part::FIRST ) && pyramids_build ( state.pyramids, list, order.depth, order.width, order.height, order.samples, into.pyramid );

	}

	into.nearby = order.nearby && order.samples > 1;
	fine = fine && sifting_second ( state.sifts, list, into, *store, into.nearby );

	if ( fine && look.hides ) {

		fine = sifting_gather ( state.sifts, list, into, *store, sift_part::ADDED ) && eclipses_deepen ( drawer, list, order, into, kept, constants, sift_part::ADDED );
		into.laid = fine;

	}

	into.ready = fine;
	sifting_told ( drawer.on, list, into );
	eclipses_count ( state, into );

	return fine;

}

bool graphics::eclipses_fits ( mesh_drawer& drawer, const standing_view& kept, float pixels_high, const float* constants, sift_part& part ) {

	const sift_view* from = drawer.eclipsed;

	if ( !from || !from->ready || drawer.way != sampling_way::PLAIN || ( drawer.samples != from->samples && !( drawer.samples == 1 && from->nearby ) ) )
		return false;

	sift_look look;

	look.matrix = constants;
	look.eye = kept.eye;
	look.origin = kept.origin;
	look.pixels_high = pixels_high;
	look.reach = kept.reach;
	look.sees = kept.sees;

	if ( sifting_key ( *kept.batch, look ) != from->key )
		return false;

	eclipses_groups ( drawer, *kept.batch, kept.shared.value != 0 );
	part = drawer.samples == from->samples ? sift_part::ALL : sift_part::NEARBY;

	return sifting_groups ( drawer.eclipse.kept, drawer.eclipse.merged ) == from->table->groups;

}