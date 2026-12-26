#include "content/guests/puppeting/puppeting.h"
#include "animation/channels/channels.h"
#include "content/guests/directing/directing.h"
#include "content/guests/stamping/stamping.h"
#include "stock/codecs/hex/hex.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void content::puppeting_put ( guest_turn& turn, int32_t stand, uint64_t key ) {

	const guest_stand& one = turn.stands [ stand ];
	const guest_part* old = puppeting_part ( turn, stand, PUPPETING_OLD );
	stock::list < guest_link > clips;
	double pace = 1.0;
	bool plays = true;
	uint64_t first = 0;
	int32_t laid = 0;

	if ( one.puppet.file != 0 )
		puppeting_machine ( turn, one.puppet, clips, pace );
	else if ( old && casting_whole ( *old, "m_Enabled", nullptr, 1 ) != 0 && turn.cast.parts [ one.object ].model < 0 ) {

		puppeting_old ( turn, *old, clips, pace );
		plays = casting_whole ( *old, "m_PlayAutomatically", nullptr, 1 ) != 0;

	} else
		return;

	for ( int32_t i = 0; i < clips.count ( ); i++ ) {

		uint64_t made = 0;

		if ( clips [ i ].file == 0 || !puppeting_clip ( turn, stand, key, clips [ i ], one.kids.count ( ) + laid, made ) )
			continue;

		first = i == 0 ? made : first;
		laid++;

	}

	if ( laid == 0 )
		return;

	if ( first != 0 ) {

		turning_field ( turn, key, "animator_2d.clip" );
		turn.out.out.add ( " @" ).natural ( first ).letter ( '\n' );

	}

	turning_number ( turn, key, "animator_2d.speed", pace );
	turning_truth ( turn, key, "animator_2d.playing", plays );

	if ( laid > 1 )
		turning_left ( turn.tally, stock::text ( "animators that change between clips, which stand under their object for game code to start" ) );

}

const content::guest_part* content::puppeting_part ( const guest_turn& turn, int32_t stand, int32_t type ) {

	for ( int32_t at : turn.stands [ stand ].others )
		if ( turn.cast.parts [ at ].type == type )
			return &turn.cast.parts [ at ];

	return nullptr;

}

void content::puppeting_add ( stock::list < guest_link >& out, const guest_link& link ) {

	if ( link.file != 0 && out.count ( ) < PUPPETING_CLIPS_MOST && out.find ( link ) < 0 )
		out.push ( link );

}

void content::puppeting_old ( guest_turn& turn, const guest_part& part, stock::list < guest_link >& out, double& pace ) {

	int32_t list = part.from ? sheets_child ( *part.from, part.node, "m_Animations" ) : SHEETS_NONE;

	pace = 1.0;
	out.push ( casting_points ( turn.cast, part, "m_Animation" ) );

	for ( int32_t at = list < 0 ? SHEETS_NONE : part.from->nodes [ list ].first; at >= 0; at = part.from->nodes [ at ].next )
		puppeting_add ( out, casting_link ( *part.from, at ) );

}

void content::puppeting_machine ( guest_turn& turn, const guest_link& link, stock::list < guest_link >& out, double& pace ) {

	guest_link at = link;
	stock::list < const sheet* > swaps;
	const sheet* from = nullptr;
	int32_t whole = SHEETS_NONE;
	int64_t start = 0;

	for ( int32_t i = 0; i < DIRECTING_DEEPEST && whole < 0; i++ ) {

		const int32_t* file = turn.company.census.known.find ( at.id );
		sheet* held = nullptr;
		stock::text why;
		bool more = false;

		if ( file )
			turn.company.puppets.add ( *file );

		if ( !file || !casting_sheet ( turn.company, turn.company.census.files [ *file ], held, why ) ) {

			turning_left ( turn.tally, stock::text ( "animators whose controller is not there" ) );
			return;

		}

		for ( const sheet_page& page : held->pages ) {

			if ( page.type == DIRECTING_WHOLE )
				whole = held->nodes [ page.root ].first;

			if ( page.type != DIRECTING_SWAPPED || more )
				continue;

			at = casting_link ( *held, sheets_child ( *held, held->nodes [ page.root ].first, "m_Controller" ) );
			swaps.push ( held );
			more = true;

		}

		from = held;

		if ( whole < 0 && !more )
			return;

	}

	if ( whole < 0 )
		return;

	int32_t layers = sheets_child ( *from, whole, "m_AnimatorLayers" );
	int64_t machine = layers < 0 ? 0 : casting_link ( *from, sheets_child ( *from, from->nodes [ layers ].first, "m_StateMachine" ) ).file;

	for ( const sheet_page& page : from->pages )
		if ( page.type == DIRECTING_STATES && page.id == machine && machine != 0 )
			start = casting_link ( *from, sheets_child ( *from, from->nodes [ page.root ].first, "m_DefaultState" ) ).file;

	out.push ( guest_link ( ) );

	for ( const sheet_page& page : from->pages ) {

		int32_t body = from->nodes [ page.root ].first;

		if ( page.type == DIRECTING_STATE && page.id == start && start != 0 ) {

			guest_link motion = casting_link ( *from, sheets_child ( *from, body, "m_Motion" ) );

			for ( int32_t i = 0; i < DIRECTING_DEEPEST && motion.file != 0 && motion.id == guest_id ( ); i++ ) {

				guest_link next;

				for ( const sheet_page& tree : from->pages )
					if ( tree.id == motion.file && tree.type == DIRECTING_TREE && next.file == 0 )
						next = casting_link ( *from, sheets_child ( *from, from->nodes [ sheets_child ( *from, from->nodes [ tree.root ].first, "m_Childs" ) < 0 ? tree.root : sheets_child ( *from, from->nodes [ tree.root ].first, "m_Childs" ) ].first, "m_Motion" ) );

				if ( next.file == 0 )
					break;

				motion = next;

			}

			out [ 0 ] = motion;
			pace = stock::clamp ( sheets_real ( *from, sheets_child ( *from, body, "m_Speed" ), 1.0 ), -100.0, 100.0 );

		} else if ( page.type == DIRECTING_STATE )
			puppeting_add ( out, casting_link ( *from, sheets_child ( *from, body, "m_Motion" ) ) );

		int32_t list = page.type == DIRECTING_TREE ? sheets_child ( *from, body, "m_Childs" ) : SHEETS_NONE;

		for ( int32_t child = list < 0 ? SHEETS_NONE : from->nodes [ list ].first; child >= 0; child = from->nodes [ child ].next )
			puppeting_add ( out, casting_link ( *from, sheets_child ( *from, child, "m_Motion" ) ) );

	}

	for ( int32_t i = swaps.count ( ) - 1; i >= 0; i-- )
		for ( const sheet_page& page : swaps [ i ]->pages )
			if ( page.type == DIRECTING_SWAPPED )
				puppeting_swap ( *swaps [ i ], swaps [ i ]->nodes [ page.root ].first, out );

	for ( int32_t i = out.count ( ) - 1; i > 0; i-- )
		if ( out [ i ].id == guest_id ( ) || out [ i ] == out [ 0 ] )
			out.remove ( i );

}

void content::puppeting_swap ( const sheet& from, int32_t body, stock::list < guest_link >& out ) {

	int32_t list = sheets_child ( from, body, "m_Clips" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		guest_link first = casting_link ( from, sheets_child ( from, at, "m_OriginalClip" ) );
		guest_link second = casting_link ( from, sheets_child ( from, at, "m_OverrideClip" ) );

		for ( guest_link& one : out )
			if ( first.file != 0 && second.file != 0 && one == first )
				one = second;

	}

}

bool content::puppeting_clip ( guest_turn& turn, int32_t stand, uint64_t key, const guest_link& link, int32_t order, uint64_t& made ) {

	const int32_t* file = turn.company.census.known.find ( link.id );
	sheet* held = nullptr;
	stock::text why;
	guest_puppet puppet = { turn, stand };
	stock::list < uint8_t > bytes;
	stock::list < animation::clip_track > read;

	if ( !file || turn.company.census.files [ *file ].asset == asset_kind::MODEL || !casting_sheet ( turn.company, turn.company.census.files [ *file ], held, why ) ) {

		turning_left ( turn.tally, stock::text ( file ? "clips of a model on something that is no model" : "clips that are not in the project" ) );
		return false;

	}

	for ( const sheet_page& page : held->pages )
		if ( page.type == ACTING_CLIP_KIND && page.id == link.file )
			puppet.node = held->nodes [ page.root ].first;

	if ( puppet.node < 0 ) {

		turning_left ( turn.tally, stock::text ( "clips that are not in the project" ) );
		return false;

	}

	int32_t settings = sheets_child ( *held, puppet.node, "m_AnimationClipSettings" );
	double stop = sheets_real ( *held, sheets_child ( *held, settings, "m_StopTime" ), 0.0 );
	int64_t wrap = sheets_whole ( *held, sheets_child ( *held, puppet.node, "m_WrapMode" ), 0 );

	puppet.from = held;
	puppet.start = stock::clamp ( sheets_real ( *held, sheets_child ( *held, settings, "m_StartTime" ), 0.0 ), 0.0, 3600.0 );
	puppet.length = stop > puppet.start ? stock::clamp ( stop - puppet.start, 0.01, 3600.0 ) : 0.0;
	puppet.rate = stock::clamp ( sheets_real ( *held, sheets_child ( *held, puppet.node, "m_SampleRate" ), 60.0 ), 1.0, 240.0 );
	puppet.made.loop = sheets_whole ( *held, sheets_child ( *held, settings, "m_LoopTime" ), 0 ) != 0 || wrap == 2;
	puppeting_moves ( puppet );
	puppeting_sizes ( puppet );
	puppeting_angles ( puppet );
	puppeting_turns ( puppet );
	puppeting_pictures ( puppet );
	puppeting_floats ( puppet );
	puppeting_events ( puppet );

	if ( puppet.length <= 0.0 ) {

		for ( const animation::clip_track& one : puppet.made.tracks )
			puppet.length = stock::max ( puppet.length, static_cast < double > ( one.keys.back ( ).time ) );

		puppet.length = stock::clamp ( puppet.length, 0.01, 3600.0 );

	}

	animation::clips_encode ( puppet.made.tracks, bytes );

	if ( puppet.made.names.count ( ) > CLIPS_NAMES_MOST || !animation::clips_decode ( bytes.data ( ), bytes.count ( ), puppet.made.names.count ( ), read, why ) ) {

		turning_left ( turn.tally, stock::text ( "clips with more keys than one clip holds" ) );
		return false;

	}

	stock::text name = sheets_text ( *held, sheets_child ( *held, puppet.node, "m_Name" ) );

	made = turning_key ( turn, static_cast < int64_t > ( stock::hash_of ( turn.cast.parts [ turn.stands [ stand ].object ].id ) ^ hash_of ( link ) ), PUPPETING_KEY_CLIP );
	turning_entity ( turn, made, name.empty ( ) ? stock::path_stem ( turn.company.census.files [ *file ].path ) : name, key, order );
	turning_number ( turn, made, "clip_2d.length", puppet.length );
	turning_number ( turn, made, "clip_2d.rate", puppet.rate );
	turning_truth ( turn, made, "clip_2d.loop", puppet.made.loop );
	turning_words ( turn, made, "clip_2d.names", animation::clips_names_join ( puppet.made.names ) );
	turning_words ( turn, made, "clip_2d.tracks", stock::hex_write ( bytes.data ( ), bytes.count ( ) ) );

	return true;

}

bool content::puppeting_turned ( const guest_turn& turn, const guest_stand& stand ) {

	stock::transform at = turning_place ( turn, turn.cast.parts [ stand.place ] );
	stock::vector3 across = stock::rotate ( at.rotation, stock::vector3 { at.scale.x, 0.0f, 0.0f } );
	stock::vector3 up = stock::rotate ( at.rotation, stock::vector3 { 0.0f, at.scale.y, 0.0f } );

	return across.x * up.y - across.y * up.x < 0.0f;

}

bool content::puppeting_role ( guest_puppet& in, const stock::text& path, guest_role& out ) {

	int32_t at = in.stand;
	int32_t letter = 0;

	out.mirrored = in.turn.flat && in.turn.mirrored;
	out.across = out.mirrored != ( in.turn.flat && puppeting_turned ( in.turn, in.turn.stands [ at ] ) ) ? -1.0 : 1.0;

	while ( letter < path.size ( ) ) {

		int32_t end = letter;
		int32_t next = CENSUS_NONE;

		while ( end < path.size ( ) && path.get ( ) [ end ] != '/' )
			end++;

		stock::text name = stock::text ( path.get ( ) + letter, end - letter );

		for ( int32_t kid : in.turn.stands [ at ].kids )
			if ( next < 0 && casting_text ( in.turn.cast.parts [ in.turn.stands [ kid ].object ], "m_Name" ) == name )
				next = kid;

		if ( next < 0 ) {

			turning_left ( in.turn.tally, stock::text ( "curves for objects that are not there" ) );
			return false;

		}

		at = next;
		out.across = out.mirrored ? -1.0 : 1.0;
		out.mirrored = out.mirrored != ( in.turn.flat && puppeting_turned ( in.turn, in.turn.stands [ at ] ) );
		letter = end + 1;

	}

	out.stand = at;
	out.target = path.empty ( ) ? CLIPS_SELF : static_cast < uint32_t > ( animation::clips_name_find ( in.made, path.get ( ), true ) );

	return true;

}

uint32_t content::puppeting_channel ( guest_puppet& in, const char* name ) {

	return CHANNELS_FIELD + static_cast < uint32_t > ( animation::clips_name_find ( in.made, name, true ) );

}

double content::puppeting_slope ( const sheet& from, int32_t node, const char* name, const char* part, bool& held ) {

	int32_t at = sheets_child ( from, node, name );

	at = part ? sheets_child ( from, at, part ) : at;
	held = held || ( at >= 0 && sheets_text ( from, at ).find ( "nf" ) >= 0 );

	return sheets_real ( from, at, 0.0 );

}

void content::puppeting_dots ( const guest_puppet& in, int32_t curve, const char* part, stock::list < guest_dot >& out ) {

	const sheet& from = *in.from;
	int32_t list = sheets_under ( from, curve, "curve", "m_Curve" );

	out.clear ( );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0 && out.count ( ) < PUPPETING_KEYS_MOST; at = from.nodes [ at ].next ) {

		guest_dot made;
		int32_t value = sheets_child ( from, at, "value" );
		int64_t weighs = sheets_whole ( from, sheets_child ( from, at, "weightedMode" ), 0 );
		int32_t before = sheets_child ( from, at, "inWeight" );
		int32_t after = sheets_child ( from, at, "outWeight" );
		bool jumps = false;

		made.time = sheets_real ( from, sheets_child ( from, at, "time" ), 0.0 ) - in.start;
		made.value = sheets_real ( from, part ? sheets_child ( from, value, part ) : value, 0.0 );
		made.in = puppeting_slope ( from, at, "inSlope", part, jumps );
		made.out = puppeting_slope ( from, at, "outSlope", part, made.held );

		if ( ( weighs & 1 ) != 0 )
			made.before = stock::clamp ( sheets_real ( from, part ? sheets_child ( from, before, part ) : before, 1.0 / 3.0 ), 0.0, 1.0 );

		if ( ( weighs & 2 ) != 0 )
			made.after = stock::clamp ( sheets_real ( from, part ? sheets_child ( from, after, part ) : after, 1.0 / 3.0 ), 0.0, 1.0 );

		if ( jumps && !out.empty ( ) )
			out.back ( ).held = true;

		if ( !( stock::abs ( made.time ) < 1.0e6 ) || !( stock::abs ( made.value ) < 1.0e30 ) || ( !out.empty ( ) && !( made.time > out.back ( ).time + 0.00001 ) ) )
			continue;

		out.push ( made );

	}

}

double content::puppeting_between ( const guest_dot& a, const guest_dot& b, double share ) {

	double span = b.time - a.time;
	double low = 0.0;
	double high = 1.0;

	for ( int32_t i = 0; i < CLIPS_SOLVE_STEPS; i++ ) {

		double middle = ( low + high ) * 0.5;
		double rest = 1.0 - middle;
		double x = 3.0 * rest * rest * middle * a.after + 3.0 * rest * middle * middle * ( 1.0 - b.before ) + middle * middle * middle;

		( x < share ? low : high ) = middle;

	}

	double at = ( low + high ) * 0.5;
	double rest = 1.0 - at;

	return rest * rest * rest * a.value + 3.0 * rest * rest * at * ( a.value + a.out * span * a.after ) + 3.0 * rest * at * at * ( b.value - b.in * span * b.before ) + at * at * at * b.value;

}

void content::puppeting_key ( animation::clip_track& to, double time, double value, uint32_t curve ) {

	animation::clip_key key;

	key.time = static_cast < float > ( time );
	key.value = static_cast < float > ( value );
	key.curve = curve;

	if ( to.keys.count ( ) < CLIPS_KEYS_MOST && stock::is_finite ( key.value ) && ( to.keys.empty ( ) || key.time > to.keys.back ( ).time ) )
		to.keys.push ( key );

}

void content::puppeting_track ( guest_puppet& in, uint32_t target, uint32_t channel, const stock::list < guest_dot >& dots, double scale, bool stepped ) {

	animation::clip_track made;

	made.target = target;
	made.channel = channel;

	for ( int32_t i = 0; i < dots.count ( ); i++ ) {

		const guest_dot& a = dots [ i ];
		const guest_dot& b = dots [ stock::min ( i + 1, dots.count ( ) - 1 ) ];
		double span = b.time - a.time;
		double change = b.value - a.value;
		double first = a.out * span * a.after;
		double last = b.in * span * b.before;
		double most = stock::max ( stock::abs ( first ), stock::abs ( last ) );
		double small = 0.00001 * ( 1.0 + stock::abs ( a.value ) );

		if ( stepped || a.held || i + 1 == dots.count ( ) )
			puppeting_key ( made, a.time, a.value * scale, stepped || a.held ? CLIPS_STEP : CLIPS_LINEAR );
		else if ( most <= small && stock::abs ( change ) <= small )
			puppeting_key ( made, a.time, a.value * scale, CLIPS_LINEAR );
		else if ( stock::abs ( first - change * a.after ) <= small && stock::abs ( last - change * b.before ) <= small )
			puppeting_key ( made, a.time, a.value * scale, CLIPS_LINEAR );
		else if ( stock::abs ( change ) * PUPPETING_STEEP > most && stock::abs ( change ) > small ) {

			int32_t before = made.keys.count ( );

			puppeting_key ( made, a.time, a.value * scale, CLIPS_BEZIER );

			if ( made.keys.count ( ) == before )
				continue;

			float* handles = made.keys.back ( ).handles;

			handles [ 0 ] = static_cast < float > ( a.after );
			handles [ 1 ] = static_cast < float > ( first / change );
			handles [ 2 ] = static_cast < float > ( 1.0 - b.before );
			handles [ 3 ] = static_cast < float > ( 1.0 - last / change );

		} else
			for ( int32_t k = 0; k < PUPPETING_STEPS; k++ )
				puppeting_key ( made, a.time + span * k / PUPPETING_STEPS, puppeting_between ( a, b, static_cast < double > ( k ) / PUPPETING_STEPS ) * scale, CLIPS_LINEAR );

	}

	while ( !made.keys.empty ( ) && in.length > 0.0 && static_cast < double > ( made.keys.back ( ).time ) > in.length + 0.001 && made.keys.count ( ) > 1 && static_cast < double > ( made.keys [ made.keys.count ( ) - 2 ].time ) >= in.length )
		made.keys.pop ( );

	if ( !made.keys.empty ( ) && in.made.tracks.count ( ) < CLIPS_TRACKS_MOST )
		in.made.tracks.push ( stock::move ( made ) );

}

void content::puppeting_moves ( guest_puppet& in ) {

	int32_t list = sheets_child ( *in.from, in.node, "m_PositionCurves" );
	stock::list < guest_dot > dots;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0; at = in.from->nodes [ at ].next ) {

		guest_role role;

		if ( !puppeting_role ( in, sheets_text ( *in.from, sheets_child ( *in.from, at, "path" ) ), role ) )
			continue;

		puppeting_dots ( in, at, "x", dots );
		puppeting_track ( in, role.target, CHANNELS_X, dots, role.across, false );
		puppeting_dots ( in, at, "y", dots );
		puppeting_track ( in, role.target, CHANNELS_Y, dots, 1.0, false );

		if ( in.turn.flat )
			continue;

		puppeting_dots ( in, at, "z", dots );
		puppeting_track ( in, role.target, puppeting_channel ( in, "position.value.z" ), dots, -1.0, false );

	}

}

void content::puppeting_sizes ( guest_puppet& in ) {

	int32_t list = sheets_child ( *in.from, in.node, "m_ScaleCurves" );
	stock::list < guest_dot > dots;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0; at = in.from->nodes [ at ].next ) {

		const char* parts [ 2 ] = { "x", "y" };
		guest_role role;

		if ( !puppeting_role ( in, sheets_text ( *in.from, sheets_child ( *in.from, at, "path" ) ), role ) )
			continue;

		for ( int32_t k = 0; k < 2; k++ ) {

			bool below = false;

			puppeting_dots ( in, at, parts [ k ], dots );

			for ( guest_dot& one : dots ) {

				double way = one.value < 0.0 && in.turn.flat ? -1.0 : 1.0;

				below = below || way < 0.0;
				one.value *= way;
				one.in *= way;
				one.out *= way;

			}

			if ( below )
				turning_left ( in.turn.tally, stock::text ( "clips that mirror an object by its scale" ) );

			puppeting_track ( in, role.target, k == 0 ? CHANNELS_SCALE_X : CHANNELS_SCALE_Y, dots, 1.0, false );

		}

		if ( in.turn.flat )
			continue;

		puppeting_dots ( in, at, "z", dots );
		puppeting_track ( in, role.target, puppeting_channel ( in, "scale.value.z" ), dots, 1.0, false );

	}

}

void content::puppeting_angles ( guest_puppet& in ) {

	int32_t list = sheets_child ( *in.from, in.node, "m_EulerCurves" );
	stock::list < guest_dot > dots;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0; at = in.from->nodes [ at ].next ) {

		guest_role role;
		double part = stock::pi / 180.0;

		if ( !puppeting_role ( in, sheets_text ( *in.from, sheets_child ( *in.from, at, "path" ) ), role ) )
			continue;

		puppeting_dots ( in, at, "z", dots );
		puppeting_track ( in, role.target, in.turn.flat ? CHANNELS_ANGLE : puppeting_channel ( in, "rotation.value.roll" ), dots, part * role.across, false );

		if ( in.turn.flat )
			continue;

		puppeting_dots ( in, at, "y", dots );
		puppeting_track ( in, role.target, puppeting_channel ( in, "rotation.value.yaw" ), dots, -part, false );
		puppeting_dots ( in, at, "x", dots );
		puppeting_track ( in, role.target, puppeting_channel ( in, "rotation.value.pitch" ), dots, -part, false );

	}

}

void content::puppeting_turns ( guest_puppet& in ) {

	int32_t list = sheets_child ( *in.from, in.node, "m_RotationCurves" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0; at = in.from->nodes [ at ].next ) {

		guest_role role;
		mime_curve curve;

		if ( puppeting_role ( in, sheets_text ( *in.from, sheets_child ( *in.from, at, "path" ) ), role ) && miming_curve ( *in.from, sheets_under ( *in.from, at, "curve", "m_Curve" ), curve ) )
			puppeting_turn ( in, role, curve );

	}

}

void content::puppeting_turn ( guest_puppet& in, const guest_role& role, const mime_curve& curve ) {

	const char* names [ 3 ] = { "rotation.value.yaw", "rotation.value.pitch", "rotation.value.roll" };
	animation::clip_track tracks [ 3 ];
	double last [ 3 ] = { };
	double until = stock::clamp ( static_cast < double > ( curve.keys.back ( ).time ) - in.start, 0.0, 3600.0 );
	int32_t steps = static_cast < int32_t > ( stock::clamp ( stock::ceil ( until * stock::min ( in.rate, 60.0 ) ), 1.0, static_cast < double > ( PUPPETING_SAMPLES ) ) );

	for ( int32_t i = 0; i <= steps; i++ ) {

		double time = until * i / steps;
		float held [ 4 ] = { };
		float angles [ 3 ] = { };

		miming_sample ( curve, static_cast < float > ( in.start + time ), held );

		stock::quaternion turn = { -held [ 0 ], -held [ 1 ], held [ 2 ], held [ 3 ] };

		if ( !( turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w > 0.000001f ) )
			turn = stock::quaternion ( );

		turn = stock::normalize ( turn );

		if ( in.turn.flat ) {

			stock::vector3 up = stock::rotate ( turn, stock::vector3 { 0.0f, 1.0f, 0.0f } );

			angles [ 2 ] = stock::atan2 ( -up.x, up.y ) * static_cast < float > ( role.across );

		} else
			stock::to_euler ( turn, angles [ 0 ], angles [ 1 ], angles [ 2 ] );

		double readings [ 2 ] [ 3 ] = { };
		double apart [ 2 ] = { };

		for ( int32_t way = 0; way < 2; way++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				double angle = static_cast < double > ( angles [ k ] );

				angle = way == 0 ? angle : k == 1 ? stock::pi - angle : angle + stock::pi;
				angle += stock::round ( ( last [ k ] - angle ) / stock::tau ) * stock::tau;
				readings [ way ] [ k ] = angle;
				apart [ way ] += stock::abs ( angle - last [ k ] );

			}

		}

		int32_t way = i > 0 && !in.turn.flat && apart [ 1 ] < apart [ 0 ] ? 1 : 0;

		for ( int32_t k = 0; k < 3; k++ ) {

			last [ k ] = readings [ way ] [ k ];
			puppeting_key ( tracks [ k ], time, last [ k ], CLIPS_LINEAR );

		}

	}

	for ( int32_t k = in.turn.flat ? 2 : 0; k < 3; k++ ) {

		animation::clip_track& track = tracks [ k ];
		int32_t kept = 1;

		for ( int32_t i = 1; i < track.keys.count ( ); i++ ) {

			const animation::clip_key& before = track.keys [ kept - 1 ];
			const animation::clip_key& after = track.keys [ stock::min ( i + 1, track.keys.count ( ) - 1 ) ];
			float share = after.time > before.time ? ( track.keys [ i ].time - before.time ) / ( after.time - before.time ) : 1.0f;
			float guess = before.value + ( after.value - before.value ) * share;

			if ( i + 1 == track.keys.count ( ) || stock::abs ( guess - track.keys [ i ].value ) > 0.0002f )
				track.keys [ kept++ ] = track.keys [ i ];

		}

		track.keys.cut ( stock::min ( kept, track.keys.count ( ) ) );
		track.target = role.target;
		track.channel = in.turn.flat ? CHANNELS_ANGLE : puppeting_channel ( in, names [ k ] );

		if ( !track.keys.empty ( ) && in.made.tracks.count ( ) < CLIPS_TRACKS_MOST )
			in.made.tracks.push ( track );

	}

}

void content::puppeting_floats ( guest_puppet& in ) {

	const guest_dial names [ ] = {
		{ PUPPETING_SPRITE, "m_Color.r", "sprite_2d.color.x", 1, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.g", "sprite_2d.color.y", 1, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.b", "sprite_2d.color.z", 1, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.a", "sprite_2d.color.w", 1, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.r", "sprite_3d.color.x", 0, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.g", "sprite_3d.color.y", 0, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.b", "sprite_3d.color.z", 0, 1.0, false },
		{ PUPPETING_SPRITE, "m_Color.a", "sprite_3d.color.w", 0, 1.0, false },
		{ PUPPETING_SPRITE, "m_FlipX", "sprite_2d.flip_x", 1, 1.0, true },
		{ PUPPETING_SPRITE, "m_FlipY", "sprite_2d.flip_y", 1, 1.0, true },
		{ PUPPETING_SPRITE, "m_Size.x", "sprite_2d.size.x", 1, 1.0, false },
		{ PUPPETING_SPRITE, "m_Size.y", "sprite_2d.size.y", 1, 1.0, false },
		{ PUPPETING_SPRITE, "m_Enabled", "sprite_2d.color.w", 1, 1.0, true },
		{ PUPPETING_OBJECT, "m_IsActive", "sprite_2d.color.w", 1, 1.0, true },
		{ PUPPETING_LIGHT, "m_Intensity", "light_3d.intensity", 0, 1.0, false },
		{ PUPPETING_LIGHT, "m_Range", "light_3d.range", 0, 1.0, false },
		{ PUPPETING_LIGHT, "m_SpotAngle", "light_3d.cone", 0, 1.0, false },
		{ PUPPETING_LIGHT, "m_Color.r", "light_3d.color.x", 0, 1.0, false },
		{ PUPPETING_LIGHT, "m_Color.g", "light_3d.color.y", 0, 1.0, false },
		{ PUPPETING_LIGHT, "m_Color.b", "light_3d.color.z", 0, 1.0, false },
		{ PUPPETING_CAMERA, "field of view", "camera_3d.field_y", 0, 1.0, false },
		{ PUPPETING_CAMERA, "orthographic size", "camera_3d.height", 0, 2.0, false },
		{ PUPPETING_CAMERA, "orthographic size", "camera_2d.height", 1, 2.0, false },
		{ PUPPETING_SOUND, "m_Volume", "sound_3d.volume", 0, 1.0, false }
	};

	int32_t list = sheets_child ( *in.from, in.node, "m_FloatCurves" );
	stock::list < guest_dot > dots;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0; at = in.from->nodes [ at ].next ) {

		int64_t kind = sheets_whole ( *in.from, sheets_child ( *in.from, at, "classID" ), 0 );
		stock::text name = sheets_text ( *in.from, sheets_child ( *in.from, at, "attribute" ) );
		const guest_dial* found = nullptr;
		guest_role role;

		for ( const guest_dial& one : names )
			if ( one.kind == kind && ( one.flat != 0 ) == in.turn.flat && name == one.from )
				found = &one;

		if ( found && !puppeting_role ( in, sheets_text ( *in.from, sheets_child ( *in.from, at, "path" ) ), role ) )
			continue;

		if ( !found || !puppeting_part ( in.turn, role.stand, kind == PUPPETING_OBJECT ? PUPPETING_SPRITE : found->kind ) ) {

			turning_left ( in.turn.tally, stock::text ( "curves of other values in clips" ) );
			continue;

		}

		uint32_t channel = puppeting_channel ( in, found->to );

		if ( animation::clips_track_find ( in.made, role.target, channel ) >= 0 )
			continue;

		puppeting_dots ( in, at, nullptr, dots );

		if ( role.mirrored && name == "m_FlipX" )
			for ( guest_dot& one : dots )
				one.value = one.value > 0.5 ? 0.0 : 1.0;

		puppeting_track ( in, role.target, channel, dots, found->scale, found->stepped );

	}

}

void content::puppeting_pictures ( guest_puppet& in ) {

	int32_t list = sheets_child ( *in.from, in.node, "m_PPtrCurves" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0; at = in.from->nodes [ at ].next ) {

		guest_role role;
		bool sprite = sheets_text ( *in.from, sheets_child ( *in.from, at, "attribute" ) ) == "m_Sprite";

		if ( !sprite || !in.turn.flat ) {

			turning_left ( in.turn.tally, stock::text ( sprite ? "changing pictures of sprites in a 3D scene" : "changing materials and other files in clips" ) );
			continue;

		}

		if ( !puppeting_role ( in, sheets_text ( *in.from, sheets_child ( *in.from, at, "path" ) ), role ) )
			continue;

		if ( puppeting_part ( in.turn, role.stand, PUPPETING_SPRITE ) )
			puppeting_picture ( in, role, at );

	}

}

void content::puppeting_picture ( guest_puppet& in, const guest_role& role, int32_t curve ) {

	const guest_part& drawn = *puppeting_part ( in.turn, role.stand, PUPPETING_SPRITE );
	const char* names [ 4 ] = { "sprite_2d.size.x", "sprite_2d.size.y", "sprite_2d.pivot.x", "sprite_2d.pivot.y" };
	int32_t list = sheets_child ( *in.from, curve, "curve" );
	bool plain = casting_whole ( drawn, "m_DrawMode", nullptr, 0 ) == 0;
	bool flips [ 2 ] = { ( casting_whole ( drawn, "m_FlipX", nullptr, 0 ) != 0 ) != role.mirrored, casting_whole ( drawn, "m_FlipY", nullptr, 0 ) != 0 };
	animation::clip_track tracks [ 5 ];

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0 && tracks [ 0 ].keys.count ( ) < CLIPS_NAMES_MOST; at = in.from->nodes [ at ].next ) {

		guest_link link = casting_link ( *in.from, sheets_child ( *in.from, at, "value" ) );
		double time = sheets_real ( *in.from, sheets_child ( *in.from, at, "time" ), 0.0 ) - in.start;
		const int32_t* file = in.turn.company.census.known.find ( link.id );
		double name = -1.0;

		if ( link.file != 0 ) {

			if ( !file || in.turn.company.census.files [ *file ].asset != asset_kind::PICTURE ) {

				turning_left ( in.turn.tally, stock::text ( "pictures of clips that are not there" ) );
				continue;

			}

			const guest_plate& plate = stamping_plate ( in.turn.company, *file );
			const guest_stamp* stamp = stamping_find ( plate, link.file );

			if ( !stamping_fits ( plate, stamp ) ) {

				turning_left ( in.turn.tally, stock::text ( "pictures of clips that are not there" ) );
				continue;

			}

			stock::text picture = stock::writer ( ).add ( in.turn.prefix ).add ( in.turn.company.census.files [ *file ].relative ).add ( stamping_part ( plate, *stamp ) ).take ( );

			name = animation::clips_name_find ( in.made, picture.get ( ), true );

			for ( int32_t k = 0; k < 2; k++ ) {

				puppeting_key ( tracks [ 1 + k ], time, stamp->size [ k ] / plate.pixels, CLIPS_STEP );
				puppeting_key ( tracks [ 3 + k ], time, flips [ k ] ? 1.0 - stamp->pivot [ k ] : stamp->pivot [ k ], CLIPS_STEP );

			}

		}

		if ( in.length <= 0.0 || time < in.length - 0.0001 || tracks [ 0 ].keys.empty ( ) )
			puppeting_key ( tracks [ 0 ], time, name, CLIPS_STEP );

	}

	for ( int32_t i = 0; i < ( plain ? 5 : 1 ); i++ ) {

		animation::clip_track& track = tracks [ i ];
		int32_t kept = stock::min ( 1, track.keys.count ( ) );

		for ( int32_t k = 1; k < track.keys.count ( ); k++ )
			if ( track.keys [ k ].value != track.keys [ kept - 1 ].value )
				track.keys [ kept++ ] = track.keys [ k ];

		track.keys.cut ( kept );
		track.target = role.target;
		track.channel = i == 0 ? CHANNELS_PICTURE : puppeting_channel ( in, names [ i - 1 ] );

		if ( !track.keys.empty ( ) && in.made.tracks.count ( ) < CLIPS_TRACKS_MOST )
			in.made.tracks.push ( track );

	}

}

void content::puppeting_events ( guest_puppet& in ) {

	int32_t list = sheets_child ( *in.from, in.node, "m_Events" );
	animation::clip_track made;

	made.channel = CHANNELS_EVENT;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.from->nodes [ list ].first; at >= 0 && made.keys.count ( ) < ACTING_CUES_MOST; at = in.from->nodes [ at ].next ) {

		stock::text name = sheets_text ( *in.from, sheets_child ( *in.from, at, "functionName" ) );
		double time = stock::max ( sheets_real ( *in.from, sheets_child ( *in.from, at, "time" ), 0.0 ) - in.start, 0.0 );

		if ( !name.empty ( ) )
			puppeting_key ( made, time, animation::clips_name_find ( in.made, name.get ( ), true ), CLIPS_STEP );

	}

	if ( !made.keys.empty ( ) && in.made.tracks.count ( ) < CLIPS_TRACKS_MOST )
		in.made.tracks.push ( stock::move ( made ) );

}