#include "models/fbx/motion/motion.h"
#include "models/fbx/nodes/nodes.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_clips ( fbx_file& file, model& out, stock::text& why ) {

	out.unit = static_cast < float > ( file.unit );

	for ( int32_t s = 0; s < file.objects.count ( ); s++ )
		if ( file.objects [ s ].kind == fbx_class::STACK && !fbx_clip ( file, s, out, why ) )
			return false;

	return true;

}

int32_t models::fbx_track_find ( const fbx_file& file, int32_t holder, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of, int32_t& offset ) {

	int32_t target = -1;

	offset = -1;

	for ( int32_t at = file.objects [ holder ].first_up; at >= 0 && target < 0; at = file.links [ at ].next_up ) {

		int32_t parent = file.links [ at ].parent;

		if ( parent < 0 || file.objects [ parent ].kind != fbx_class::MODEL || file.objects [ parent ].node < 0 )
			continue;

		offset = fbx_link_named ( file, at, "Lcl Translation" ) ? 0 : fbx_link_named ( file, at, "Lcl Rotation" ) ? 3 : fbx_link_named ( file, at, "Lcl Scaling" ) ? 6 : -1;

		if ( offset >= 0 )
			target = parent;

	}

	if ( target < 0 )
		return -1;

	return fbx_track_open ( file, file.objects [ target ].node, tracks, track_of );

}

int32_t models::fbx_track_open ( const fbx_file& file, int32_t node, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of ) {

	if ( track_of [ node ] >= 0 )
		return track_of [ node ];

	fbx_track made;
	const fbx_placing& placing = file.placings [ node ];

	made.node = node;
	made.order = placing.order;

	for ( int32_t k = 0; k < 3; k++ ) {

		made.rest [ k ] = placing.move [ k ];
		made.rest [ 3 + k ] = placing.turn [ k ];
		made.rest [ 6 + k ] = placing.size [ k ];

	}

	track_of [ node ] = tracks.count ( );
	tracks.push ( stock::move ( made ) );

	return track_of [ node ];

}

models::fbx_track_part& models::fbx_track_part_of ( fbx_track& track, const fbx_motion_layer& layer, int32_t at ) {

	if ( !track.parts.empty ( ) && track.parts.back ( ).layer == at )
		return track.parts.back ( );

	fbx_track_part made;

	made.layer = at;

	for ( int32_t k = 0; k < FBX_COMPONENTS; k++ )
		made.base [ k ] = !layer.added ? track.rest [ k ] : k >= 6 && !layer.sizes_by_sum ? 1.0 : 0.0;

	track.parts.push ( stock::move ( made ) );

	return track.parts.back ( );

}

bool models::fbx_layer_read ( const fbx_file& file, const stock::list < fbx_motion_layer >& layers, int32_t at, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of, stock::list < fbx_morph_track >& shaped, fbx_range& range, stock::text& why ) {

	const fbx_document& from = file.document;
	const char* names [ 3 ] = { "d|X", "d|Y", "d|Z" };

	for ( int32_t link = file.objects [ layers [ at ].object ].first_down; link >= 0; link = file.links [ link ].next_down ) {

		int32_t holder = file.links [ link ].child;
		int32_t offset = -1;

		if ( file.objects [ holder ].kind != fbx_class::CURVE_NODE )
			continue;

		if ( !fbx_morph_track_find ( file, holder, at, shaped, range, why ) )
			return false;

		int32_t found = fbx_track_find ( file, holder, tracks, track_of, offset );

		if ( found < 0 )
			continue;

		fbx_track_part& part = fbx_track_part_of ( tracks [ found ], layers [ at ], at );

		part.given [ offset / 3 ] = true;

		for ( int32_t k = 0; k < 3; k++ ) {

			double given = fbx_real_of ( from, fbx_object_property ( file, holder, names [ k ], true ), 4, part.base [ offset + k ] );

			part.base [ offset + k ] = stock::is_finite ( given ) ? given : part.base [ offset + k ];

		}

		for ( int32_t down = file.objects [ holder ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			int32_t curve = file.links [ down ].child;
			int32_t k = fbx_link_named ( file, down, "d|X" ) ? 0 : fbx_link_named ( file, down, "d|Y" ) ? 1 : fbx_link_named ( file, down, "d|Z" ) ? 2 : -1;

			if ( file.objects [ curve ].kind != fbx_class::CURVE || k < 0 )
				continue;

			fbx_curve& loaded = part.curves [ offset + k ];

			if ( !fbx_curve_load ( file, curve, loaded, why ) )
				return false;

			part.moving [ offset + k ] = loaded.keys > 0;

			if ( loaded.keys > 0 )
				fbx_range_add ( from, loaded, range );

		}

	}

	return true;

}
bool models::fbx_clip ( fbx_file& file, int32_t stack, model& out, stock::text& why ) {

	const fbx_document& from = file.document;
	stock::list < fbx_motion_layer > layers;
	stock::list < fbx_track > tracks;
	stock::list < int32_t > track_of;
	stock::list < fbx_morph_track > shaped;
	fbx_range range;
	model_clip clip;

	clip.name = fbx_object_name ( file, stack );
	track_of.fill ( out.nodes.count ( ), -1 );

	if ( !fbx_layers ( file, stack, layers, why ) )
		return false;

	for ( int32_t i = 0; i < layers.count ( ); i++ )
		if ( !fbx_layer_read ( file, layers, i, tracks, track_of, shaped, range, why ) )
			return false;

	for ( int32_t node = 0; node < out.nodes.count ( ); node++ ) {

		int32_t above = file.placings [ node ].inherit != FBX_INHERIT_ALL && out.nodes [ node ].parent >= 0 ? track_of [ out.nodes [ node ].parent ] : -1;

		if ( above >= 0 )
			fbx_track_open ( file, node, tracks, track_of );

	}

	for ( fbx_track& track : tracks ) {

		track.layered = track.parts.count ( ) > 1;

		for ( const fbx_track_part& part : track.parts ) {

			track.layered = track.layered || layers [ part.layer ].fading;

			for ( int32_t k = 0; k < FBX_COMPONENTS; k++ )
				track.stepped = track.stepped && !layers [ part.layer ].fading && ( !part.moving [ k ] || part.curves [ k ].stepped );

		}

	}
	int64_t start = fbx_object_whole ( file, stack, "LocalStart", 0 );
	int64_t stop = fbx_object_whole ( file, stack, "LocalStop", 0 );

	if ( stop <= start ) {

		start = fbx_object_whole ( file, stack, "ReferenceStart", 0 );
		stop = fbx_object_whole ( file, stack, "ReferenceStop", 0 );

	}

	if ( stop <= start && range.keyed ) {

		start = range.first;
		stop = range.last;

	}

	if ( stop < start )
		stop = start;

	clip.length = static_cast < float > ( static_cast < double > ( stop - start ) / static_cast < double > ( FBX_TICKS_PER_SECOND ) );
	clip.start = static_cast < float > ( static_cast < double > ( start ) / static_cast < double > ( FBX_TICKS_PER_SECOND ) );
	clip.rate = static_cast < float > ( file.frames );

	stock::list < int64_t > times;

	for ( const fbx_track& track : tracks ) {

		int32_t parent = file.placings [ track.node ].inherit != FBX_INHERIT_ALL ? out.nodes [ track.node ].parent : -1;
		const fbx_track* above = parent >= 0 && track_of [ parent ] >= 0 ? &tracks [ track_of [ parent ] ] : nullptr;

		fbx_track_times ( from, layers, track, start, stop, file.frames, times );

		if ( above ) {

			stock::list < int64_t > more;

			fbx_track_times ( from, layers, *above, start, stop, file.frames, more );
			fbx_times_join ( times, more );

		}

		fbx_track_bake ( file, layers, track, above, parent, times, start, clip );

	}

	for ( int32_t node = 0; !shaped.empty ( ) && node < out.nodes.count ( ); node++ )
		if ( !out.nodes [ node ].weights.empty ( ) )
			fbx_morph_bake ( file, layers, shaped, node, out.nodes [ node ].weights.count ( ), start, stop, clip );

	out.clips.push ( stock::move ( clip ) );

	return true;

}

void models::fbx_times_join ( stock::list < int64_t >& times, const stock::list < int64_t >& more ) {

	stock::list < int64_t > both;
	int32_t a = 0;
	int32_t b = 0;

	while ( ( a < times.count ( ) || b < more.count ( ) ) && both.count ( ) < FBX_SAMPLES_MOST ) {

		int64_t next = b >= more.count ( ) || ( a < times.count ( ) && times [ a ] <= more [ b ] ) ? times [ a ] : more [ b ];

		both.push ( next );
		a += a < times.count ( ) && times [ a ] == next ? 1 : 0;
		b += b < more.count ( ) && more [ b ] == next ? 1 : 0;

	}

	times = stock::move ( both );

}

void models::fbx_track_sample ( const fbx_document& from, const stock::list < fbx_motion_layer >& layers, const fbx_track& track, int64_t time, double* out ) {

	for ( int32_t k = 0; k < FBX_COMPONENTS; k++ )
		out [ k ] = track.rest [ k ];

	for ( const fbx_track_part& part : track.parts ) {

		const fbx_motion_layer& layer = layers [ part.layer ];
		double weight = fbx_layer_weight ( from, layer, time );
		double over [ FBX_COMPONENTS ] = { };

		for ( int32_t k = 0; k < FBX_COMPONENTS; k++ ) {

			double value = part.moving [ k ] ? fbx_curve_value ( from, part.curves [ k ], time ) : part.base [ k ];

			over [ k ] = stock::is_finite ( value ) ? value : part.base [ k ];

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( part.given [ 0 ] )
				out [ k ] = fbx_layer_mix ( layer, weight, out [ k ], over [ k ] );

			if ( part.given [ 2 ] )
				out [ 6 + k ] = fbx_layer_mix_size ( layer, weight, out [ 6 + k ], over [ 6 + k ] );

		}

		if ( part.given [ 1 ] )
			fbx_layer_mix_turn ( layer, weight, track.order, over + 3, out + 3 );

	}

}
void models::fbx_track_times ( const fbx_document& from, const stock::list < fbx_motion_layer >& layers, const fbx_track& track, int64_t start, int64_t stop, double frames, stock::list < int64_t >& out ) {

	stock::list < int64_t > keys;
	bool cubic = track.layered && !track.stepped;

	out.clear ( );
	keys.push ( start );
	keys.push ( stop );

	for ( const fbx_track_part& part : track.parts )
		for ( int32_t k = 0; k < FBX_COMPONENTS; k++ ) {

			const fbx_curve& curve = part.curves [ k ];

			cubic = cubic || ( part.moving [ k ] && curve.cubic );

			for ( int32_t i = 0; part.moving [ k ] && i < curve.keys && keys.count ( ) < FBX_SAMPLES_MOST; i++ ) {

				int64_t time = fbx_whole_at ( from, curve.times, i );

				if ( time > start && time < stop )
					keys.push ( time );

			}

		}

	stock::sort_stable ( keys, [ ] ( int64_t a, int64_t b ) { return a < b; } );

	int64_t frame = static_cast < int64_t > ( static_cast < double > ( FBX_TICKS_PER_SECOND ) / ( frames > 0.0 ? frames : FBX_FRAMES_DEFAULT ) );
	double before [ FBX_COMPONENTS ] = { };
	double after [ FBX_COMPONENTS ] = { };

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {

		if ( i > 0 && keys [ i ] == keys [ i - 1 ] )
			continue;

		out.push ( keys [ i ] );

		int32_t next = i + 1;

		while ( next < keys.count ( ) && keys [ next ] == keys [ i ] )
			next++;

		if ( next >= keys.count ( ) )
			break;

		int64_t early = keys [ i ];
		int64_t late = keys [ next ];
		double pieces = 1.0;

		if ( cubic && frame > 0 )
			pieces = stock::ceil ( static_cast < double > ( late - early ) / static_cast < double > ( frame ) );

		fbx_track_sample ( from, layers, track, early, before );
		fbx_track_sample ( from, layers, track, late, after );

		for ( int32_t k = 3; k < 6; k++ )
			pieces = stock::max ( pieces, stock::ceil ( stock::abs ( after [ k ] - before [ k ] ) / FBX_TURN_STEP ) );

		int32_t steps = static_cast < int32_t > ( stock::min ( pieces, static_cast < double > ( FBX_STEPS_MOST ) ) );

		for ( int32_t p = 1; p < steps && out.count ( ) < FBX_SAMPLES_MOST; p++ )
			out.push ( early + static_cast < int64_t > ( static_cast < double > ( late - early ) * p / steps ) );

	}

}

void models::fbx_track_bake ( const fbx_file& file, const stock::list < fbx_motion_layer >& layers, const fbx_track& track, const fbx_track* above, int32_t parent, const stock::list < int64_t >& times, int64_t start, model_clip& clip ) {

	const fbx_placing& placing = file.placings [ track.node ];
	model_channel moves;
	model_channel turns;
	model_channel sizes;
	stock::quaternion last;
	double still [ 3 ] = { 1.0, 1.0, 1.0 };

	for ( int32_t k = 0; k < 3 && parent >= 0; k++ )
		still [ k ] = file.placings [ parent ].size [ k ];

	moves.node = turns.node = sizes.node = track.node;
	moves.path = MODEL_MOVE;
	turns.path = MODEL_TURN;
	sizes.path = MODEL_SIZE;
	moves.blend = turns.blend = sizes.blend = track.stepped && ( !above || above->stepped ) ? MODEL_STEP : MODEL_LINEAR;

	for ( int32_t i = 0; i < times.count ( ); i++ ) {

		double values [ FBX_COMPONENTS ] = { };

		double over [ FBX_COMPONENTS ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, still [ 0 ], still [ 1 ], still [ 2 ] };

		fbx_track_sample ( file.document, layers, track, times [ i ], values );

		if ( above )
			fbx_track_sample ( file.document, layers, *above, times [ i ], over );

		stock::transform split = model_split ( fbx_to_lathe ( file, fbx_inherited ( placing, fbx_local ( placing, values, values + 3, values + 6 ), over + 6 ) ) );
		float seconds = static_cast < float > ( static_cast < double > ( times [ i ] - start ) / static_cast < double > ( FBX_TICKS_PER_SECOND ) );

		if ( i > 0 && stock::dot ( split.rotation, last ) < 0.0f )
			split.rotation = { -split.rotation.x, -split.rotation.y, -split.rotation.z, -split.rotation.w };

		last = split.rotation;
		moves.times.push ( seconds );
		turns.times.push ( seconds );
		sizes.times.push ( seconds );
		moves.values.push ( split.position.x );
		moves.values.push ( split.position.y );
		moves.values.push ( split.position.z );
		turns.values.push ( split.rotation.x );
		turns.values.push ( split.rotation.y );
		turns.values.push ( split.rotation.z );
		turns.values.push ( split.rotation.w );
		sizes.values.push ( split.scale.x );
		sizes.values.push ( split.scale.y );
		sizes.values.push ( split.scale.z );

	}

	stock::transform rest = model_split ( fbx_to_lathe ( file, fbx_inherited ( placing, fbx_local ( placing, placing.move, placing.turn, placing.size ), still ) ) );
	float rest_move [ 3 ] = { rest.position.x, rest.position.y, rest.position.z };
	float rest_turn [ 4 ] = { rest.rotation.x, rest.rotation.y, rest.rotation.z, rest.rotation.w };
	float rest_size [ 3 ] = { rest.scale.x, rest.scale.y, rest.scale.z };

	if ( !fbx_channel_still ( moves, rest_move, 3 ) )
		clip.channels.push ( stock::move ( moves ) );

	if ( !fbx_channel_still ( turns, rest_turn, 4 ) )
		clip.channels.push ( stock::move ( turns ) );

	if ( !fbx_channel_still ( sizes, rest_size, 3 ) )
		clip.channels.push ( stock::move ( sizes ) );

}

bool models::fbx_channel_still ( const model_channel& channel, const float* rest, int32_t parts ) {

	for ( int32_t i = 0; i < channel.times.count ( ); i++ ) {

		const float* value = channel.values.data ( ) + i * parts;
		float sign = 1.0f;

		if ( parts == 4 && value [ 0 ] * rest [ 0 ] + value [ 1 ] * rest [ 1 ] + value [ 2 ] * rest [ 2 ] + value [ 3 ] * rest [ 3 ] < 0.0f )
			sign = -1.0f;

		for ( int32_t c = 0; c < parts; c++ )
			if ( stock::abs ( value [ c ] * sign - rest [ c ] ) > 0.000001f * stock::max ( 1.0f, stock::abs ( rest [ c ] ) ) )
				return false;

	}

	return true;

}