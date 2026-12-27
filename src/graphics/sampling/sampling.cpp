#include "graphics/sampling/sampling.h"
#include "graphics/post/post.h"

int32_t graphics::sampling_of ( int32_t anti_aliasing ) {

	return anti_aliasing >= POST_SAMPLES_2 && anti_aliasing <= POST_SAMPLES_8 ? 1 << anti_aliasing : 1;

}

int32_t graphics::sampling_fit ( gpu::device on, int32_t samples ) {

	const gpu::limits& most = gpu::device_limits ( on );
	uint32_t offered = most.color_sample_counts & most.depth_sample_counts;

	while ( samples > 1 && ( offered & static_cast < uint32_t > ( samples ) ) == 0 )
		samples /= 2;

	return samples;

}

int32_t graphics::sampling_points ( int32_t samples ) {

	return samples == SAMPLING_PAIR ? 1 : samples;

}

void graphics::sampling_shape ( gpu::pipeline_desc& desc, int32_t samples ) {

	desc.samples = sampling_points ( samples );

	if ( samples != SAMPLING_PAIR )
		return;

	desc.colors [ 1 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 2;

}

void graphics::sampling_turn ( gpu::device on, sampling_way way, gpu::pipeline_desc& desc ) {

	if ( way == sampling_way::EDGES )
		desc.wireframe = gpu::device_features ( on ).wireframe;

	if ( way != sampling_way::LAYERS )
		return;

	desc.depth_test = false;
	desc.depth_write = false;
	desc.blends [ 0 ] = gpu::blend_desc ( );
	desc.blends [ 0 ].on = true;
	desc.blends [ 0 ].color_to = gpu::blend_factor::ONE;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;

}

int32_t graphics::sampling_slot ( int32_t samples ) {

	int32_t slot = 0;

	while ( slot < SAMPLING_COUNTS - 1 && 1 << slot < samples )
		slot++;

	return slot;

}

gpu::pipeline graphics::sampling_take ( gpu::device on, sampled_pipeline& from, int32_t samples, sampling_way way ) {

	gpu::pipeline& made = from.made [ static_cast < int32_t > ( way ) ] [ sampling_slot ( samples ) ];

	if ( !made.value ) {

		gpu::pipeline_desc desc = from.desc;

		sampling_shape ( desc, samples );
		sampling_turn ( on, way, desc );
		made = gpu::pipeline_make ( on, desc );

	}

	return made;

}

void graphics::sampling_drop ( gpu::device on, sampled_pipeline& from ) {

	for ( auto& way : from.made ) {

		for ( gpu::pipeline& one : way ) {

			gpu::pipeline_destroy ( on, one );
			one = gpu::pipeline ( );

		}

	}

}