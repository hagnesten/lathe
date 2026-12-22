#include "models/fbx/motion/motion.h"
#include "models/fbx/morphs/morphs.h"
#include "models/fbx/nodes/nodes.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_clips ( fbx_file& file, model& out, stock::text& why ) {

	for ( int32_t s = 0; s < file.objects.count ( ); s++ )
		if ( file.objects [ s ].kind == fbx_class::STACK && !fbx_clip ( file, s, out, why ) )
			return false;

	return true;

}

void models::fbx_range_add ( const fbx_document& from, const fbx_curve& curve, fbx_range& range ) {

	int64_t early = fbx_whole_at ( from, curve.times, 0 );
	int64_t late = fbx_whole_at ( from, curve.times, curve.keys - 1 );

	range.first = range.keyed ? stock::min ( range.first, early ) : early;
	range.last = range.keyed ? stock::max ( range.last, late ) : late;
	range.keyed = true;

}

int32_t models::fbx_track_find ( fbx_file& file, int32_t holder, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of, int32_t& offset ) {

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

	int32_t node = file.objects [ target ].node;

	if ( track_of [ node ] >= 0 )
		return track_of [ node ];

	fbx_track made;
	const fbx_placing& placing = file.placings [ node ];

	made.node = node;

	for ( int32_t k = 0; k < 3; k++ ) {

		made.base [ k ] = placing.move [ k ];
		made.base [ 3 + k ] = placing.turn [ k ];
		made.base [ 6 + k ] = placing.size [ k ];

	}

	track_of [ node ] = tracks.count ( );
	tracks.push ( stock::move ( made ) );

	return track_of [ node ];

}

bool models::fbx_clip ( fbx_file& file, int32_t stack, model& out, stock::text& why ) {

	const fbx_document& from = file.document;
	const char* parts [ 3 ] = { "d|X", "d|Y", "d|Z" };
	int32_t layer = fbx_down ( file, stack, fbx_class::LAYER );
	stock::list < fbx_track > tracks;
	stock::list < int32_t > track_of;
	stock::list < fbx_morph_track > shaped;
	fbx_range range;
	model_clip clip;

	clip.name = fbx_object_name ( file, stack );
	track_of.fill ( out.nodes.count ( ), -1 );

	for ( int32_t at = layer >= 0 ? file.objects [ layer ].first_down : -1; at >= 0; at = file.links [ at ].next_down ) {

		int32_t holder = file.links [ at ].child;
		int32_t offset = -1;

		if ( file.objects [ holder ].kind != fbx_class::CURVE_NODE )
			continue;

		if ( !fbx_morph_track_find ( file, holder, shaped, range, why ) )
			return false;

		int32_t found = fbx_track_find ( file, holder, tracks, track_of, offset );

		if ( found < 0 )
			continue;

		fbx_track& track = tracks [ found ];

		for ( int32_t k = 0; k < 3; k++ ) {

			double given = fbx_real_of ( from, fbx_object_property ( file, holder, parts [ k ], true ), 4, track.base [ offset + k ] );

			track.base [ offset + k ] = stock::is_finite ( given ) ? given : track.base [ offset + k ];

		}

		for ( int32_t down = file.objects [ holder ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			int32_t curve = file.links [ down ].child;
			int32_t k = fbx_link_named ( file, down, "d|X" ) ? 0 : fbx_link_named ( file, down, "d|Y" ) ? 1 : fbx_link_named ( file, down, "d|Z" ) ? 2 : -1;

			if ( file.objects [ curve ].kind != fbx_class::CURVE || k < 0 )
				continue;

			fbx_curve& loaded = track.curves [ offset + k ];

			if ( !fbx_curve_load ( file, curve, loaded, why ) )
				return false;

			track.moving [ offset + k ] = loaded.keys > 0;

			if ( loaded.keys > 0 )
				fbx_range_add ( from, loaded, range );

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

	stock::list < int64_t > times;

	for ( const fbx_track& track : tracks ) {

		fbx_track_times ( from, track, start, stop, file.frames, times );
		fbx_track_bake ( file, track, times, start, clip );

	}

	for ( int32_t node = 0; !shaped.empty ( ) && node < out.nodes.count ( ); node++ )
		if ( !out.nodes [ node ].weights.empty ( ) )
			fbx_morph_bake ( file, shaped, node, out.nodes [ node ].weights.count ( ), start, stop, clip );

	out.clips.push ( stock::move ( clip ) );

	return true;

}

bool models::fbx_curve_load ( const fbx_file& file, int32_t curve, fbx_curve& out, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t element = file.objects [ curve ].element;
	const fbx_value* refs = fbx_array_of ( from, element, "KeyAttrRefCount" );

	out = fbx_curve ( );
	out.times = fbx_array_of ( from, element, "KeyTime" );
	out.values = fbx_array_of ( from, element, "KeyValueFloat" );
	out.flags = fbx_array_of ( from, element, "KeyAttrFlags" );
	out.data = fbx_array_of ( from, element, "KeyAttrDataFloat" );

	int32_t keys = fbx_array_count ( out.times );
	int32_t attrs = fbx_array_count ( refs );

	if ( keys != fbx_array_count ( out.values ) ) {

		why = stock::text ( stock::writer ( ).add ( "an animation curve has " ).number ( keys ).add ( " key times and " ).number ( fbx_array_count ( out.values ) ).add ( " values" ).get ( ) );

		return false;

	}

	int32_t attr = 0;
	int64_t used = 0;

	for ( int32_t k = 0; k < keys; k++ ) {

		if ( k > 0 && fbx_whole_at ( from, out.times, k ) < fbx_whole_at ( from, out.times, k - 1 ) ) {

			why = stock::text ( "an animation curve's keys go back in time" );

			return false;

		}

		while ( attr < attrs && used >= fbx_whole_at ( from, refs, attr ) ) {

			attr++;
			used = 0;

		}

		out.attrs.push ( attr < attrs ? attr : ( fbx_array_count ( out.flags ) > 0 ? fbx_array_count ( out.flags ) - 1 : -1 ) );
		used++;

		int32_t flags = fbx_curve_flags ( from, out, k );

		out.cubic = out.cubic || ( flags & FBX_KEY_CUBIC ) != 0;
		out.stepped = out.stepped && ( k == keys - 1 || ( flags & FBX_KEY_CONSTANT ) != 0 );

	}

	out.keys = keys;

	return true;

}

int32_t models::fbx_curve_flags ( const fbx_document& from, const fbx_curve& curve, int32_t key ) {

	int32_t attr = key >= 0 && key < curve.attrs.count ( ) ? curve.attrs [ key ] : -1;

	return attr >= 0 && attr < fbx_array_count ( curve.flags ) ? static_cast < int32_t > ( fbx_whole_at ( from, curve.flags, attr ) ) : FBX_KEY_LINEAR;

}

double models::fbx_curve_value ( const fbx_document& from, const fbx_curve& curve, int64_t time ) {

	int32_t keys = curve.keys;

	if ( keys == 0 )
		return 0.0;

	if ( keys == 1 || time <= fbx_whole_at ( from, curve.times, 0 ) )
		return fbx_real_at ( from, curve.values, 0 );

	if ( time >= fbx_whole_at ( from, curve.times, keys - 1 ) )
		return fbx_real_at ( from, curve.values, keys - 1 );

	int32_t low = 0;
	int32_t high = keys - 1;

	while ( high - low > 1 ) {

		int32_t half = low + ( high - low ) / 2;

		if ( fbx_whole_at ( from, curve.times, half ) <= time )
			low = half;
		else
			high = half;

	}

	int64_t early = fbx_whole_at ( from, curve.times, low );
	int64_t late = fbx_whole_at ( from, curve.times, high );
	double before = fbx_real_at ( from, curve.values, low );
	double after = fbx_real_at ( from, curve.values, high );
	int32_t flags = fbx_curve_flags ( from, curve, low );

	if ( ( flags & FBX_KEY_CONSTANT ) != 0 )
		return ( flags & FBX_KEY_NEXT ) != 0 ? after : before;

	if ( late <= early )
		return after;

	double s = static_cast < double > ( time - early ) / static_cast < double > ( late - early );

	if ( ( flags & FBX_KEY_CUBIC ) == 0 )
		return before + ( after - before ) * s;

	int32_t attr = curve.attrs [ low ];
	double gap = static_cast < double > ( late - early ) / static_cast < double > ( FBX_TICKS_PER_SECOND );
	double leaving = attr >= 0 ? fbx_real_at ( from, curve.data, attr * 4 ) : 0.0;
	double arriving = attr >= 0 ? fbx_real_at ( from, curve.data, attr * 4 + 1 ) : 0.0;
	double s2 = s * s;
	double s3 = s2 * s;

	leaving = stock::is_finite ( leaving ) ? leaving : 0.0;
	arriving = stock::is_finite ( arriving ) ? arriving : 0.0;

	return ( 2.0 * s3 - 3.0 * s2 + 1.0 ) * before + ( s3 - 2.0 * s2 + s ) * gap * leaving + ( -2.0 * s3 + 3.0 * s2 ) * after + ( s3 - s2 ) * gap * arriving;

}

void models::fbx_track_sample ( const fbx_document& from, const fbx_track& track, int64_t time, double* out ) {

	for ( int32_t k = 0; k < FBX_COMPONENTS; k++ ) {

		double value = track.moving [ k ] ? fbx_curve_value ( from, track.curves [ k ], time ) : track.base [ k ];

		out [ k ] = stock::is_finite ( value ) ? value : track.base [ k ];

	}

}

void models::fbx_track_times ( const fbx_document& from, const fbx_track& track, int64_t start, int64_t stop, double frames, stock::list < int64_t >& out ) {

	stock::list < int64_t > keys;
	bool cubic = false;

	out.clear ( );
	keys.push ( start );
	keys.push ( stop );

	for ( int32_t k = 0; k < FBX_COMPONENTS; k++ ) {

		if ( !track.moving [ k ] )
			continue;

		const fbx_curve& curve = track.curves [ k ];

		cubic = cubic || curve.cubic;

		for ( int32_t i = 0; i < curve.keys && keys.count ( ) < FBX_SAMPLES_MOST; i++ ) {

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

		fbx_track_sample ( from, track, early, before );
		fbx_track_sample ( from, track, late, after );

		for ( int32_t k = 3; k < 6; k++ )
			pieces = stock::max ( pieces, stock::ceil ( stock::abs ( after [ k ] - before [ k ] ) / FBX_TURN_STEP ) );

		int32_t steps = static_cast < int32_t > ( stock::min ( pieces, static_cast < double > ( FBX_STEPS_MOST ) ) );

		for ( int32_t p = 1; p < steps && out.count ( ) < FBX_SAMPLES_MOST; p++ )
			out.push ( early + static_cast < int64_t > ( static_cast < double > ( late - early ) * p / steps ) );

	}

}

void models::fbx_track_bake ( const fbx_file& file, const fbx_track& track, const stock::list < int64_t >& times, int64_t start, model_clip& clip ) {

	const fbx_placing& placing = file.placings [ track.node ];
	model_channel moves;
	model_channel turns;
	model_channel sizes;
	stock::quaternion last;
	bool stepped = true;

	for ( int32_t k = 0; k < FBX_COMPONENTS; k++ )
		stepped = stepped && ( !track.moving [ k ] || track.curves [ k ].stepped );

	moves.node = turns.node = sizes.node = track.node;
	moves.path = MODEL_MOVE;
	turns.path = MODEL_TURN;
	sizes.path = MODEL_SIZE;
	moves.blend = turns.blend = sizes.blend = stepped ? MODEL_STEP : MODEL_LINEAR;

	for ( int32_t i = 0; i < times.count ( ); i++ ) {

		double values [ FBX_COMPONENTS ] = { };

		fbx_track_sample ( file.document, track, times [ i ], values );

		stock::transform split = fbx_split ( fbx_to_lathe ( file, fbx_local ( placing, values, values + 3, values + 6 ) ) );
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

	stock::transform rest = fbx_split ( fbx_to_lathe ( file, fbx_local ( placing, placing.move, placing.turn, placing.size ) ) );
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