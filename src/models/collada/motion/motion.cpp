#include "models/collada/motion/motion.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"

bool models::collada_clips ( collada_scene& in, model& out, stock::text& why ) {

	stock::list < collada_channel > channels;
	stock::list < collada_span > spans;

	collada_channels ( in, channels );
	collada_spans ( in.file, channels, spans );

	for ( const collada_span& span : spans ) {

		model_clip clip;
		stock::list < stock::list < int32_t > > of_node;

		clip.name = span.name;
		clip.length = span.end - span.start;
		of_node.resize ( out.nodes.count ( ) );

		for ( int32_t c = 0; c < channels.count ( ); c++ )
			if ( collada_in_span ( in.file, channels [ c ], span ) )
				of_node [ channels [ c ].node ].push ( c );

		for ( int32_t node = 0; node < of_node.count ( ); node++ ) {

			stock::list < int32_t > moving;
			stock::list < int32_t > shaping;

			for ( int32_t c : of_node [ node ] )
				( channels [ c ].step >= 0 ? moving : shaping ).push ( c );

			if ( !moving.empty ( ) )
				collada_bake ( in, channels, moving, span, clip );

			if ( !shaping.empty ( ) )
				collada_bake_weights ( in, channels, shaping, span, out, clip );

			if ( !collada_work ( in, ( moving.count ( ) + shaping.count ( ) ) * 64ll, why ) )
				return false;

		}

		for ( const model_channel& channel : clip.channels )
			if ( !collada_work ( in, channel.values.count ( ), why ) )
				return false;

		if ( !clip.channels.empty ( ) )
			out.clips.push ( stock::move ( clip ) );

	}

	return true;

}

bool models::collada_curve_read ( const collada_file& file, int32_t sampler, collada_curve& out ) {

	collada_source times;
	collada_source values;
	collada_source bends [ 2 ];
	stock::list < stock::text > kinds;

	if ( !collada_numbers ( file, collada_input ( file, sampler, "INPUT" ), times ) || !collada_numbers ( file, collada_input ( file, sampler, "OUTPUT" ), values ) )
		return false;

	int32_t keys = stock::min ( times.numbers.count ( ) / times.width, values.numbers.count ( ) / values.width );

	out.width = values.width;

	for ( int32_t i = 0; i < keys; i++ ) {

		float time = times.numbers [ i * times.width ];

		if ( !out.times.empty ( ) && time <= out.times.back ( ) )
			return false;

		out.times.push ( time );

	}

	out.values = stock::move ( values.numbers );
	collada_source_names ( file, collada_input ( file, sampler, "INTERPOLATION" ), kinds );
	collada_numbers ( file, collada_input ( file, sampler, "IN_TANGENT" ), bends [ 0 ] );
	collada_numbers ( file, collada_input ( file, sampler, "OUT_TANGENT" ), bends [ 1 ] );

	bool bent = bends [ 0 ].width == bends [ 1 ].width && ( bends [ 0 ].width == out.width || bends [ 0 ].width == out.width * 2 ) && bends [ 0 ].numbers.count ( ) >= keys * bends [ 0 ].width && bends [ 1 ].numbers.count ( ) >= keys * bends [ 0 ].width;

	if ( bent ) {

		out.tangent = bends [ 0 ].width;
		out.arriving = stock::move ( bends [ 0 ].numbers );
		out.leaving = stock::move ( bends [ 1 ].numbers );

	}

	for ( int32_t i = 0; i < keys; i++ ) {

		bool curved = i < kinds.count ( ) && bent;

		out.kinds.push ( i < kinds.count ( ) && kinds [ i ] == "STEP" ? COLLADA_CURVE_STEP : curved && kinds [ i ] == "BEZIER" ? COLLADA_CURVE_BEZIER : curved && kinds [ i ] == "HERMITE" ? COLLADA_CURVE_HERMITE : COLLADA_CURVE_LINEAR );

	}

	return keys > 0;

}

int32_t models::collada_part ( const stock::text& member, collada_step_kind kind ) {

	const char* names [ 4 ] = { "X", "Y", "Z", "ANGLE" };
	int32_t at [ 2 ] = { 0, -1 };
	int32_t from = 0;

	if ( member.empty ( ) )
		return COLLADA_ALL;

	for ( int32_t k = 0; k < 4; k++ )
		if ( member == names [ k ] )
			return k;

	for ( int32_t k = 0; k < 2 && from < member.size ( ) && member [ from ] == '('; k++ ) {

		stock::scanned read = stock::scan_number ( member.get ( ) + from + 1, member.size ( ) - from - 1, at [ k ] );

		if ( !read.fine || at [ k ] < 0 || at [ k ] >= COLLADA_STEP_NUMBERS )
			return COLLADA_STEP_NUMBERS;

		from += read.used + 2;

	}

	if ( kind == collada_step_kind::MATRIX && at [ 1 ] >= 0 )
		return at [ 0 ] < 4 && at [ 1 ] < 4 ? at [ 1 ] * 4 + at [ 0 ] : COLLADA_STEP_NUMBERS;

	return from > 0 ? at [ 0 ] : COLLADA_STEP_NUMBERS;

}

bool models::collada_target ( const collada_scene& in, const stock::text& target, collada_channel& out ) {

	int32_t slash = target.find ( "/" );
	int32_t open = target.find ( "(" );
	int32_t dot = target.find ( ".", stock::max ( slash, 0 ) );
	int32_t end = dot >= 0 ? dot : open >= 0 ? open : target.size ( );
	stock::text member = dot >= 0 ? target.part ( dot + 1, target.size ( ) - dot - 1 ) : open >= 0 ? target.part ( open, target.size ( ) - open ) : stock::text ( );
	int32_t element = collada_find ( in.file, target.part ( 0, slash >= 0 ? slash : end ) );

	if ( element < 0 )
		return false;

	for ( const collada_morph_target& one : in.morphs ) {

		if ( element != one.weights && !( slash >= 0 && collada_under ( in.file, one.controller, element ) ) )
			continue;

		out.node = one.node;
		out.part = collada_part ( member, collada_step_kind::MOVE );

		return true;

	}

	stock::text sid = slash >= 0 && end > slash ? target.part ( slash + 1, end - slash - 1 ) : stock::text ( );

	for ( int32_t i = 0; i < in.placings.count ( ); i++ ) {

		if ( in.placings [ i ].node != element )
			continue;

		for ( int32_t s = 0; s < in.placings [ i ].steps.count ( ); s++ ) {

			if ( !( in.placings [ i ].steps [ s ].sid == sid ) )
				continue;

			out.node = i;
			out.step = s;
			out.part = collada_part ( member, in.placings [ i ].steps [ s ].kind );

			return out.part < COLLADA_STEP_NUMBERS;

		}

	}

	return false;

}

void models::collada_channels ( const collada_scene& in, stock::list < collada_channel >& out ) {

	const collada_file& file = in.file;

	for ( int32_t at = 0; at < file.document.nodes.count ( ); at++ ) {

		collada_channel made;

		if ( !collada_is ( file, at, "channel" ) || !collada_is ( file, file.document.nodes [ at ].parent, "animation" ) )
			continue;

		made.owner = file.document.nodes [ at ].parent;

		if ( collada_target ( in, collada_word ( file, at, "target" ), made ) && collada_curve_read ( file, collada_named ( file, at, "source" ), made.curve ) )
			out.push ( stock::move ( made ) );

	}

}

stock::text models::collada_motion_name ( const collada_file& file, int32_t animation ) {

	int32_t above = file.document.nodes [ animation ].parent;

	while ( above >= 0 && collada_is ( file, above, "animation" ) ) {

		animation = above;
		above = file.document.nodes [ animation ].parent;

	}

	return collada_word ( file, animation, "name" );

}

void models::collada_spans ( const collada_file& file, const stock::list < collada_channel >& channels, stock::list < collada_span >& out ) {

	for ( int32_t held = collada_library ( file, "library_animation_clips" ); held >= 0; held = collada_next ( file, held ) ) {

		for ( int32_t at = collada_child ( file, held, "animation_clip" ); at >= 0; at = collada_next ( file, at ) ) {

			collada_span made;
			stock::text start = collada_word ( file, at, "start" );
			stock::text end = collada_word ( file, at, "end" );

			made.name = collada_word ( file, at, "name" );
			stock::scan_real ( start.get ( ), start.size ( ), made.start );
			stock::scan_real ( end.get ( ), end.size ( ), made.end );

			if ( made.name.empty ( ) )
				made.name = collada_word ( file, at, "id" );

			for ( int32_t one = collada_child ( file, at, "instance_animation" ); one >= 0; one = collada_next ( file, one ) )
				made.owners.push ( collada_named ( file, one, "url" ) );

			if ( stock::is_finite ( made.start ) && stock::is_finite ( made.end ) && made.end > made.start )
				out.push ( stock::move ( made ) );

		}

	}

	if ( !out.empty ( ) || channels.empty ( ) )
		return;

	collada_span whole;

	whole.name = collada_motion_name ( file, channels [ 0 ].owner );
	whole.start = channels [ 0 ].curve.times [ 0 ];
	whole.end = channels [ 0 ].curve.times.back ( );

	for ( const collada_channel& one : channels ) {

		if ( whole.name.empty ( ) || collada_motion_name ( file, one.owner ) != whole.name )
			whole.name = stock::text ( "Motion" );

		whole.start = stock::min ( whole.start, one.curve.times [ 0 ] );
		whole.end = stock::max ( whole.end, one.curve.times.back ( ) );

	}

	out.push ( whole );

}

float models::collada_curve_bend ( const collada_curve& curve, int32_t key, float time, int32_t part ) {

	int32_t pair = curve.tangent == curve.width * 2 ? 2 : 1;
	float from = curve.times [ key ];
	float gap = curve.times [ key + 1 ] - from;
	float a = curve.values [ key * curve.width + part ];
	float b = curve.values [ ( key + 1 ) * curve.width + part ];
	const float* leaving = curve.leaving.data ( ) + key * curve.tangent + part * pair;
	const float* arriving = curve.arriving.data ( ) + ( key + 1 ) * curve.tangent + part * pair;
	float s = ( time - from ) / gap;

	if ( curve.kinds [ key ] == COLLADA_CURVE_HERMITE ) {

		float cube = s * s * s;
		float square = s * s;

		return ( 2.0f * cube - 3.0f * square + 1.0f ) * a + ( cube - 2.0f * square + s ) * leaving [ pair - 1 ] + ( 3.0f * square - 2.0f * cube ) * b + ( cube - square ) * arriving [ pair - 1 ];

	}

	if ( pair == 2 ) {

		float one = stock::clamp ( ( leaving [ 0 ] - from ) / gap, 0.0f, 1.0f );
		float two = stock::clamp ( ( arriving [ 0 ] - from ) / gap, 0.0f, 1.0f );
		float low = 0.0f;
		float high = 1.0f;
		float wanted = s;

		for ( int32_t i = 0; i < COLLADA_SOLVE_STEPS; i++ ) {

			s = ( low + high ) * 0.5f;

			float back = 1.0f - s;
			float reached = 3.0f * back * back * s * one + 3.0f * back * s * s * two + s * s * s;

			if ( reached < wanted )
				low = s;
			else
				high = s;

		}

	}

	float back = 1.0f - s;

	return back * back * back * a + 3.0f * back * back * s * leaving [ pair - 1 ] + 3.0f * back * s * s * arriving [ pair - 1 ] + s * s * s * b;

}

float models::collada_curve_value ( const collada_curve& curve, float time, int32_t part ) {

	int32_t keys = curve.times.count ( );
	int32_t low = 0;
	int32_t high = keys - 1;

	if ( time <= curve.times [ 0 ] )
		return curve.values [ part ];

	if ( time >= curve.times [ keys - 1 ] )
		return curve.values [ ( keys - 1 ) * curve.width + part ];

	while ( high - low > 1 ) {

		int32_t half = ( low + high ) / 2;

		if ( curve.times [ half ] <= time )
			low = half;
		else
			high = half;

	}

	float a = curve.values [ low * curve.width + part ];
	float b = curve.values [ high * curve.width + part ];

	if ( curve.kinds [ low ] == COLLADA_CURVE_STEP )
		return a;

	if ( curve.kinds [ low ] == COLLADA_CURVE_LINEAR )
		return a + ( b - a ) * ( time - curve.times [ low ] ) / ( curve.times [ high ] - curve.times [ low ] );

	return collada_curve_bend ( curve, low, time, part );

}

bool models::collada_in_span ( const collada_file& file, const collada_channel& channel, const collada_span& span ) {

	for ( int32_t owner : span.owners )
		if ( owner >= 0 && collada_under ( file, channel.owner, owner ) )
			return true;

	return span.owners.empty ( );

}

void models::collada_times ( const collada_scene& in, const stock::list < collada_channel >& channels, const stock::list < int32_t >& used, const collada_span& span, stock::list < float >& out ) {

	stock::list < float > keys;

	out.clear ( );
	keys.push ( span.start );
	keys.push ( span.end );

	for ( int32_t c : used ) {

		const collada_channel& one = channels [ c ];
		bool turning = one.step >= 0 && in.placings [ one.node ].steps [ one.step ].kind == collada_step_kind::TURN;

		for ( int32_t k = 0; k < one.curve.times.count ( ) && keys.count ( ) < COLLADA_SAMPLES_MOST; k++ ) {

			float time = one.curve.times [ k ];
			float gap = k > 0 ? time - one.curve.times [ k - 1 ] : 0.0f;
			int32_t kind = k > 0 ? one.curve.kinds [ k - 1 ] : COLLADA_CURVE_LINEAR;
			double pieces = kind >= COLLADA_CURVE_BEZIER ? static_cast < double > ( gap ) / COLLADA_FRAME : 1.0;

			for ( int32_t v = 0; k > 0 && turning && kind != COLLADA_CURVE_STEP && v < one.curve.width; v++ )
				pieces = stock::max ( pieces, static_cast < double > ( stock::abs ( one.curve.values [ k * one.curve.width + v ] - one.curve.values [ ( k - 1 ) * one.curve.width + v ] ) / COLLADA_TURN_STEP ) );

			int32_t steps = static_cast < int32_t > ( stock::clamp ( stock::ceil ( pieces ), 1.0, 1024.0 ) );

			for ( int32_t p = 1; p <= steps; p++ ) {

				float at = p == steps ? time : time - gap * static_cast < float > ( steps - p ) / static_cast < float > ( steps );

				if ( at > span.start && at < span.end )
					keys.push ( at );

			}

			if ( kind == COLLADA_CURVE_STEP && time - gap * 0.001f > span.start && time < span.end )
				keys.push ( time - gap * 0.001f );

		}

	}

	stock::sort_stable ( keys, [ ] ( float a, float b ) { return a < b; } );

	for ( float key : keys )
		if ( out.empty ( ) || key > out.back ( ) )
			out.push ( key );

}

void models::collada_bake ( const collada_scene& in, const stock::list < collada_channel >& channels, const stock::list < int32_t >& used, const collada_span& span, model_clip& clip ) {

	stock::list < float > times;
	model_channel made [ 3 ];
	stock::list < collada_step > steps = in.placings [ channels [ used [ 0 ] ].node ].steps;
	stock::quaternion last;

	collada_times ( in, channels, used, span, times );

	for ( int32_t path = 0; path < 3; path++ ) {

		made [ path ].node = channels [ used [ 0 ] ].node;
		made [ path ].path = path;

	}

	for ( float time : times ) {

		for ( int32_t c : used ) {

			const collada_channel& one = channels [ c ];
			collada_step& step = steps [ one.step ];

			for ( int32_t v = 0; v < one.curve.width && ( one.part == COLLADA_ALL || v == 0 ); v++ ) {

				int32_t place = one.part == COLLADA_ALL ? v : one.part;

				if ( place < COLLADA_STEP_NUMBERS )
					step.numbers [ place ] = collada_curve_value ( one.curve, time, v );

			}

		}

		stock::transform placed = model_split ( collada_local ( in.file, steps ) );

		if ( stock::dot ( placed.rotation, last ) < 0.0f )
			placed.rotation = { -placed.rotation.x, -placed.rotation.y, -placed.rotation.z, -placed.rotation.w };

		last = placed.rotation;

		float moved [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
		float turned [ 4 ] = { placed.rotation.x, placed.rotation.y, placed.rotation.z, placed.rotation.w };
		float sized [ 3 ] = { placed.scale.x, placed.scale.y, placed.scale.z };

		made [ MODEL_MOVE ].values.add ( moved, 3 );
		made [ MODEL_TURN ].values.add ( turned, 4 );
		made [ MODEL_SIZE ].values.add ( sized, 3 );

		for ( model_channel& one : made )
			one.times.push ( time - span.start );

	}

	for ( model_channel& one : made )
		clip.channels.push ( stock::move ( one ) );

}

void models::collada_bake_weights ( const collada_scene& in, const stock::list < collada_channel >& channels, const stock::list < int32_t >& used, const collada_span& span, const model& made, model_clip& clip ) {

	stock::list < float > times;
	model_channel shaped;
	int32_t node = channels [ used [ 0 ] ].node;
	stock::list < float > weights = made.nodes [ node ].weights;

	collada_times ( in, channels, used, span, times );
	shaped.node = node;
	shaped.path = MODEL_WEIGHTS;
	shaped.parts = weights.count ( );

	for ( float time : times ) {

		for ( int32_t c : used ) {

			const collada_channel& one = channels [ c ];

			for ( int32_t v = 0; v < one.curve.width && ( one.part == COLLADA_ALL || v == 0 ); v++ ) {

				int32_t place = one.part == COLLADA_ALL ? v : one.part;

				if ( place < weights.count ( ) )
					weights [ place ] = collada_curve_value ( one.curve, time, v );

			}

		}

		shaped.values.add ( weights.data ( ), weights.count ( ) );
		shaped.times.push ( time - span.start );

	}

	clip.channels.push ( stock::move ( shaped ) );

}