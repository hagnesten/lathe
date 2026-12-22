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

gpu::pipeline graphics::sampling_take ( gpu::device on, sampled_pipeline& from, int32_t samples ) {

	int32_t slot = 0;

	while ( slot < SAMPLING_COUNTS - 1 && 1 << slot < samples )
		slot++;

	if ( !from.made [ slot ].value ) {

		from.desc.samples = samples;
		from.made [ slot ] = gpu::pipeline_make ( on, from.desc );

	}

	return from.made [ slot ];

}

void graphics::sampling_drop ( gpu::device on, sampled_pipeline& from ) {

	for ( gpu::pipeline one : from.made )
		gpu::pipeline_destroy ( on, one );

}