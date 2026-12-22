#include "models/fbx/morphs/morphs.h"
#include "models/fbx/motion/motion.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_morphs ( fbx_file& file, int32_t geometry, int32_t node, const fbx_mesh_run& run, const stock::matrix4& placed, bool bound, model& out, stock::text& why ) {

	for ( int32_t at = node >= 0 ? file.objects [ geometry ].first_down : -1; at >= 0; at = file.links [ at ].next_down ) {

		int32_t blend = file.links [ at ].child;

		if ( file.objects [ blend ].kind != fbx_class::BLEND )
			continue;

		for ( int32_t down = file.objects [ blend ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			int32_t channel = file.links [ down ].child;

			if ( file.objects [ channel ].kind == fbx_class::CHANNEL && !fbx_morph_channel_read ( file, channel, node, run, placed, bound, out, why ) )
				return false;

		}

	}

	return true;

}

bool models::fbx_morph_channel_read ( fbx_file& file, int32_t channel, int32_t node, const fbx_mesh_run& run, const stock::matrix4& placed, bool bound, model& out, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t element = file.objects [ channel ].element;
	const fbx_value* full = fbx_array_of ( from, element, "FullWeights" );
	stock::text name = fbx_object_name ( file, channel );
	stock::list < int32_t > shapes;
	fbx_morph_channel made;
	bool rising = true;

	for ( int32_t at = file.objects [ channel ].first_down; at >= 0; at = file.links [ at ].next_down )
		if ( file.objects [ file.links [ at ].child ].kind == fbx_class::SHAPE )
			shapes.push ( file.links [ at ].child );

	if ( shapes.empty ( ) )
		return true;

	if ( out.nodes [ node ].weights.count ( ) + shapes.count ( ) > MODEL_MORPHS_MOST ) {

		why = stock::writer ( ).add ( "the mesh " ).add ( out.nodes [ node ].name ).add ( " has more than " ).number ( MODEL_MORPHS_MOST ).add ( " blend shapes" ).take ( );

		return false;

	}

	made.object = channel;
	made.node = node;
	made.first = out.nodes [ node ].weights.count ( );
	made.rest = fbx_object_real ( file, channel, "DeformPercent", fbx_real_of ( from, fbx_child ( from, element, "DeformPercent" ), 0, 0.0 ) );
	made.rest = stock::is_finite ( made.rest ) ? made.rest : 0.0;

	for ( int32_t i = 0; i < shapes.count ( ); i++ ) {

		double stop = fbx_array_count ( full ) == shapes.count ( ) ? fbx_real_at ( from, full, i ) : 0.0;

		rising = rising && stock::is_finite ( stop ) && stop > ( i > 0 ? made.stops [ i - 1 ] : 0.0 );
		made.stops.push ( stop );

	}

	for ( int32_t i = 0; !rising && i < made.stops.count ( ); i++ )
		made.stops [ i ] = FBX_WEIGHT_FULL * ( i + 1 ) / made.stops.count ( );

	for ( int32_t i = 0; i < shapes.count ( ); i++ ) {

		model_morph morph;

		morph.node = node;
		morph.target = made.first + i;
		morph.bound = bound;

		if ( !fbx_morph_shape ( file, shapes [ i ], run, placed, morph, why ) ) {

			why = stock::writer ( ).add ( "in the blend shape " ).add ( name ).add ( ", " ).add ( why ).take ( );

			return false;

		}

		out.nodes [ node ].morph_names.push ( i + 1 == shapes.count ( ) ? name : stock::writer ( ).add ( name ).letter ( ' ' ).fixed ( made.stops [ i ], 0 ).take ( ) );
		out.nodes [ node ].weights.push ( 0.0f );

		if ( morph.count > 0 )
			out.morphs.push ( stock::move ( morph ) );

	}

	fbx_morph_weights ( made, made.rest, out.nodes [ node ].weights.data ( ) + made.first );
	file.morphs.push ( stock::move ( made ) );

	return true;

}

bool models::fbx_morph_shape ( const fbx_file& file, int32_t shape, const fbx_mesh_run& run, const stock::matrix4& placed, model_morph& made, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t element = file.objects [ shape ].element;
	const fbx_value* indexes = fbx_array_of ( from, element, "Indexes" );
	const fbx_value* points = fbx_array_of ( from, element, "Vertices" );
	const fbx_value* normals = fbx_array_of ( from, element, "Normals" );
	int32_t count = fbx_array_count ( indexes );
	stock::list < int32_t > held;
	stock::matrix3 turning;
	int32_t last = -1;
	bool facing = false;

	if ( fbx_array_count ( points ) < static_cast < int64_t > ( count ) * 3 ) {

		why = stock::writer ( ).number ( count ).add ( " points move but only " ).number ( fbx_array_count ( points ) / 3 ).add ( " say how far" ).take ( );

		return false;

	}

	held.fill ( run.point_count, -1 );

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t point = fbx_whole_at ( from, indexes, i );

		if ( point < 0 || point >= run.point_count ) {

			why = stock::writer ( ).add ( "point " ).number ( point ).add ( " of " ).number ( run.point_count ).add ( " moves" ).take ( );

			return false;

		}

		held [ static_cast < int32_t > ( point ) ] = i;

	}

	for ( int32_t i = 0; run.normals.data && fbx_array_count ( normals ) >= static_cast < int64_t > ( count ) * 3 && i < count * 3 && !facing; i++ )
		facing = fbx_number ( from, normals, i ) != 0.0f;

	made.first_vertex = run.base;

	for ( int32_t v = 0; v < run.point_of.count ( ); v++ ) {

		if ( held [ run.point_of [ v ] ] < 0 )
			continue;

		if ( last < 0 )
			made.first_vertex = run.base + v;

		last = run.base + v;

	}

	if ( last < 0 )
		return true;

	if ( !stock::normal_matrix ( placed, turning ) )
		turning = stock::upper ( placed );

	made.count = last - made.first_vertex + 1;
	made.positions.reserve ( made.count * 3 );

	for ( int32_t v = made.first_vertex - run.base; v <= last - run.base; v++ ) {

		int32_t at = held [ run.point_of [ v ] ];
		const float* plain = run.made [ v ].normal;
		stock::vector3 before = { plain [ 0 ], plain [ 1 ], plain [ 2 ] };
		stock::vector3 moved;
		stock::vector3 turned;

		if ( at >= 0 )
			moved = stock::transform_vector ( placed, { fbx_number ( from, points, at * 3 ), fbx_number ( from, points, at * 3 + 1 ), fbx_number ( from, points, at * 3 + 2 ) } );

		if ( at >= 0 && facing )
			turned = stock::normalize ( turning * ( before + stock::vector3 { fbx_number ( from, normals, at * 3 ), fbx_number ( from, normals, at * 3 + 1 ), fbx_number ( from, normals, at * 3 + 2 ) } ) ) - stock::normalize ( turning * before );

		made.positions.push ( moved.x );
		made.positions.push ( moved.y );
		made.positions.push ( moved.z );

		if ( !facing )
			continue;

		made.normals.push ( turned.x );
		made.normals.push ( turned.y );
		made.normals.push ( turned.z );

	}

	return true;

}

void models::fbx_morph_weights ( const fbx_morph_channel& channel, double percent, float* out ) {

	int32_t count = channel.stops.count ( );
	int32_t at = 0;

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = 0.0f;

	while ( at < count && percent > channel.stops [ at ] )
		at++;

	if ( at == 0 || at == count ) {

		int32_t end = at == 0 ? 0 : count - 1;

		out [ end ] = static_cast < float > ( percent / channel.stops [ end ] );

		return;

	}

	double part = ( percent - channel.stops [ at - 1 ] ) / ( channel.stops [ at ] - channel.stops [ at - 1 ] );

	out [ at - 1 ] = static_cast < float > ( 1.0 - part );
	out [ at ] = static_cast < float > ( part );

}

bool models::fbx_morph_track_find ( const fbx_file& file, int32_t holder, int32_t layer, stock::list < fbx_morph_track >& tracks, fbx_range& keyed, stock::text& why ) {

	for ( int32_t up = file.objects [ holder ].first_up; up >= 0; up = file.links [ up ].next_up ) {

		int32_t channel = file.links [ up ].parent;

		if ( channel < 0 || file.objects [ channel ].kind != fbx_class::CHANNEL )
			continue;

		for ( int32_t down = file.objects [ holder ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			int32_t curve = file.links [ down ].child;
			fbx_morph_track made;

			if ( file.objects [ curve ].kind != fbx_class::CURVE || !fbx_link_named ( file, down, FBX_WEIGHT_CURVE ) )
				continue;

			if ( !fbx_curve_load ( file, curve, made.curve, why ) )
				return false;

			if ( made.curve.keys == 0 )
				continue;

			made.channel = channel;
			made.layer = layer;
			fbx_range_add ( file.document, made.curve, keyed );
			tracks.push ( stock::move ( made ) );

		}

	}

	return true;

}

void models::fbx_morph_times ( const fbx_document& from, const stock::list < fbx_morph_track >& tracks, int64_t start, int64_t stop, double frames, int32_t most, bool bent, stock::list < int64_t >& out ) {

	stock::list < int64_t > keys;
	int64_t frame = stock::max ( static_cast < int64_t > ( static_cast < double > ( FBX_TICKS_PER_SECOND ) / ( frames > 0.0 ? frames : FBX_FRAMES_DEFAULT ) ), static_cast < int64_t > ( 1 ) );

	keys.push ( start );
	keys.push ( stop );

	for ( const fbx_morph_track& track : tracks ) {

		bent = bent || track.curve.cubic;

		for ( int32_t i = 0; i < track.curve.keys && keys.count ( ) < most; i++ ) {

			int64_t time = fbx_whole_at ( from, track.curve.times, i );

			if ( time > start && time < stop )
				keys.push ( time );

		}

	}

	stock::sort_stable ( keys, [ ] ( int64_t a, int64_t b ) { return a < b; } );
	out.clear ( );

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {

		if ( i > 0 && keys [ i ] == keys [ i - 1 ] )
			continue;

		int64_t before = i > 0 ? keys [ i - 1 ] : keys [ i ];
		int64_t steps = bent ? stock::min ( ( keys [ i ] - before + frame - 1 ) / frame, static_cast < int64_t > ( FBX_STEPS_MOST ) ) : 1;

		for ( int64_t p = 1; p < steps && out.count ( ) < most; p++ )
			out.push ( before + static_cast < int64_t > ( static_cast < double > ( keys [ i ] - before ) * static_cast < double > ( p ) / static_cast < double > ( steps ) ) );

		out.push ( keys [ i ] );

	}

}

void models::fbx_morph_bake ( const fbx_file& file, const stock::list < fbx_motion_layer >& layers, const stock::list < fbx_morph_track >& tracks, int32_t node, int32_t targets, int64_t start, int64_t stop, model_clip& clip ) {

	const fbx_document& from = file.document;
	stock::list < fbx_morph_track > own;
	stock::list < int64_t > times;
	model_channel made;
	bool bent = false;
	bool stepped = true;

	for ( const fbx_morph_channel& channel : file.morphs )
		for ( int32_t i = 0; channel.node == node && i < tracks.count ( ); i++ ) {

			if ( tracks [ i ].channel != channel.object )
				continue;

			own.push ( tracks [ i ] );
			bent = bent || channel.stops.count ( ) > 1 || layers [ tracks [ i ].layer ].fading;
			stepped = stepped && tracks [ i ].curve.stepped && !layers [ tracks [ i ].layer ].fading;

		}

	if ( own.empty ( ) )
		return;

	made.node = node;
	made.path = MODEL_WEIGHTS;
	made.blend = stepped ? MODEL_STEP : MODEL_LINEAR;
	made.parts = targets;
	fbx_morph_times ( from, own, start, stop, file.frames, FBX_SAMPLES_MOST / targets, bent && !stepped, times );

	for ( int64_t time : times ) {

		int32_t row = made.values.count ( );

		made.times.push ( static_cast < float > ( static_cast < double > ( time - start ) / static_cast < double > ( FBX_TICKS_PER_SECOND ) ) );
		made.values.resize ( row + targets );

		for ( const fbx_morph_channel& channel : file.morphs ) {

			double percent = channel.rest;

			for ( int32_t i = 0; channel.node == node && i < own.count ( ); i++ ) {

				double over = own [ i ].channel == channel.object ? fbx_curve_value ( from, own [ i ].curve, time ) : 0.0;
				const fbx_motion_layer& layer = layers [ own [ i ].layer ];

				if ( own [ i ].channel == channel.object && stock::is_finite ( over ) )
					percent = fbx_layer_mix ( layer, fbx_layer_weight ( from, layer, time ), percent, over );

			}

			if ( channel.node == node )
				fbx_morph_weights ( channel, percent, made.values.data ( ) + row + channel.first );

		}

	}

	clip.channels.push ( stock::move ( made ) );

}