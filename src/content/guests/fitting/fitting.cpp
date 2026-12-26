#include "content/guests/fitting/fitting.h"
#include "content/guests/coating/coating.h"
#include "content/guests/sparking/sparking.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool content::fitting_known ( const guest_part& part ) {

	return part.type == FITTING_WALKER || part.type == FITTING_TRAIL || part.type == FITTING_LINE || part.type == FITTING_AGENT || part.type == FITTING_DETAIL;

}

bool content::fitting_put ( guest_turn& turn, const guest_part& part, uint64_t key, const stock::text& name ) {

	if ( !fitting_known ( part ) )
		return false;

	if ( casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
		return true;

	if ( part.type == FITTING_WALKER )
		fitting_walker ( turn, part, key );
	else if ( part.type == FITTING_TRAIL )
		fitting_trail ( turn, part, key );
	else if ( part.type == FITTING_LINE )
		fitting_line ( turn, part, key, name );
	else if ( part.type == FITTING_AGENT )
		fitting_agent ( turn, part, key );

	return true;

}

void content::fitting_walker ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	double height = stock::max ( casting_real ( part, "m_Height", nullptr, 2.0 ), 0.01 );
	double feet = casting_real ( part, "m_Center", "y", 0.0 ) - height * 0.5;

	turning_number ( turn, key, "walker.radius", casting_real ( part, "m_Radius", nullptr, 0.5 ) );
	turning_number ( turn, key, "walker.height", height );
	turning_number ( turn, key, "walker.crouch_height", height * 0.66 );
	turning_number ( turn, key, "walker.step", casting_real ( part, "m_StepOffset", nullptr, 0.3 ) );
	turning_number ( turn, key, "walker.slope", casting_real ( part, "m_SlopeLimit", nullptr, 45.0 ) );

	if ( stock::abs ( feet ) > height * 0.05 )
		turning_left ( turn.tally, stock::text ( "character controllers whose feet are not at their object's place; a walker stands on its place, so move what is under it up" ) );

}

void content::fitting_agent ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	turning_number ( turn, key, "nav_agent_3d.speed", casting_real ( part, "m_Speed", nullptr, 3.5 ) );
	turning_number ( turn, key, "nav_agent_3d.acceleration", casting_real ( part, "m_Acceleration", nullptr, 8.0 ) );
	turning_number ( turn, key, "nav_agent_3d.radius", casting_real ( part, "m_Radius", nullptr, 0.5 ) );
	turning_number ( turn, key, "nav_agent_3d.height", casting_real ( part, "m_Height", nullptr, 2.0 ) );
	turning_number ( turn, key, "nav_agent_3d.stopping", casting_real ( part, "m_StoppingDistance", nullptr, 0.0 ) );
	turning_number ( turn, key, "nav_agent_3d.lift", casting_real ( part, "m_BaseOffset", nullptr, 0.0 ) );

}

void content::fitting_colors ( const guest_part& part, double* first, double* last ) {

	guest_ramp ramp;

	if ( part.from )
		sparking_ramp ( *part.from, sheets_under ( *part.from, part.node, "m_Parameters", "colorGradient" ), ramp );

	for ( int32_t k = 0; k < 4; k++ ) {

		first [ k ] = ramp.count > 0 ? stock::clamp ( ramp.colors [ 0 ] [ k ], 0.0, 1.0 ) : 1.0;
		last [ k ] = ramp.count > 0 ? stock::clamp ( ramp.colors [ ramp.count - 1 ] [ k ], 0.0, 1.0 ) : 1.0;

	}

}

double content::fitting_width ( const guest_part& part, bool last ) {

	int32_t curve = part.from ? sheets_under ( *part.from, part.node, "m_Parameters", "widthCurve" ) : SHEETS_NONE;
	int32_t keys = part.from ? sheets_child ( *part.from, curve, "m_Curve" ) : SHEETS_NONE;
	int32_t key = keys < 0 ? SHEETS_NONE : last ? part.from->nodes [ keys ].last : part.from->nodes [ keys ].first;

	return stock::max ( casting_real ( part, "m_Parameters", "widthMultiplier", 1.0 ) * ( key < 0 ? 1.0 : sheets_real ( *part.from, sheets_child ( *part.from, key, "value" ), 1.0 ) ), 0.0 );

}

void content::fitting_trail ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	double first [ 4 ] = { };
	double last [ 4 ] = { };

	if ( turn.flat ) {

		turning_left ( turn.tally, stock::text ( "trails in a 2D scene" ) );
		return;

	}

	fitting_colors ( part, first, last );
	turning_numbers ( turn, key, "trail_3d.color", first, 4 );
	turning_numbers ( turn, key, "trail_3d.end_color", last, 4 );
	turning_number ( turn, key, "trail_3d.width", fitting_width ( part, false ) );
	turning_number ( turn, key, "trail_3d.end_width", fitting_width ( part, true ) );
	turning_number ( turn, key, "trail_3d.seconds", stock::clamp ( casting_real ( part, "m_Time", nullptr, 5.0 ), 0.0, 1000.0 ) );
	turning_number ( turn, key, "trail_3d.step", stock::max ( casting_real ( part, "m_MinVertexDistance", nullptr, 0.1 ), 0.001 ) );
	turning_truth ( turn, key, "trail_3d.on", casting_whole ( part, "m_Emitting", nullptr, 1 ) != 0 );

}

void content::fitting_line ( guest_turn& turn, const guest_part& part, uint64_t key, const stock::text& name ) {

	bool apart = casting_whole ( part, "m_UseWorldSpace", nullptr, 1 ) != 0;
	int32_t list = part.from ? sheets_child ( *part.from, part.node, "m_Positions" ) : SHEETS_NONE;
	uint64_t to = apart ? turning_key ( turn, part.id, 6 ) : key;
	int32_t count = 0;
	double first [ 4 ] = { };
	double last [ 4 ] = { };

	if ( turn.flat || !part.from || sheets_count ( *part.from, list ) < 2 ) {

		turning_left ( turn.tally, stock::text ( turn.flat ? "lines in a 2D scene" : "lines whose points a script sets" ) );
		return;

	}

	if ( apart )
		turning_entity ( turn, to, stock::writer ( ).add ( name ).add ( " line" ).take ( ), 0, FITTING_LATE );

	fitting_colors ( part, first, last );
	turning_numbers ( turn, to, "line_3d.color", first, 4 );
	turning_number ( turn, to, "line_3d.radius", fitting_width ( part, false ) * 0.5 );
	turning_truth ( turn, to, "line_3d.closed", casting_whole ( part, "m_Loop", nullptr, 0 ) != 0 );
	turning_field ( turn, to, "line_3d.points" );

	for ( int32_t at = part.from->nodes [ list ].first; at >= 0 && count < FITTING_POINTS_MOST; at = part.from->nodes [ at ].next, count++ ) {

		turning_value ( turn.out.out.letter ( ' ' ), sheets_real ( *part.from, sheets_child ( *part.from, at, "x" ), 0.0 ) );
		turning_value ( turn.out.out.letter ( ' ' ), sheets_real ( *part.from, sheets_child ( *part.from, at, "y" ), 0.0 ) );
		turning_value ( turn.out.out.letter ( ' ' ), -sheets_real ( *part.from, sheets_child ( *part.from, at, "z" ), 0.0 ) );

	}

	turn.out.out.letter ( '\n' );

}

void content::fitting_hide ( guest_turn& turn ) {

	for ( const guest_part& one : turn.cast.parts ) {

		int32_t list = one.type == FITTING_DETAIL && one.from && !one.gone ? sheets_child ( *one.from, one.node, "m_LODs" ) : SHEETS_NONE;
		stock::list < int64_t > near;
		int32_t level = 0;

		if ( list < 0 || casting_whole ( one, "m_Enabled", nullptr, 1 ) == 0 )
			continue;

		for ( int32_t at = one.from->nodes [ list ].first; at >= 0; at = one.from->nodes [ at ].next, level++ ) {

			int32_t drawn = sheets_child ( *one.from, at, "renderers" );

			for ( int32_t i = drawn < 0 ? SHEETS_NONE : one.from->nodes [ drawn ].first; i >= 0; i = one.from->nodes [ i ].next ) {

				guest_link link = casting_link ( *one.from, sheets_child ( *one.from, i, "renderer" ) );
				int64_t id = casting_same ( turn.cast, casting_masked ( link.file, one.mask ) );

				if ( link.file == 0 )
					continue;

				if ( level == 0 )
					near.push ( id );
				else if ( near.find ( id ) < 0 )
					turn.hidden.add ( id );

			}

		}

	}

}

void content::fitting_scene ( guest_turn& turn, int32_t order ) {

	for ( const guest_part& one : turn.cast.parts ) {

		if ( one.type != FITTING_SETTINGS || one.gone || turn.flat )
			continue;

		if ( casting_whole ( one, "m_Fog", nullptr, 0 ) != 0 )
			fitting_fog ( turn, one, order );

		fitting_sky ( turn, one, order + 1 );

		return;

	}

}

void content::fitting_fog ( guest_turn& turn, const guest_part& part, int32_t order ) {

	const double color [ 4 ] = { casting_real ( part, "m_FogColor", "r", 0.5 ), casting_real ( part, "m_FogColor", "g", 0.5 ), casting_real ( part, "m_FogColor", "b", 0.5 ), 1.0 };
	int64_t mode = casting_whole ( part, "m_FogMode", nullptr, 3 );
	double start = stock::max ( casting_real ( part, "m_LinearFogStart", nullptr, 0.0 ), 0.0 );
	double end = casting_real ( part, "m_LinearFogEnd", nullptr, 300.0 );
	double density = casting_real ( part, "m_FogDensity", nullptr, 0.01 ) * ( mode == 3 ? 0.8326 : 1.0 );
	uint64_t key = turning_key ( turn, part.id, 8 );

	density = mode == 1 ? 1.3863 / stock::max ( end - start, 0.01 ) : density;
	turning_entity ( turn, key, stock::text ( "Fog" ), 0, order );
	turning_numbers ( turn, key, "fog_3d.color", color, 4 );
	turning_number ( turn, key, "fog_3d.density", stock::clamp ( density, 0.0, 10.0 ) );
	turning_number ( turn, key, "fog_3d.halves", 0.0 );
	turning_number ( turn, key, "fog_3d.start", mode == 1 ? start : 0.0 );

}

void content::fitting_sky ( guest_turn& turn, const guest_part& part, int32_t order ) {

	guest_link look = casting_points ( turn.cast, part, "m_SkyboxMaterial" );
	const int32_t* file = turn.company.census.known.find ( look.id );
	uint64_t key = turning_key ( turn, part.id, 9 );
	stock::text picture;
	double bright = 1.0;
	double turned = 0.0;
	sheet* held = nullptr;
	stock::text why;

	if ( look.file == 0 )
		return;

	if ( file && turn.company.census.files [ *file ].kind == guest_kind::MATERIAL && casting_sheet ( turn.company, turn.company.census.files [ *file ], held, why ) && !held->pages.empty ( ) ) {

		guest_coat spare;
		guest_paint read = { turn.company, *held, turn.prefix, spare };

		read.body = held->nodes [ held->pages [ 0 ].root ].first;
		read.saved = sheets_child ( *held, read.body, "m_SavedProperties" );

		const guest_file* panorama = coating_file ( read, coating_find ( read, "m_TexEnvs", "_MainTex" ) );

		bright = coating_real ( read, "_Exposure", 1.0 );
		turned = coating_real ( read, "_Rotation", 0.0 );

		if ( panorama && panorama->asset == asset_kind::PICTURE )
			picture = stock::writer ( ).add ( turn.prefix ).add ( panorama->relative ).take ( );
		else if ( coating_find ( read, "m_TexEnvs", "_FrontTex" ) >= 0 || coating_find ( read, "m_TexEnvs", "_Tex" ) >= 0 )
			turning_left ( turn.tally, stock::text ( "skies of six pictures or a cube, which became a blue sky" ) );

	}

	turning_entity ( turn, key, stock::text ( "Sky" ), 0, order );
	turning_number ( turn, key, "sky_3d.intensity", stock::clamp ( bright, 0.0, 100.0 ) );
	turning_number ( turn, key, "sky_3d.light", 0.5 * stock::clamp ( casting_real ( part, "m_AmbientIntensity", nullptr, 1.0 ), 0.0, 8.0 ) );

	if ( picture.empty ( ) )
		return;

	turning_words ( turn, key, "sky_3d.picture", picture );
	turning_number ( turn, key, "sky_3d.turn", turned );

}