#include "animation/skeletal/sampling/sampling.h"
#include "stock/math/scalar/scalar.h"

float animation::sampling_time ( float time, float length, bool loop ) {

	if ( !( length > 0.0f ) )
		return 0.0f;

	if ( loop )
		return stock::wrap ( time, 0.0f, length );

	return stock::clamp ( time, 0.0f, length );

}

void animation::sampling_clip ( const skeleton& on, const models::model_clip& clip, float time, pose& into ) {

	float value [ MODEL_MORPHS_MOST * 3 ] = { };

	for ( const models::model_channel& channel : clip.channels ) {

		int32_t parts = models::model_channel_parts ( channel );

		if ( channel.node < 0 || channel.node >= on.joints.count ( ) || parts > MODEL_MORPHS_MOST )
			continue;

		models::model_sample ( channel, time, value );
		sampling_value ( on, channel.node, channel.path, value, parts, into );

	}

}

void animation::sampling_value ( const skeleton& on, int32_t node, int32_t path, const float* value, int32_t parts, pose& into ) {

	if ( node < 0 || node >= into.locals.count ( ) || node >= on.joints.count ( ) )
		return;

	stock::transform& local = into.locals [ node ];

	if ( path == MODEL_MOVE ) {

		local.position = { value [ 0 ], value [ 1 ], value [ 2 ] };

	} else if ( path == MODEL_TURN ) {

		local.rotation = { value [ 0 ], value [ 1 ], value [ 2 ], value [ 3 ] };

	} else if ( path == MODEL_SIZE ) {

		local.scale = { value [ 0 ], value [ 1 ], value [ 2 ] };

	} else if ( path == MODEL_WEIGHTS ) {

		const skeleton_joint& joint = on.joints [ node ];

		for ( int32_t p = 0; p < parts && p < joint.weights && joint.weight_first + p < into.weights.count ( ); p++ )
			into.weights [ joint.weight_first + p ] = value [ p ];

	}

}