#include "graphics/switching/switching.h"
#include "graphics/meshes/meshes.h"

bool graphics::switching_same ( const gpu::pipeline_desc& one, const gpu::pipeline_desc& other ) {

	bool same = one.vertex.value == other.vertex.value && one.pixel.value == other.pixel.value && one.name == other.name && one.shape == other.shape && one.culling == other.culling && one.wireframe == other.wireframe;

	same = same && one.depth == other.depth && one.depth_test == other.depth_test && one.depth_write == other.depth_write && one.depth_compare == other.depth_compare && one.stream_count == other.stream_count && one.attribute_count == other.attribute_count && one.color_count == other.color_count;

	for ( int32_t i = 0; i < one.color_count && same; i++ ) {

		const gpu::blend_desc& a = one.blends [ i ];
		const gpu::blend_desc& b = other.blends [ i ];

		same = one.colors [ i ] == other.colors [ i ] && a.on == b.on && a.color_from == b.color_from && a.color_to == b.color_to && a.alpha_from == b.alpha_from && a.alpha_to == b.alpha_to && a.writes == b.writes;

	}

	for ( int32_t i = 0; i < 4; i++ )
		same = same && one.layouts [ i ].value == other.layouts [ i ].value;

	return same;

}

bool graphics::switching_used ( const sampled_pipeline& which ) {

	for ( gpu::pipeline one : which.made [ 0 ] )
		if ( one.value )
			return true;

	return false;

}

void graphics::switching_find ( mesh_drawer& drawer ) {

	stock::list < sampled_pipeline* >& found = drawer.switching.found;

	found.clear ( );

	for ( int32_t i = 0; i < 2; i++ ) {

		found.push ( &drawer.glass [ i ] );
		found.push ( &drawer.shine [ i ] );
		found.push ( &drawer.mixed [ i ] );
		found.push ( &drawer.skinned.glass [ i ] );
		found.push ( &drawer.skinned.shine [ i ] );
		found.push ( &drawer.skinned.mixed [ i ] );

	}

	found.push ( &drawer.opaque );
	found.push ( &drawer.lines );
	found.push ( &drawer.sky_pipeline );
	found.push ( &drawer.fog_pipeline );
	found.push ( &drawer.skinned.mesh );
	found.push ( &drawer.standing.mesh );
	found.push ( &drawer.palettes.mesh );
	found.push ( &drawer.nights.pipeline );
	found.push ( &drawer.reliefs.card );
	found.push ( &drawer.reliefs.deep );
	found.push ( &drawer.ribbons.blended );
	found.push ( &drawer.ribbons.mixed );
	found.push ( &drawer.ribbons.added );

	for ( paint_slot& paint : drawer.paints )
		for ( paint_pipeline& one : paint.pipelines )
			if ( !one.plain->traced )
				found.push ( &one.own );

	for ( liquid_look& look : drawer.liquids )
		for ( liquid_pipeline& one : look.pipelines )
			found.push ( &one.own );

	for ( decal_look& look : drawer.decal_looks )
		found.push ( &look.own );

	for ( int32_t i = found.count ( ) - 1; i >= 0; i-- )
		if ( !switching_used ( *found [ i ] ) )
			found.remove ( i );

}

void graphics::switching_work ( void* given ) {

	switching_state& state = *static_cast < switching_state* > ( given );

	for ( switch_pipeline& one : state.work ) {

		if ( state.stopping.load_acquire ( ) != 0 )
			break;

		gpu::pipeline_build ( one.work );
		one.built = true;

	}

	state.done.store_release ( 1 );

}

void graphics::switching_halt ( mesh_drawer& drawer ) {

	switching_state& state = drawer.switching;

	if ( !state.busy )
		return;

	state.stopping.store_release ( 1 );
	state.thread.join ( );
	state.busy = false;

}

int32_t graphics::switching_keep ( mesh_drawer& drawer ) {

	switching_state& state = drawer.switching;
	int32_t slot = sampling_slot ( state.samples );
	int32_t kept = 0;

	for ( switch_pipeline& one : state.work ) {

		if ( !one.built )
			continue;

		gpu::pipeline made = gpu::pipeline_finish ( drawer.on, one.work );

		for ( sampled_pipeline* into : state.found ) {

			if ( !made.value || into->made [ 0 ] [ slot ].value || !switching_same ( into->desc, one.desc ) )
				continue;

			into->made [ 0 ] [ slot ] = made;
			made = gpu::pipeline ( );
			kept++;

		}

		gpu::pipeline_destroy ( drawer.on, made );

	}

	state.work.clear ( );

	return kept;

}

void graphics::switching_end ( mesh_drawer& drawer ) {

	switching_halt ( drawer );
	drawer.switching.found.clear ( );
	switching_keep ( drawer );

}

bool graphics::switching_start ( mesh_drawer& drawer, sampled_pipeline* const* more, int32_t count, int32_t wanted ) {

	switching_state& state = drawer.switching;
	bool again = state.busy && state.samples == wanted;
	int32_t slot = sampling_slot ( wanted );

	switching_halt ( drawer );
	switching_find ( drawer );

	for ( int32_t i = 0; i < count; i++ )
		state.found.push ( more [ i ] );

	if ( switching_keep ( drawer ) == 0 && again )
		return false;

	for ( sampled_pipeline* one : state.found ) {

		switch_pipeline made;

		if ( one->made [ 0 ] [ slot ].value )
			continue;

		made.desc = one->desc;
		made.desc.samples = wanted;

		if ( gpu::pipeline_prepare ( drawer.on, made.desc, made.work ) )
			state.work.push ( stock::move ( made ) );

	}

	if ( state.work.empty ( ) )
		return false;

	os::thread_settings how;

	how.name = "lathe pipelines";
	how.priority = os::thread_priority::LOW;
	how.driver = true;
	state.samples = wanted;
	state.stopping.store ( 0 );
	state.done.store ( 0 );
	state.busy = state.thread.start ( switching_work, &state, how );

	if ( !state.busy )
		state.work.clear ( );

	return state.busy;

}

int32_t graphics::switching_samples ( mesh_drawer& drawer, sampled_pipeline* const* more, int32_t count, int32_t wanted ) {

	switching_state& state = drawer.switching;
	bool& ready = state.ready [ sampling_slot ( wanted ) ];

	if ( !ready && drawer.priming && state.shown != 0 ) {

		if ( state.busy && state.done.load_acquire ( ) == 0 )
			return state.shown;

		if ( switching_start ( drawer, more, count, wanted ) )
			return state.shown;

	}

	ready = true;
	state.shown = wanted;

	return wanted;

}