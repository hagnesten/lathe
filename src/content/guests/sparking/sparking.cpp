#include "content/guests/sparking/sparking.h"
#include "content/guests/coating/coating.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void content::sparking_put ( guest_turn& turn, const guest_stand& stand, const guest_part& part, uint64_t key, const stock::text& name ) {

	const guest_part* drawn = nullptr;
	const sheet& from = *part.from;
	guest_coat coat;
	double pace = stock::clamp ( casting_real ( part, "simulationSpeed", nullptr, 1.0 ), 0.01, 100.0 );
	double size = sparking_level ( part, "InitialModule", "startSize", 1.0 );
	double rate = sparking_on ( part, "EmissionModule" ) ? sparking_level ( part, "EmissionModule", "rateOverTime", 10.0 ) : 0.0;
	double born = size;
	double dead = size;
	double color [ 4 ] = { 1.0, 1.0, 1.0, 1.0 };
	bool loops = casting_whole ( part, "looping", nullptr, 1 ) != 0;
	uint64_t to = turning_key ( turn, static_cast < int64_t > ( key ), 7 );
	stock::transform at;

	for ( int32_t i : stand.others )
		if ( turn.cast.parts [ i ].type == SPARKING_DRAWN && casting_whole ( turn.cast.parts [ i ], "m_Enabled", nullptr, 1 ) != 0 )
			drawn = &turn.cast.parts [ i ];

	int64_t way = drawn ? casting_whole ( *drawn, "m_RenderMode", nullptr, 0 ) : SPARKING_NOT_DRAWN;

	if ( way == SPARKING_NOT_DRAWN || rate <= 0.0 ) {

		turning_left ( turn.tally, stock::text ( way == SPARKING_NOT_DRAWN ? "particles that are not drawn" : "particles that come only in bursts" ) );
		return;

	}

	if ( way == SPARKING_MESH )
		turning_left ( turn.tally, stock::text ( "meshes of particles, which show as cards" ) );

	if ( sheets_count ( from, sparking_node ( part, "EmissionModule", "m_Bursts" ) ) > 0 )
		turning_left ( turn.tally, stock::text ( "bursts of particles" ) );

	if ( !loops )
		turning_left ( turn.tally, stock::text ( "particles that stop after a while, which are placed switched off" ) );

	if ( sparking_on ( part, "SizeModule" ) ) {

		int32_t curve = sparking_node ( part, "SizeModule", "curve" );

		born *= sparking_curve ( from, curve, false );
		dead *= sparking_curve ( from, curve, true );

	}

	sparking_color ( from, sparking_node ( part, "InitialModule", "startColor" ), color );

	const int32_t* surface = turn.company.census.known.find ( turning_material_link ( turn, *drawn ).id );
	bool add = false;

	if ( surface && turn.company.census.files [ *surface ].kind == guest_kind::MATERIAL && coating_read ( turn.company, *surface, turn.prefix, coat ) ) {

		const float* tint = coat.flat ? coat.made.glow : coat.made.color;

		for ( int32_t k = 0; k < 4; k++ )
			color [ k ] *= k == 3 ? coat.made.color [ 3 ] : tint [ k ];

		add = coat.made.blend == models::material_blend::ADD;

	}

	at.rotation = stock::quaternion { static_cast < float > ( -TURNING_QUARTER ), 0.0f, 0.0f, static_cast < float > ( TURNING_QUARTER ) };
	turning_entity ( turn, to, stock::writer ( ).add ( name ).add ( " particles" ).take ( ), key, 0 );
	turning_transform ( turn, to, at );

	if ( !coat.made.pictures [ 0 ].empty ( ) )
		turning_words ( turn, to, "particles_3d.picture", coat.made.pictures [ 0 ] );

	for ( double& one : color )
		one = stock::clamp ( one, 0.0, 1.0 );

	turning_numbers ( turn, to, "particles_3d.start", color, 4 );
	turning_numbers ( turn, to, "particles_3d.end", color, 4 );
	turning_number ( turn, to, "particles_3d.size_start", born );
	turning_number ( turn, to, "particles_3d.size_end", dead );
	turning_number ( turn, to, "particles_3d.rate", rate * pace );
	turning_number ( turn, to, "particles_3d.life", sparking_level ( part, "InitialModule", "startLifetime", 5.0 ) / pace );
	turning_number ( turn, to, "particles_3d.speed", stock::max ( sparking_level ( part, "InitialModule", "startSpeed", 5.0 ), 0.0 ) * pace );
	turning_number ( turn, to, "particles_3d.spread", sparking_spread ( part ) );
	turning_number ( turn, to, "particles_3d.gravity", sparking_level ( part, "InitialModule", "gravityModifier", 0.0 ) * SPARKING_GRAVITY * pace * pace );
	turning_number ( turn, to, "particles_3d.blend", add ? 1.0 : 0.0 );
	turning_number ( turn, to, "particles_3d.most", static_cast < double > ( stock::clamp ( sheets_whole ( from, sparking_node ( part, "InitialModule", "maxNumParticles" ), 1000 ), static_cast < int64_t > ( 1 ), static_cast < int64_t > ( SPARKING_MOST ) ) ) );
	turning_truth ( turn, to, "particles_3d.playing", loops && casting_whole ( part, "playOnAwake", nullptr, 1 ) != 0 );

	if ( sparking_on ( part, "ColorModule" ) ) {

		guest_ramp ramp;

		sparking_ramp ( from, sheets_child ( from, sparking_node ( part, "ColorModule", "gradient" ), "maxGradient" ), ramp );
		sparking_ramp_write ( turn, to, ramp );

	}

}

double content::sparking_level ( const guest_part& part, const char* module, const char* field, double otherwise ) {

	stock::text path = stock::writer ( ).add ( module ).letter ( '.' ).add ( field ).take ( );
	int32_t node = sparking_node ( part, module, field );
	double most = casting_real ( part, path.get ( ), "scalar", sheets_real ( *part.from, sheets_child ( *part.from, node, "scalar" ), sheets_real ( *part.from, node, otherwise ) ) );
	double least = casting_real ( part, path.get ( ), "minScalar", sheets_real ( *part.from, sheets_child ( *part.from, node, "minScalar" ), most ) );

	return casting_whole ( part, path.get ( ), "minMaxState", sheets_whole ( *part.from, sheets_child ( *part.from, node, "minMaxState" ), 0 ) ) == 3 ? ( most + least ) * 0.5 : most;

}

double content::sparking_curve ( const sheet& from, int32_t curve, bool last ) {

	int32_t keys = sheets_under ( from, curve, "maxCurve", "m_Curve" );
	double by = sheets_real ( from, sheets_child ( from, curve, "scalar" ), 1.0 );
	int32_t key = keys < 0 ? SHEETS_NONE : last ? from.nodes [ keys ].last : from.nodes [ keys ].first;

	if ( sheets_whole ( from, sheets_child ( from, curve, "minMaxState" ), 1 ) != 1 )
		return by;

	return stock::max ( by * sheets_real ( from, sheets_child ( from, key, "value" ), 1.0 ), 0.0 );

}

double content::sparking_spread ( const guest_part& part ) {

	int64_t shape = sheets_whole ( *part.from, sparking_node ( part, "ShapeModule", "type" ), SPARKING_CONE );

	if ( !sparking_on ( part, "ShapeModule" ) || shape == 5 || shape == 12 || shape == 15 || shape == 16 )
		return 0.0;

	if ( shape == SPARKING_CONE || ( shape >= 7 && shape <= 9 ) )
		return stock::clamp ( sheets_real ( *part.from, sparking_node ( part, "ShapeModule", "angle" ), 25.0 ), 0.0, 90.0 );

	return shape == 2 || shape == 3 ? 90.0 : 180.0;

}

bool content::sparking_on ( const guest_part& part, const char* module ) {

	return casting_whole ( part, module, "enabled", 0 ) != 0;

}

int32_t content::sparking_node ( const guest_part& part, const char* module, const char* field ) {

	return sheets_under ( *part.from, part.node, module, field );

}

void content::sparking_color ( const sheet& from, int32_t node, double out [ 4 ] ) {

	int64_t state = sheets_whole ( from, sheets_child ( from, node, "minMaxState" ), 0 );
	double least [ 4 ] = { 1.0, 1.0, 1.0, 1.0 };

	if ( state == 0 || state == 2 ) {

		sparking_channels ( from, sheets_child ( from, node, "maxColor" ), out );

		if ( state == 2 )
			sparking_channels ( from, sheets_child ( from, node, "minColor" ), least );

		for ( int32_t k = 0; state == 2 && k < 4; k++ )
			out [ k ] = ( out [ k ] + least [ k ] ) * 0.5;

		return;

	}

	guest_ramp ramp;

	sparking_ramp ( from, sheets_child ( from, node, "maxGradient" ), ramp );

	for ( int32_t k = 0; ramp.count > 0 && k < 4; k++ )
		out [ k ] = ramp.colors [ 0 ] [ k ];

}

void content::sparking_channels ( const sheet& from, int32_t node, double out [ 4 ] ) {

	const char* channels [ 4 ] = { "r", "g", "b", "a" };

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = sheets_real ( from, sheets_child ( from, node, channels [ k ] ), 1.0 );

}

void content::sparking_ramp ( const sheet& from, int32_t gradient, guest_ramp& out ) {

	guest_ramp colors;
	guest_ramp clears;

	sparking_keys ( from, gradient, "ctime", "m_NumColorKeys", colors );
	sparking_keys ( from, gradient, "atime", "m_NumAlphaKeys", clears );

	for ( int32_t i = 0; i < colors.count; i++ )
		sparking_time ( out, colors.at [ i ] );

	for ( int32_t i = 0; i < clears.count; i++ )
		sparking_time ( out, clears.at [ i ] );

	for ( int32_t i = 0; i < out.count; i++ ) {

		double clear [ 4 ] = { 1.0, 1.0, 1.0, 1.0 };

		sparking_mixed ( colors, out.at [ i ], out.colors [ i ] );
		sparking_mixed ( clears, out.at [ i ], clear );
		out.colors [ i ] [ 3 ] = clear [ 3 ];

	}

}

void content::sparking_keys ( const sheet& from, int32_t gradient, const char* time, const char* count, guest_ramp& out ) {

	int64_t keys = stock::clamp ( sheets_whole ( from, sheets_child ( from, gradient, count ), 0 ), static_cast < int64_t > ( 0 ), static_cast < int64_t > ( SPARKING_KEYS ) );

	for ( int32_t i = 0; i < keys; i++ ) {

		stock::text key = stock::writer ( ).add ( "key" ).number ( i ).take ( );
		stock::text at = stock::writer ( ).add ( time ).number ( i ).take ( );

		out.at [ i ] = stock::clamp ( sheets_real ( from, sheets_child ( from, gradient, at.get ( ) ), 0.0 ) / SPARKING_TIME, 0.0, 1.0 );
		sparking_channels ( from, sheets_child ( from, gradient, key.get ( ) ), out.colors [ i ] );
		out.count++;

	}

}

void content::sparking_mixed ( const guest_ramp& from, double at, double out [ 4 ] ) {

	int32_t before = -1;
	int32_t after = -1;

	for ( int32_t i = 0; i < from.count; i++ ) {

		if ( from.at [ i ] <= at && ( before < 0 || from.at [ i ] >= from.at [ before ] ) )
			before = i;

		if ( from.at [ i ] >= at && ( after < 0 || from.at [ i ] < from.at [ after ] ) )
			after = i;

	}

	before = before < 0 ? after : before;
	after = after < 0 ? before : after;

	for ( int32_t k = 0; k < 4; k++ ) {

		double wide = before < 0 ? 0.0 : from.at [ after ] - from.at [ before ];
		double share = wide > 0.0 ? ( at - from.at [ before ] ) / wide : 0.0;

		out [ k ] = before < 0 ? 1.0 : from.colors [ before ] [ k ] * ( 1.0 - share ) + from.colors [ after ] [ k ] * share;

	}

}

void content::sparking_time ( guest_ramp& into, double at ) {

	int32_t to = into.count;

	for ( int32_t i = 0; i < into.count; i++ )
		if ( stock::abs ( into.at [ i ] - at ) < 0.0001 )
			return;

	if ( into.count >= SPARKING_KEYS )
		return;

	for ( ; to > 0 && into.at [ to - 1 ] > at; to-- )
		into.at [ to ] = into.at [ to - 1 ];

	into.at [ to ] = at;
	into.count++;

}

void content::sparking_ramp_write ( guest_turn& turn, uint64_t key, const guest_ramp& ramp ) {

	double values [ 1 + SPARKING_KEYS * 5 ] = { };

	if ( ramp.count == 0 )
		return;

	values [ 0 ] = ramp.count;

	for ( int32_t i = 0; i < ramp.count; i++ ) {

		values [ 1 + i ] = ramp.at [ i ];

		for ( int32_t k = 0; k < 4; k++ )
			values [ 1 + SPARKING_KEYS + i * 4 + k ] = stock::clamp ( ramp.colors [ i ] [ k ], 0.0, 1.0 );

	}

	turning_numbers ( turn, key, "particles_3d.color_over_life", values, 1 + SPARKING_KEYS * 5 );

}