#include "animation/skeletal/roving/roving.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/machines/machines.h"
#include "content/packs/mounting/mounting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const float animation::roving_ahead [ ROVING_AHEAD ] = { 0.2f, 0.4f, 0.7f };

bool animation::roving_read ( const char* letters, int32_t size, roving& out, stock::text& why ) {

	stock::json_document json;

	out = roving ( );

	if ( size > ROVING_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > ROVING_FILE_MOST ? "a rove file is at most 1 MB" : "the rove file is not JSON" );

		return false;

	}

	const char* names [ 6 ] = { "every", "fade", "response", "keep", "travel", "pose" };
	float* values [ 6 ] = { &out.every, &out.fade, &out.response, &out.keep, &out.travel, &out.pose };
	int32_t joints = stock::json_member ( json, 0, "joints" );
	int32_t clips = stock::json_member ( json, 0, "clips" );

	for ( int32_t v = 0; v < 6; v++ )
		*values [ v ] = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, 0, names [ v ] ), static_cast < double > ( *values [ v ] ) ) );

	for ( int32_t j = 0; stock::json_item ( json, joints, j ) >= 0; j++ ) {

		const char* name = stock::json_text_of ( json, stock::json_item ( json, joints, j ) );

		out.joints.push ( stock::text ( name ? name : "" ) );

	}

	for ( int32_t c = 0; stock::json_item ( json, clips, c ) >= 0; c++ )
		if ( !roving_read_clip ( json, stock::json_item ( json, clips, c ), out, why ) )
			return false;

	return roving_fine ( out, why );

}

bool animation::roving_read_clip ( const stock::json_document& json, int32_t node, roving& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "clip" ) );
	int32_t going = stock::json_member ( json, node, "going" );
	rove_clip made;

	made.clip = stock::text ( name ? name : "" );
	made.loop = stock::json_truth_of ( json, stock::json_member ( json, node, "loop" ), true );
	made.bias = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "bias" ), 0.0 ) );

	if ( going >= 0 && ( stock::json_item ( json, going, 1 ) < 0 || stock::json_item ( json, going, 2 ) >= 0 ) ) {

		why = stock::writer ( ).add ( "going of clip " ).add ( made.clip ).add ( " is two numbers, sideways and forward" ).take ( );

		return false;

	}

	for ( int32_t a = 0; going >= 0 && a < 2; a++ )
		made.going [ a ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, going, a ), 0.0 ) );

	into.clips.push ( stock::move ( made ) );

	return true;

}

bool animation::roving_fine ( const roving& of, stock::text& why ) {

	if ( !( of.every >= 0.0f && of.every <= 10.0f ) || !( of.fade >= 0.0f && of.fade <= 10.0f ) || !( of.response > 0.0f && of.response <= 10.0f ) ) {

		why = stock::text ( "every and fade are 0 to 10 seconds, and response is above 0 and at most 10" );

		return false;

	}

	if ( !( of.keep >= 0.0f && of.keep < 1.0f ) || !( of.travel >= 0.0f && of.travel <= 100.0f ) || !( of.pose >= 0.0f && of.pose <= 100.0f ) ) {

		why = stock::text ( "keep is at least 0 and below 1, and travel and pose are 0 to 100" );

		return false;

	}

	if ( of.joints.count ( ) > ROVING_JOINTS_MOST || of.clips.count ( ) > ROVING_CLIPS_MOST ) {

		why = stock::text ( of.clips.count ( ) > ROVING_CLIPS_MOST ? "a rove file lists at most 256 clips" : "a rove file compares at most 8 joints" );

		return false;

	}

	for ( int32_t c = 0; c < of.clips.count ( ); c++ ) {

		const rove_clip& one = of.clips [ c ];

		if ( one.clip.empty ( ) )
			why = stock::text ( "a clip of a rove file needs a name" );
		else if ( roving_clip_find ( of, one.clip.get ( ) ) != c )
			why = stock::writer ( ).add ( "the rove file already lists the clip " ).add ( one.clip ).take ( );
		else if ( !stock::is_finite ( one.bias ) || one.bias < 0.0f || !stock::is_finite ( one.going [ 0 ] ) || !stock::is_finite ( one.going [ 1 ] ) )
			why = stock::writer ( ).add ( "clip " ).add ( one.clip ).add ( " needs a bias of at least 0" ).take ( );
		else
			continue;

		return false;

	}

	return true;

}

void animation::roving_write ( const roving& from, stock::text& out ) {

	const char* names [ 6 ] = { "every", "fade", "response", "keep", "travel", "pose" };
	const float values [ 6 ] = { from.every, from.fade, from.response, from.keep, from.travel, from.pose };
	stock::json_writer to;

	stock::json_begin_object ( to );

	for ( int32_t v = 0; v < 6; v++ ) {

		stock::json_key ( to, names [ v ] );
		stock::json_write_number ( to, values [ v ] );

	}

	stock::json_key ( to, "joints" );
	stock::json_begin_list ( to );

	for ( const stock::text& joint : from.joints )
		stock::json_write_text ( to, joint.get ( ) );

	stock::json_end ( to );
	stock::json_key ( to, "clips" );
	stock::json_begin_list ( to );

	for ( const rove_clip& one : from.clips ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "clip" );
		stock::json_write_text ( to, one.clip.get ( ) );
		stock::json_key ( to, "loop" );
		stock::json_write_truth ( to, one.loop );
		stock::json_key ( to, "bias" );
		stock::json_write_number ( to, one.bias );

		if ( one.going [ 0 ] != 0.0f || one.going [ 1 ] != 0.0f ) {

			stock::json_key ( to, "going" );
			stock::json_begin_list ( to );
			stock::json_write_number ( to, one.going [ 0 ] );
			stock::json_write_number ( to, one.going [ 1 ] );
			stock::json_end ( to );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

int32_t animation::roving_clip_find ( const roving& in, const char* clip ) {

	for ( int32_t c = 0; clip && c < in.clips.count ( ); c++ )
		if ( in.clips [ c ].clip == clip )
			return c;

	return -1;

}

bool animation::roving_build ( const shelf_model& model, roving& of, rove_table& out, stock::text& why ) {

	int64_t frames = 0;

	out = rove_table ( );

	if ( !roving_joints ( model, of, out, why ) )
		return false;

	for ( rove_clip& one : of.clips ) {

		one.clip_at = shelf_clip_find ( model, one.clip.get ( ) );

		if ( one.clip_at < 0 ) {

			why = stock::writer ( ).add ( "the model has no clip named " ).add ( one.clip ).take ( );

			return false;

		}

		float length = model.clips [ one.clip_at ].length;

		if ( length <= 0.0f || ( !one.loop && length < roving_least ( of ) ) ) {

			why = stock::writer ( ).add ( "clip " ).add ( one.clip ).add ( length <= 0.0f ? " has no length" : " is too short to play once: it must outlast two fades and every together" ).take ( );

			return false;

		}

		frames += roving_steps ( one, length );

	}

	if ( frames > ROVING_FRAMES_MOST ) {

		why = stock::text ( "the clips of a rove file are more than 145 minutes together" );

		return false;

	}

	out.frames.reserve ( static_cast < int32_t > ( frames ) );
	out.values.reserve ( static_cast < int32_t > ( frames ) * out.width );

	for ( int32_t c = 0; c < of.clips.count ( ); c++ )
		roving_clip_build ( model, of, c, out );

	out.firsts.push ( out.frames.count ( ) );
	roving_scale ( of, out );
	roving_blocks ( out );

	return true;

}

bool animation::roving_joints ( const shelf_model& model, const roving& of, rove_table& out, stock::text& why ) {

	for ( const stock::text& name : of.joints ) {

		int32_t joint = skeletons_find ( model.bones, name.get ( ) );

		if ( joint < 0 ) {

			why = stock::writer ( ).add ( "the model has no joint named " ).add ( name ).take ( );

			return false;

		}

		out.joints.push ( joint );

	}

	for ( int32_t side = 0; of.joints.empty ( ) && side < 2; side++ ) {

		int32_t foot = model.body.parts [ anatomy_part ( side, ANATOMY_FOOT ) ];

		if ( foot < 0 ) {

			why = stock::text ( "the model has no feet to compare; name joints of it instead" );

			return false;

		}

		out.joints.push ( foot );

	}

	out.width = ROVING_MOVES + out.joints.count ( ) * ROVING_JOINT_PARTS;

	return true;

}

float animation::roving_least ( const roving& of ) {

	return of.fade * 2.0f + of.every + ROVING_MARGIN;

}

int32_t animation::roving_steps ( const rove_clip& one, float length ) {

	return stock::max ( stock::floor_to_int32 ( length * ROVING_RATE + 0.5f ), 1 ) + ( one.loop ? 0 : 1 );

}

stock::vector3 animation::roving_travel ( const shelf_model& model, const rove_clip& one, int32_t root, float time, float ahead ) {

	stock::vector3 made = { one.going [ 0 ] * ahead, 0.0f, one.going [ 1 ] * ahead };
	float length = model.clips [ one.clip_at ].length;
	float to = time + ahead;

	if ( root < 0 )
		return made;

	stock::vector3 from = animators_root_at ( model, one.clip_at, root, time );
	stock::vector3 moved;

	if ( one.loop ) {

		float laps = stock::floor ( to / length );
		stock::vector3 lap = animators_root_at ( model, one.clip_at, root, length ) - animators_root_at ( model, one.clip_at, root, 0.0f );

		moved = animators_root_at ( model, one.clip_at, root, stock::clamp ( to - laps * length, 0.0f, length ) ) - from + lap * laps;

	} else if ( to <= length ) {

		moved = animators_root_at ( model, one.clip_at, root, to ) - from;

	} else {

		float step = stock::min ( 1.0f / ROVING_RATE, length );
		stock::vector3 end = animators_root_at ( model, one.clip_at, root, length );

		moved = end - from + ( end - animators_root_at ( model, one.clip_at, root, length - step ) ) * ( ( to - length ) / step );

	}

	return { made.x + moved.x, 0.0f, made.z + moved.z };

}

void animation::roving_clip_build ( const shelf_model& model, const roving& of, int32_t which, rove_table& out ) {

	const rove_clip& one = of.clips [ which ];
	float length = model.clips [ one.clip_at ].length;
	int32_t root = animators_root ( model, nullptr );
	int32_t steps = roving_steps ( one, length );
	int32_t spans = one.loop ? steps : steps - 1;
	float step = length / static_cast < float > ( spans );
	pose posed;
	stock::list < stock::transform > places;
	stock::list < stock::vector3 > spots;

	out.firsts.push ( out.frames.count ( ) );

	for ( int32_t s = 0; s < steps; s++ ) {

		animators_sample ( model, one.clip_at, step * static_cast < float > ( s ), posed );
		animators_root_take ( model, root, posed );
		skeletons_places ( model.bones, posed, places );

		for ( int32_t joint : out.joints )
			spots.push ( places [ joint ].position );

	}

	for ( int32_t s = 0; s < steps; s++ ) {

		float time = step * static_cast < float > ( s );
		int32_t before = one.loop ? ( s + steps - 1 ) % steps : stock::max ( s - 1, 0 );
		int32_t after = one.loop ? ( s + 1 ) % steps : stock::min ( s + 1, steps - 1 );
		float gap = step * static_cast < float > ( one.loop ? 2 : after - before );
		float back = one.loop || s + 1 < steps ? 0.0f : step;
		stock::vector3 going = roving_travel ( model, one, root, time - back, step ) * ( 1.0f / step );

		for ( float ahead : roving_ahead ) {

			stock::vector3 led = roving_travel ( model, one, root, time, ahead );

			out.values.push ( led.x );
			out.values.push ( led.z );

		}

		out.values.push ( going.x );
		out.values.push ( going.z );

		for ( int32_t v = out.values.count ( ) - ROVING_MOVES; v < out.values.count ( ); v++ )
			out.moves.push ( out.values [ v ] );

		for ( int32_t j = 0; j < out.joints.count ( ); j++ ) {

			stock::vector3 at = spots [ s * out.joints.count ( ) + j ];
			stock::vector3 speed = ( spots [ after * out.joints.count ( ) + j ] - spots [ before * out.joints.count ( ) + j ] ) * ( 1.0f / gap );
			const float parts [ ROVING_JOINT_PARTS ] = { at.x, at.y, at.z, speed.x, speed.y, speed.z };

			out.values.add ( parts, ROVING_JOINT_PARTS );

		}

		out.frames.push ( { which, time, one.loop || length - time >= roving_least ( of ) } );

	}

}

void animation::roving_scale ( const roving& of, rove_table& out ) {

	float travel = of.travel / stock::sqrt ( static_cast < float > ( ROVING_AHEAD ) );
	float pose = of.pose / stock::sqrt ( static_cast < float > ( 1 + out.joints.count ( ) * 2 ) );

	for ( int32_t a = 0; a < ROVING_AHEAD; a++ )
		roving_scale_part ( out, a * 2, 2, travel );

	roving_scale_part ( out, ROVING_PATH, 2, pose );

	for ( int32_t j = 0; j < out.joints.count ( ); j++ ) {

		roving_scale_part ( out, ROVING_MOVES + j * ROVING_JOINT_PARTS, 3, pose );
		roving_scale_part ( out, ROVING_MOVES + 3 + j * ROVING_JOINT_PARTS, 3, pose );

	}

}

void animation::roving_scale_part ( rove_table& out, int32_t first, int32_t count, float weight ) {

	double spread = 0.0;
	int32_t frames = out.frames.count ( );

	for ( int32_t v = first; v < first + count; v++ ) {

		double sum = 0.0;
		double squares = 0.0;

		for ( int32_t f = 0; f < frames; f++ ) {

			double value = static_cast < double > ( out.values [ f * out.width + v ] );

			sum += value;
			squares += value * value;

		}

		if ( frames > 0 )
			spread += stock::max ( squares / frames - sum / frames * ( sum / frames ), 0.0 );

	}

	float size = static_cast < float > ( stock::sqrt ( spread ) );
	float scale = size > ROVING_STILL ? weight / size : 0.0f;

	for ( int32_t v = first; v < first + count; v++ ) {

		out.scales [ v ] = scale;

		for ( int32_t f = 0; f < frames; f++ )
			out.values [ f * out.width + v ] *= scale;

	}

}

void animation::roving_blocks ( rove_table& out ) {

	for ( int32_t f = 0; f < out.frames.count ( ); f++ ) {

		const float* row = out.values.data ( ) + f * out.width;

		if ( f % ROVING_BLOCK == 0 ) {

			out.low.add ( row, out.width );
			out.high.add ( row, out.width );

			continue;

		}

		float* low = out.low.data ( ) + f / ROVING_BLOCK * out.width;
		float* high = out.high.data ( ) + f / ROVING_BLOCK * out.width;

		for ( int32_t v = 0; v < out.width; v++ ) {

			low [ v ] = stock::min ( low [ v ], row [ v ] );
			high [ v ] = stock::max ( high [ v ], row [ v ] );

		}

	}

}

int32_t animation::roving_frame ( const roving& of, const rove_table& in, int32_t clip, float time ) {

	for ( int32_t c = 0; clip >= 0 && c < of.clips.count ( ); c++ ) {

		if ( of.clips [ c ].clip_at != clip )
			continue;

		int32_t first = in.firsts [ c ];
		int32_t count = in.firsts [ c + 1 ] - first;
		float step = count > 1 ? in.frames [ first + 1 ].time : 1.0f;
		int32_t at = stock::max ( stock::floor_to_int32 ( time / step + 0.5f ), 0 );

		return first + ( of.clips [ c ].loop ? at % count : stock::min ( at, count - 1 ) );

	}

	return -1;

}

stock::vector3 animation::roving_led ( const rove_table& in, int32_t frame, int32_t ahead ) {

	const float* row = in.moves.data ( ) + frame * ROVING_MOVES;

	return { row [ ahead * 2 ], 0.0f, row [ ahead * 2 + 1 ] };

}

stock::vector3 animation::roving_going ( const rove_table& in, const rove_ask& ask ) {

	return ask.now < 0 ? ask.wanted : roving_led ( in, ask.now, ROVING_AHEAD );

}

void animation::roving_lead ( const roving& of, stock::vector3 going, stock::vector3 wanted, float* out ) {

	for ( int32_t a = 0; a < ROVING_AHEAD; a++ ) {

		float late = of.response * ( 1.0f - stock::exp ( -roving_ahead [ a ] / of.response ) );

		out [ a * 2 ] = wanted.x * roving_ahead [ a ] + ( going.x - wanted.x ) * late;
		out [ a * 2 + 1 ] = wanted.z * roving_ahead [ a ] + ( going.z - wanted.z ) * late;

	}

}

int32_t animation::roving_question ( const roving& of, const rove_table& in, const rove_ask& ask, float* out ) {

	for ( int32_t v = ROVING_PATH; ask.now >= 0 && v < in.width; v++ )
		out [ v ] = in.values [ ask.now * in.width + v ];

	roving_lead ( of, roving_going ( in, ask ), ask.wanted, out );

	for ( int32_t v = 0; v < ROVING_PATH; v++ )
		out [ v ] *= in.scales [ v ];

	return ask.now >= 0 ? in.width : ROVING_PATH;

}

float animation::roving_cost ( const roving& of, const rove_table& in, const float* question, int32_t width, int32_t frame ) {

	const float* row = in.values.data ( ) + frame * in.width;
	float cost = of.clips [ in.frames [ frame ].from ].bias;

	for ( int32_t v = 0; v < width; v++ )
		cost += ( row [ v ] - question [ v ] ) * ( row [ v ] - question [ v ] );

	return cost;

}

float animation::roving_block_least ( const rove_table& in, const float* question, int32_t width, int32_t block ) {

	const float* low = in.low.data ( ) + block * in.width;
	const float* high = in.high.data ( ) + block * in.width;
	float least = 0.0f;

	for ( int32_t v = 0; v < width; v++ ) {

		float away = stock::max ( stock::max ( low [ v ] - question [ v ], question [ v ] - high [ v ] ), 0.0f );

		least += away * away;

	}

	return least;

}

float animation::roving_limit ( const roving& of, const rove_ask& ask, float staying ) {

	return ask.now < 0 || ask.must ? stock::float_infinity : staying * ( 1.0f - of.keep ) - ROVING_WORTH;

}

bool animation::roving_beside ( const roving& of, const rove_table& in, int32_t a, int32_t b ) {

	int32_t from = in.frames [ a ].from;

	if ( from != in.frames [ b ].from )
		return false;

	int32_t count = in.firsts [ from + 1 ] - in.firsts [ from ];
	int32_t apart = stock::abs ( a - b );

	if ( of.clips [ from ].loop )
		apart = stock::min ( apart, count - apart );

	return static_cast < float > ( apart ) <= ROVING_NEAR * ROVING_RATE;

}

animation::rove_pick animation::roving_search ( const roving& of, const rove_table& in, const rove_ask& ask ) {

	float question [ ROVING_WIDTH_MOST ] = { };
	int32_t width = roving_question ( of, in, ask, question );
	rove_pick made;

	made.staying = ask.now >= 0 ? roving_cost ( of, in, question, width, ask.now ) : 0.0f;
	made.cost = roving_limit ( of, ask, made.staying );

	for ( int32_t first = 0; first < in.frames.count ( ); first += ROVING_BLOCK ) {

		if ( roving_block_least ( in, question, width, first / ROVING_BLOCK ) >= made.cost )
			continue;

		int32_t end = stock::min ( first + ROVING_BLOCK, in.frames.count ( ) );

		for ( int32_t f = first; f < end; f++ ) {

			if ( !in.frames [ f ].open || ( ask.now >= 0 && roving_beside ( of, in, ask.now, f ) ) )
				continue;

			float cost = roving_cost ( of, in, question, width, f );

			made.compared++;

			if ( cost >= made.cost )
				continue;

			made.frame = f;
			made.cost = cost;

		}

	}

	return made;

}

bool animation::roving_loops ( const shelf_model& model, int32_t clip ) {

	int32_t root = animators_root ( model, nullptr );
	pose first;
	pose last;
	stock::list < stock::transform > from;
	stock::list < stock::transform > to;

	animators_sample ( model, clip, 0.0f, first );
	animators_sample ( model, clip, model.clips [ clip ].length, last );
	animators_root_take ( model, root, first );
	animators_root_take ( model, root, last );
	skeletons_places ( model.bones, first, from );
	skeletons_places ( model.bones, last, to );

	for ( int32_t j = 0; j < from.count ( ); j++ )
		if ( stock::length ( to [ j ].position - from [ j ].position ) > ROVING_LOOPS )
			return false;

	return true;

}

void animation::roving_list ( const shelf_model& model, roving& into ) {

	for ( int32_t c = 0; c < model.clips.count ( ) && into.clips.count ( ) < ROVING_CLIPS_MOST; c++ ) {

		rove_clip made;

		made.clip = model.clips [ c ].name;
		made.loop = roving_loops ( model, c );

		bool moves = model.motion_root < 0 || shelf_track_find ( model.packed [ c ], model.motion_root, MODEL_MOVE ) >= 0;
		bool fits = model.clips [ c ].length > 0.0f && ( made.loop || model.clips [ c ].length >= roving_least ( into ) );

		if ( moves && fits && !made.clip.empty ( ) && roving_clip_find ( into, made.clip.get ( ) ) < 0 )
			into.clips.push ( stock::move ( made ) );

	}

}

const animation::shelf_roving* animation::shelf_roving_find ( const shelf_model* model, const char* path ) {

	stock::spin_hold held ( shelf_now.guard );
	shelf& kept = shelf_get ( );

	for ( const shelf_roving* one : kept.rovings )
		if ( one->model == model && one->path == path )
			return one;

	if ( !model || kept.rovings.count ( ) >= SHELF_ROVINGS_MOST )
		return nullptr;

	shelf_roving* made = stock::construct < shelf_roving > ( stock::allocate ( sizeof ( shelf_roving ), stock::memory_tag::ASSETS ) );
	stock::list < uint8_t > bytes;

	made->path = stock::text ( path );
	made->full = shelf_full ( path );
	made->model = model;

	if ( content::mounting_load ( made->full, bytes ) != os::file_error::NONE ) {

		made->failed = true;
		made->problem = stock::writer ( ).add ( "cannot read " ).add ( made->full ).take ( );

	} else {

		const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

		made->stamp = machines_stamp ( letters, bytes.count ( ) );
		made->failed = !roving_read ( letters, bytes.count ( ), made->made, made->problem ) || !roving_build ( *model, made->made, made->table, made->problem );

	}

	kept.rovings.push ( made );

	return made;

}