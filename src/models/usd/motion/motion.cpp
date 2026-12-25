#include "models/usd/motion/motion.h"
#include "models/fixtures/fixtures.h"
#include "models/usd/shapes/shapes.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void models::motion_stretch ( motion_span& span, const stock::list < double >& times ) {

	for ( double one : times ) {

		span.start = span.any ? stock::min ( span.start, one ) : one;
		span.end = span.any ? stock::max ( span.end, one ) : one;
		span.any = true;

	}

}

int32_t models::motion_source ( const usd_scene& in, int32_t prim ) {

	stock::text named = scene_inherited ( in, prim, "skel:animationSource" );
	int32_t found = named.empty ( ) ? -1 : stage_prim_at ( in.from, named );

	return found >= 0 && in.from.prims [ found ].type == "SkelAnimation" ? found : -1;

}

void models::motion_keys ( const motion_span& span, stock::list < double >& times ) {

	stock::list < double > kept;

	times.push ( span.start );
	times.push ( span.end );
	stock::sort_stable ( times, [ ] ( double a, double b ) { return a < b; } );

	for ( double one : times )
		if ( kept.empty ( ) || one > kept.back ( ) )
			kept.push ( one );

	times = stock::move ( kept );

}

void models::motion_node_times ( const usd_scene& in, const stage_prim& prim, stock::list < double >& out ) {

	stock::list < scene_step > steps;
	bool alone = false;

	out.clear ( );
	scene_steps ( in, prim, steps, alone );

	for ( const scene_step& one : steps ) {

		stock::list < double > times;
		usd_value from;
		usd_value to;

		stage_times ( in.from, prim, one.name, times );
		out.add ( times.data ( ), times.count ( ) );

		for ( int32_t k = 1; one.kind.starts ( "rotate" ) && k < times.count ( ) && out.count ( ) < MOTION_KEYS_MOST; k++ ) {

			double most = 0.0;

			if ( !stage_value ( in.from, prim, one.name, times [ k - 1 ], from ) || !stage_value ( in.from, prim, one.name, times [ k ], to ) || from.numbers.count ( ) != to.numbers.count ( ) )
				continue;

			for ( int32_t v = 0; v < from.numbers.count ( ); v++ )
				most = stock::max ( most, stock::abs ( to.numbers [ v ] - from.numbers [ v ] ) );

			int32_t pieces = stock::to_int32 ( stock::clamp ( stock::ceil ( most / MOTION_TURN_STEP ), 1.0, MOTION_PIECES_MOST ) );

			for ( int32_t p = 1; p < pieces; p++ )
				out.push ( stock::lerp ( times [ k - 1 ], times [ k ], static_cast < double > ( p ) / static_cast < double > ( pieces ) ) );

		}

	}

}

void models::motion_push ( model_channel* channels, const stock::matrix4& local, float time ) {

	stock::transform placed = model_split ( local );
	stock::list < float >& turns = channels [ MODEL_TURN ].values;
	int32_t last = turns.count ( ) - 4;

	if ( last >= 0 && stock::dot ( placed.rotation, { turns [ last ], turns [ last + 1 ], turns [ last + 2 ], turns [ last + 3 ] } ) < 0.0f )
		placed.rotation = { -placed.rotation.x, -placed.rotation.y, -placed.rotation.z, -placed.rotation.w };

	const float moved [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	const float turned [ 4 ] = { placed.rotation.x, placed.rotation.y, placed.rotation.z, placed.rotation.w };
	const float sized [ 3 ] = { placed.scale.x, placed.scale.y, placed.scale.z };

	channels [ MODEL_MOVE ].values.add ( moved, 3 );
	turns.add ( turned, 4 );
	channels [ MODEL_SIZE ].values.add ( sized, 3 );

	for ( int32_t path = 0; path < 3; path++ )
		channels [ path ].times.push ( time );

}

void models::motion_add ( model_channel* channels, model_clip& clip ) {

	for ( int32_t path = 0; path < 3; path++ ) {

		model_channel& one = channels [ path ];
		int32_t parts = path == MODEL_TURN ? 4 : 3;
		bool moves = false;

		one.path = path;

		for ( int32_t i = parts; i < one.values.count ( ) && !moves; i++ )
			moves = one.values [ i ] != one.values [ i % parts ];

		if ( !moves ) {

			one.times.resize ( stock::min ( one.times.count ( ), 1 ) );
			one.values.resize ( stock::min ( one.values.count ( ), parts ) );

		}

		if ( !one.times.empty ( ) )
			clip.channels.push ( stock::move ( one ) );

	}

}

bool models::motion_node ( usd_scene& in, const scene_placed& placed, const motion_span& span, const model& made, model_clip& clip, stock::text& why ) {

	const stage_prim& prim = in.from.prims [ placed.prim ];
	stock::list < double > times;
	stock::list < scene_step > steps;
	stock::matrix4 above;
	model_channel channels [ 3 ];
	bool alone = false;

	motion_node_times ( in, prim, times );

	if ( times.empty ( ) )
		return true;

	motion_keys ( span, times );
	scene_steps ( in, prim, steps, alone );

	int32_t parent = made.nodes [ placed.node ].parent;

	alone = alone && parent >= 0 && stock::invert ( made.nodes [ parent ].rest_world, above );

	if ( !stage_work ( in.from, times.count ( ) * 64ll, why ) )
		return false;

	for ( double time : times ) {

		stock::matrix4 local = scene_local ( in, prim, &time );

		motion_push ( channels, alone ? above * local : local, fixture_real ( ( time - span.start ) / in.rate, 0.0f ) );

	}

	for ( model_channel& one : channels )
		one.node = placed.node;

	motion_add ( channels, clip );

	return true;

}

void models::motion_joint_times ( const usd_scene& in, int32_t source, stock::list < double >& out ) {

	const char* const names [ 3 ] = { "translations", "rotations", "scales" };

	out.clear ( );

	for ( const char* name : names )
		stage_times ( in.from, in.from.prims [ source ], stock::text ( name ), out );

}

bool models::motion_joints ( usd_scene& in, const scene_placed& placed, int32_t source, const motion_span& span, const model& made, model_clip& clip, stock::text& why ) {
	stock::list < double > times;
	stock::list < stock::list < model_channel > > channels;
	stock::list < int32_t > node_of;
	usd_value moved;
	usd_value listed;
	usd_value names;

	if ( source < 0 )
		return true;

	const stage_prim& from = in.from.prims [ source ];

	motion_joint_times ( in, source, times );

	if ( times.empty ( ) || !stage_rest ( in.from, from, stock::text ( "joints" ), moved ) || !stage_rest ( in.from, in.from.prims [ placed.prim ], stock::text ( "joints" ), listed ) )
		return true;

	motion_keys ( span, times );

	for ( const stock::text& name : moved.words ) {

		int32_t at = listed.words.find ( name );

		node_of.push ( at < 0 ? -1 : placed.first_joint + at );
		channels.push ( stock::list < model_channel > ( ) );
		channels.back ( ).resize ( 3 );

	}

	if ( !stage_work ( in.from, times.count ( ) * 16ll * moved.words.count ( ), why ) )
		return false;

	for ( double time : times ) {

		usd_value places;
		usd_value turns;
		usd_value sizes;

		bool fine = stage_value ( in.from, from, stock::text ( "translations" ), time, places ) && stage_value ( in.from, from, stock::text ( "rotations" ), time, turns );
		bool sized = stage_value ( in.from, from, stock::text ( "scales" ), time, sizes );

		for ( int32_t i = 0; fine && i < node_of.count ( ); i++ ) {

			usd_value part;

			if ( node_of [ i ] < 0 || node_of [ i ] >= made.nodes.count ( ) || i * 3 + 2 >= places.numbers.count ( ) || i * 4 + 3 >= turns.numbers.count ( ) )
				continue;

			part.numbers.add ( places.numbers.data ( ) + i * 3, 3 );

			stock::matrix4 local = scene_step_matrix ( stock::text ( "translate" ), part );

			part.numbers.clear ( );
			part.numbers.add ( turns.numbers.data ( ) + i * 4, 4 );
			local = local * scene_step_matrix ( stock::text ( "orient" ), part );

			if ( sized && i * 3 + 2 < sizes.numbers.count ( ) ) {

				part.numbers.clear ( );
				part.numbers.add ( sizes.numbers.data ( ) + i * 3, 3 );
				local = local * scene_step_matrix ( stock::text ( "scale" ), part );

			}

			motion_push ( channels [ i ].data ( ), scene_to_lathe ( in, local ), fixture_real ( ( time - span.start ) / in.rate, 0.0f ) );

		}

	}

	for ( int32_t i = 0; i < node_of.count ( ); i++ ) {

		for ( model_channel& one : channels [ i ] )
			one.node = node_of [ i ];

		if ( node_of [ i ] >= 0 )
			motion_add ( channels [ i ].data ( ), clip );

	}

	return true;

}

bool models::motion_shapes ( usd_scene& in, const scene_placed& placed, int32_t source, bool rests, const motion_span& span, model& made, model_clip& clip, stock::text& why ) {
	stock::list < double > times;
	stock::list < int32_t > place_of;
	usd_value names;
	usd_value moved;
	usd_value rest;
	model_channel channel;

	if ( source < 0 )
		return true;

	const stage_prim& from = in.from.prims [ source ];

	if ( !stage_rest ( in.from, in.from.prims [ placed.prim ], stock::text ( "skel:blendShapes" ), names ) || !stage_rest ( in.from, from, stock::text ( "blendShapes" ), moved ) || !stage_rest ( in.from, from, stock::text ( "blendShapeWeights" ), rest ) )
		return true;

	for ( const stock::text& name : names.words )
		place_of.push ( moved.words.find ( name ) );

	for ( int32_t i = 0; rests && i < placed.shapes; i++ )
		if ( place_of [ i ] >= 0 && place_of [ i ] < rest.numbers.count ( ) )
			made.nodes [ placed.node ].weights [ i ] = stock::clamp ( fixture_real ( rest.numbers [ place_of [ i ] ], 0.0f ), -10.0f, 10.0f );

	stage_times ( in.from, from, stock::text ( "blendShapeWeights" ), times );

	if ( times.empty ( ) || !( span.end > span.start ) )
		return true;

	motion_keys ( span, times );

	if ( !stage_work ( in.from, times.count ( ) * static_cast < int64_t > ( placed.shapes + moved.words.count ( ) ), why ) )
		return false;

	channel.node = placed.node;
	channel.path = MODEL_WEIGHTS;
	channel.parts = placed.shapes;

	for ( double time : times ) {

		usd_value weights;

		stage_value ( in.from, from, stock::text ( "blendShapeWeights" ), time, weights );
		channel.times.push ( fixture_real ( ( time - span.start ) / in.rate, 0.0f ) );

		for ( int32_t i = 0; i < placed.shapes; i++ )
			channel.values.push ( place_of [ i ] >= 0 && place_of [ i ] < weights.numbers.count ( ) ? stock::clamp ( fixture_real ( weights.numbers [ place_of [ i ] ], 0.0f ), -10.0f, 10.0f ) : 0.0f );

	}

	clip.channels.push ( stock::move ( channel ) );

	return true;

}

int32_t models::motion_nearness ( const stock::text& a, const stock::text& b ) {

	int32_t shared = 0;

	for ( int32_t i = 0; i < a.size ( ) && i < b.size ( ) && a [ i ] == b [ i ]; i++ )
		shared += a [ i ] == '/' ? 1 : 0;

	return shared;

}

void models::motion_wearers ( const usd_scene& in, int32_t source, stock::list < int32_t >& out ) {

	const stage_prim& from = in.from.prims [ source ];
	usd_value moved;
	usd_value shapes;
	int32_t nearest = -1;

	out.clear ( );
	stage_rest ( in.from, from, stock::text ( "joints" ), moved );
	stage_rest ( in.from, from, stock::text ( "blendShapes" ), shapes );

	if ( moved.words.empty ( ) && shapes.words.empty ( ) )
		return;

	for ( int32_t i = 0; i < in.placed.count ( ); i++ ) {

		const scene_placed& one = in.placed [ i ];
		usd_value listed;
		bool fits = one.first_joint >= 0 && stage_rest ( in.from, in.from.prims [ one.prim ], stock::text ( "joints" ), listed );

		for ( int32_t k = 0; fits && k < moved.words.count ( ); k++ )
			fits = listed.words.find ( moved.words [ k ] ) >= 0;

		if ( !fits )
			continue;

		int32_t near = motion_nearness ( from.path, in.from.prims [ one.prim ].path );

		if ( near > nearest ) {

			nearest = near;
			out.clear ( );

		}

		if ( near == nearest )
			out.push ( i );

	}

}

bool models::motion_spares ( usd_scene& in, const stock::list < int32_t >& bound, model& out, stock::text& why ) {

	stock::list < stock::text > names;
	stock::list < stock::list < int32_t > > sources;

	for ( int32_t i = 0; i < in.from.prims.count ( ); i++ ) {

		const stage_prim& prim = in.from.prims [ i ];

		if ( !( prim.type == "SkelAnimation" ) || prim.pattern || !prim.defined || bound.find ( i ) >= 0 )
			continue;

		stock::text name = scene_name ( in, prim );
		int32_t at = names.find ( name );

		if ( at < 0 ) {

			at = names.count ( );
			names.push ( name );
			sources.push ( stock::list < int32_t > ( ) );

		}

		sources [ at ].push ( i );

	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		motion_span span;
		model_clip clip;

		for ( int32_t source : sources [ i ] ) {

			stock::list < double > times;

			motion_joint_times ( in, source, times );
			stage_times ( in.from, in.from.prims [ source ], stock::text ( "blendShapeWeights" ), times );
			motion_stretch ( span, times );

		}

		if ( !( span.end > span.start ) )
			continue;

		for ( int32_t source : sources [ i ] ) {

			stock::list < int32_t > wearers;

			if ( !stage_work ( in.from, in.placed.count ( ) * 64ll, why ) )
				return false;

			motion_wearers ( in, source, wearers );

			for ( int32_t one : wearers )
				if ( !motion_joints ( in, in.placed [ one ], source, span, out, clip, why ) )
					return false;

			for ( const scene_placed& one : in.placed ) {

				const scene_placed* skeleton = one.shapes > 0 ? shapes_skeleton ( in, one.prim ) : nullptr;
				bool worn = false;

				for ( int32_t k = 0; skeleton && k < wearers.count ( ); k++ )
					worn = worn || skeleton->prim == in.placed [ wearers [ k ] ].prim;

				if ( worn && !motion_shapes ( in, one, source, false, span, out, clip, why ) )
					return false;

			}

		}

		clip.name = names [ i ];
		clip.length = fixture_real ( ( span.end - span.start ) / in.rate, 0.0f );

		for ( const model_clip& other : out.clips )
			if ( other.name == names [ i ] )
				clip.name = stock::writer ( ).add ( names [ i ] ).add ( " 2" ).take ( );

		if ( clip.length > 0.0f && !clip.channels.empty ( ) )
			out.clips.push ( stock::move ( clip ) );

	}

	return true;

}

bool models::motion_clips ( usd_scene& in, model& out, stock::text& why ) {

	motion_span span;
	model_clip clip;
	stock::list < int32_t > bound;
	stock::text named;
	bool several = false;

	for ( const scene_placed& one : in.placed ) {

		stock::list < double > times;
		int32_t source = one.first_joint >= 0 ? motion_source ( in, one.prim ) : -1;

		motion_node_times ( in, in.from.prims [ one.prim ], times );
		motion_stretch ( span, times );
		several = several || !times.empty ( );

		if ( source < 0 )
			continue;

		stock::text name = scene_name ( in, in.from.prims [ source ] );

		several = several || ( !named.empty ( ) && !( named == name ) );
		named = name;
		bound.push ( source );

		motion_joint_times ( in, source, times );
		stage_times ( in.from, in.from.prims [ source ], stock::text ( "blendShapeWeights" ), times );
		motion_stretch ( span, times );

	}

	bool moves = span.end > span.start;

	for ( const scene_placed& one : in.placed ) {

		const scene_placed* skeleton = one.shapes > 0 ? shapes_skeleton ( in, one.prim ) : nullptr;

		if ( moves && ( !motion_node ( in, one, span, out, clip, why ) || !motion_joints ( in, one, one.first_joint >= 0 ? motion_source ( in, one.prim ) : -1, span, out, clip, why ) ) )
			return false;

		if ( !motion_shapes ( in, one, skeleton ? motion_source ( in, skeleton->prim ) : -1, true, span, out, clip, why ) )
			return false;

	}

	clip.name = several || named.empty ( ) ? stock::text ( "Motion" ) : named;
	clip.length = fixture_real ( ( span.end - span.start ) / in.rate, 0.0f );

	if ( moves && clip.length > 0.0f && !clip.channels.empty ( ) )
		out.clips.push ( stock::move ( clip ) );

	return motion_spares ( in, bound, out, why );

}