#include "graphics/waters/waters.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "gpu/formats/formats.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::waters_moving_source =
	"[material] uniform water {\n"
	"\tfloat4 waves [ 24 ];\n"
	"\tfloat4 tint_color;\n"
	"\tfloat4 area;\n"
	"\tfloat4 looks;\n"
	"\tfloat4 edges;\n"
	"}\n"
	"\n"
	"float4 water_wave_at ( int i ) {\n"
	"\treturn water.waves [ i ];\n"
	"}\n"
	"\n"
	"float2 water_turning ( float4 one, float2 at, float time ) {\n"
	"\tfloat turn = ( fract ( dot ( one.xy, at ) / 4096.0 - time * one.w / 4096.0 ) ) * 6.2831853;\n"
	"\treturn float2 ( sin ( turn ), cos ( turn ) );\n"
	"}\n"
	"\n"
	"float3 move ( moving_point from ) {\n"
	"\tfloat3 to = from.at;\n"
	"\tif ( water.area.z > 0.0 ) {\n"
	"\t\tfloat2 half_size = water.area.zw * 0.5;\n"
	"\t\tto.xz = clamp ( to.xz + from.middle.xz, water.area.xy - half_size, water.area.xy + half_size ) - from.middle.xz;\n"
	"\t}\n"
	"\tfloat2 at = to.xz + from.own.xy;\n"
	"\tfloat cell = max ( max ( abs ( to.x ), abs ( to.z ) ) / 32.0, 0.5 );\n"
	"\tfloat3 by = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 24; i++ ) {\n"
	"\t\tfloat4 one = water_wave_at ( i );\n"
	"\t\tfloat steps = length ( one.xy );\n"
	"\t\tfloat part = saturate ( 4096.0 / ( steps * cell * 4.0 ) - 1.0 );\n"
	"\t\tif ( part > 0.0 ) {\n"
	"\t\t\tfloat2 turned = water_turning ( one, at, from.own.z ) * one.z * part;\n"
	"\t\t\tby += float3 ( one.x / steps * water.looks.w * -turned.x, turned.y, one.y / steps * water.looks.w * -turned.x );\n"
	"\t\t}\n"
	"\t}\n"
	"\tif ( water.area.z > 0.0 ) {\n"
	"\t\tfloat2 room = water.area.zw * 0.5 - abs ( to.xz + from.middle.xz - water.area.xy );\n"
	"\t\tby.xz *= saturate ( min ( room.x, room.y ) * 0.5 );\n"
	"\t}\n"
	"\treturn to + by;\n"
	"}\n";

constinit const char* const graphics::waters_source =
	"[material] uniform water {\n"
	"\tfloat4 waves [ 24 ];\n"
	"\tfloat4 tint_color;\n"
	"\tfloat4 area;\n"
	"\tfloat4 looks;\n"
	"\tfloat4 edges;\n"
	"}\n"
	"\n"
	"float4 water_wave_at ( int i ) {\n"
	"\treturn water.waves [ i ];\n"
	"}\n"
	"\n"
	"float2 water_turning ( float4 one, float2 at, float time ) {\n"
	"\tfloat turn = ( fract ( dot ( one.xy, at ) / 4096.0 - time * one.w / 4096.0 ) ) * 6.2831853;\n"
	"\treturn float2 ( sin ( turn ), cos ( turn ) );\n"
	"}\n"
	"\n"
	"float water_chance ( float2 cell ) {\n"
	"\tuint2 at = uint2 ( int2 ( cell ) & int2 ( 65535, 65535 ) );\n"
	"\tuint seed = ( at.x * 1973u + at.y * 9277u ) * 26699u;\n"
	"\tseed = ( seed ^ ( seed >> 15u ) ) * 2246822519u;\n"
	"\tseed = seed ^ ( seed >> 13u );\n"
	"\treturn float ( seed & 65535u ) / 65535.0;\n"
	"}\n"
	"\n"
	"float water_lace ( float2 at ) {\n"
	"\tfloat2 cell = floor ( at );\n"
	"\tfloat2 inside = at - cell;\n"
	"\tfloat nearest = 4.0;\n"
	"\tfloat second = 4.0;\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tfloat2 by = float2 ( float ( i % 3 ) - 1.0, float ( i / 3 ) - 1.0 );\n"
	"\t\tfloat2 spot = by + float2 ( water_chance ( cell + by ), water_chance ( cell + by + float2 ( 137.0, 59.0 ) ) ) - inside;\n"
	"\t\tfloat off = dot ( spot, spot );\n"
	"\t\tif ( off < nearest ) {\n"
	"\t\t\tsecond = nearest;\n"
	"\t\t\tnearest = off;\n"
	"\t\t} else {\n"
	"\t\t\tsecond = min ( second, off );\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn saturate ( 1.0 - ( sqrt ( second ) - sqrt ( nearest ) ) * 2.0 );\n"
	"}\n"
	"\n"
	"float water_kept ( float2 steps, float2 across, float2 down ) {\n"
	"\treturn saturate ( 1.6 - ( abs ( dot ( steps, across ) ) + abs ( dot ( steps, down ) ) ) / 4096.0 * 3.0 );\n"
	"}\n"
	"\n"
	"float4 water_ripples ( float2 at, float time, float2 across, float2 down, float2 side, float quick, float strong ) {\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 5; i < 21; i++ ) {\n"
	"\t\tfloat4 one = water_wave_at ( i );\n"
	"\t\tone.xy = float2 ( one.x * side.x + one.y * side.y, one.y * side.x - one.x * side.y );\n"
	"\t\tone.w *= quick;\n"
	"\t\tfloat kept = water_kept ( one.xy, across, down );\n"
	"\t\tif ( kept > 0.0 )\n"
	"\t\t\tsum.xy += normalize ( one.xy ) * ( water_turning ( one, at, time ).x * strong * kept );\n"
	"\t\tsum.z += strong * strong * 0.5 * ( 1.0 - kept * kept );\n"
	"\t}\n"
	"\treturn sum;\n"
	"}\n"
	"\n"
	"float2 water_beyond ( float3 world, float3 toward_eye ) {\n"
	"\tfloat2 room = mesh_lamps [ 39u ].xy;\n"
	"\tif ( room.x < 1.0 )\n"
	"\t\treturn float2 ( 100000.0, 100000.0 );\n"
	"\tfloat4 seen = mesh_camera.view_projection * float4 ( world, 1.0 );\n"
	"\tint2 at = clamp ( int2 ( ( seen.xy / seen.w * float2 ( 0.5, -0.5 ) + 0.5 ) * room ), int2 ( 0, 0 ), int2 ( room ) - 1 );\n"
	"\tfloat depth = load ( mesh_deep, at, 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\treturn float2 ( 100000.0, 100000.0 );\n"
	"\tfloat here = mesh_deep_away ( seen.z / seen.w );\n"
	"\tfloat gap = max ( mesh_deep_away ( depth ) - here, 0.0 ) * length ( world - mesh_camera.eye.xyz ) / max ( here, 0.0001 );\n"
	"\treturn float2 ( gap, gap * abs ( toward_eye.y ) );\n"
	"}\n"
	"\n"
	"surface paint ( surface made, surface_place at ) {\n"
	"\tfloat2 where = at.uv + at.own.xy;\n"
	"\tfloat time = at.own.z;\n"
	"\tbool under = at.own.w > 0.5;\n"
	"\tfloat2 across = ddx ( at.uv );\n"
	"\tfloat2 down = ddy ( at.uv );\n"
	"\tfloat2 slope = float2 ( 0.0 );\n"
	"\tfloat fold = 0.0;\n"
	"\tfloat lost = 0.0;\n"
	"\tfor ( int i = 0; i < 24; i++ ) {\n"
	"\t\tfloat4 one = water_wave_at ( i );\n"
	"\t\tfloat steps = length ( one.xy );\n"
	"\t\tfloat steep = steps * one.z * 0.0015339808;\n"
	"\t\tfloat kept = water_kept ( one.xy, across, down );\n"
	"\t\tif ( kept > 0.0 ) {\n"
	"\t\t\tfloat2 turned = water_turning ( one, where, time ) * steep * kept;\n"
	"\t\t\tslope += one.xy / steps * turned.x;\n"
	"\t\t\tfold += turned.y * water.looks.w;\n"
	"\t\t}\n"
	"\t\tlost += steep * steep * 0.5 * ( 1.0 - kept * kept );\n"
	"\t}\n"
	"\tfloat strong = water.looks.x * 0.03;\n"
	"\tfloat4 small = water_ripples ( where, time, across, down, float2 ( 12.0, 5.0 ), 4.0, strong );\n"
	"\tfloat4 fine = water_ripples ( where, time, across, down, float2 ( 24.0, 7.0 ), 5.0, strong );\n"
	"\tslope += small.xy + fine.xy;\n"
	"\tlost += small.z + fine.z;\n"
	"\tfloat3 n = normalize ( float3 ( slope.x, max ( 1.0 - fold, 0.1 ), slope.y ) );\n"
	"\tif ( under )\n"
	"\t\tn = -n;\n"
	"\tfloat facing = dot ( n, at.toward_eye );\n"
	"\tif ( facing < 0.05 )\n"
	"\t\tn = normalize ( n + at.toward_eye * ( 0.05 - facing ) );\n"
	"\tfloat3 thrown = reflect ( -at.toward_eye, n );\n"
	"\tif ( !under && thrown.y < 0.04 ) {\n"
	"\t\tthrown.y = 0.04 + ( 0.04 - thrown.y ) * 0.3;\n"
	"\t\tn = normalize ( at.toward_eye + normalize ( thrown ) );\n"
	"\t}\n"
	"\tfloat3 flat = dot ( at.normal, at.toward_eye ) < 0.0 ? -at.normal : at.normal;\n"
	"\tfloat hand = dot ( at.normal, at.toward_eye ) < 0.0 ? -1.0 : 1.0;\n"
	"\tfloat3 along = normalize ( float3 ( 1.0, 0.0, 0.0 ) - flat * flat.x );\n"
	"\tfloat3 over = cross ( flat, along ) * hand;\n"
	"\tmade.bump = float3 ( dot ( n, along ), dot ( n, over ), max ( dot ( n, flat ), 0.02 ) );\n"
	"\tfloat2 beyond = water_beyond ( at.world - float3 ( mesh_lamps [ 24u ].w, mesh_lamps [ 25u ].w, mesh_lamps [ 26u ].w ), at.toward_eye );\n"
	"\tfloat3 tint = water.tint_color.rgb;\n"
	"\tfloat most = max ( max ( tint.r, tint.g ), max ( tint.b, 0.0001 ) );\n"
	"\tfloat3 keeps = exp ( -( float3 ( 1.0 ) + ( float3 ( 1.0 ) - tint / most ) * 1.6 ) * ( min ( beyond.x, 5000.0 ) / max ( water.tint_color.w, 0.01 ) ) );\n"
	"\tfloat share = max ( keeps.r, max ( keeps.g, keeps.b ) );\n"
	"\tfloat worn = min ( length ( across ) + length ( down ), 100.0 );\n"
	"\tfloat foam = 0.75 * smoothstep ( 1.1 - water.looks.y * 0.8, 1.9 - water.looks.y * 0.8, fold / max ( water.edges.y, 0.0001 ) * 1.6 ) * step ( 0.001, water.looks.y );\n"
	"\tif ( water.looks.z > 0.0 ) {\n"
	"\t\tfloat beach = saturate ( 1.0 - beyond.y / water.looks.z );\n"
	"\t\tfoam = max ( foam, beach * ( 0.65 + 0.35 * sin ( beyond.y / water.looks.z * 9.0 + time * 1.2 ) ) );\n"
	"\t}\n"
	"\tif ( foam > 0.001 && !under ) {\n"
	"\t\tfloat lace = water_lace ( where * 1.7 + slope * 0.6 ) * 0.6 + water_lace ( where * 4.3 - slope * 0.4 ) * 0.4;\n"
	"\t\tlace = lerp ( lace, 0.45, saturate ( worn * 1.5 ) );\n"
	"\t\tfoam = saturate ( foam * 1.6 ) * smoothstep ( 1.0 - foam, 1.4 - foam * 0.7, lace + 0.12 );\n"
	"\t} else {\n"
	"\t\tfoam = 0.0;\n"
	"\t}\n"
	"\tmade.rough = min ( pow ( 0.00002 + lost * 2.0, 0.25 ), 0.7 );\n"
	"\tmade.metal = 0.0;\n"
	"\tmade.bend = 1.33;\n"
	"\tmade.thick = min ( beyond.x, 3.0 ) * 0.4;\n"
	"\tmade.glass = share;\n"
	"\tmade.color = float4 ( lerp ( tint, keeps / max ( share, 0.0001 ), share ), 1.0 );\n"
	"\tif ( under ) {\n"
	"\t\tfloat slant = saturate ( dot ( n, at.toward_eye ) );\n"
	"\t\tmade.glass = smoothstep ( 0.6, 0.72, slant );\n"
	"\t\tmade.bend = 1.0;\n"
	"\t\tmade.thick = 0.0;\n"
	"\t\tif ( beyond.x > 99999.0 ) {\n"
	"\t\t\tmade.glow = mesh_around_seen ( at.world - float3 ( mesh_lamps [ 24u ].w, mesh_lamps [ 25u ].w, mesh_lamps [ 26u ].w ), -n, normalize ( refract ( -at.toward_eye, n, 1.33 ) + float3 ( 0.0, 0.001, 0.0 ) ), 0.05 ) * made.glass;\n"
	"\t\t\tmade.color = float4 ( tint * ( 1.0 - made.glass ), 1.0 );\n"
	"\t\t\tmade.glass = 0.0;\n"
	"\t\t} else {\n"
	"\t\t\tmade.color = float4 ( lerp ( tint, float3 ( 1.0 ), made.glass ), 1.0 );\n"
	"\t\t}\n"
	"\t}\n"
	"\tmade.glass *= 1.0 - foam;\n"
	"\tmade.color.rgb = lerp ( made.color.rgb, float3 ( 0.85 ), foam );\n"
	"\tmade.rough = lerp ( made.rough, 0.9, foam );\n"
	"\treturn made;\n"
	"}\n";

bool graphics::waters_code ( const stock::text& path, stock::text& source ) {

	bool moves = path == WATERS_MOVING;

	if ( !moves && !( path == WATERS_CODE ) )
		return false;

	source = stock::text ( moves ? waters_moving_source : waters_source );

	return true;

}

bool graphics::waters_grid_is ( stock::name path ) {

	return !path.empty ( ) && stock::text ( path.get ( ) ) == WATERS_GRID;

}

bool graphics::waters_look_is ( stock::name path ) {

	return !path.empty ( ) && stock::text ( path.get ( ) ).starts ( WATERS_LOOK );

}

void graphics::waters_point ( models::model& into, float x, float z ) {

	models::model_vertex& made = into.vertices.push ( models::model_vertex ( ) );

	made.position [ 0 ] = x;
	made.position [ 2 ] = z;
	made.uv [ 0 ] = x;
	made.uv [ 1 ] = z;

}

void graphics::waters_grid ( models::model& into ) {

	int32_t across = WATERS_SIDE + 1;
	int32_t half = WATERS_SIDE / 2;
	models::model_part part;

	into = models::model ( );

	for ( int32_t ring = 0; ring < WATERS_RINGS; ring++ ) {

		float cell = WATERS_CELL * static_cast < float > ( 1 << ring );
		int32_t first = into.vertices.count ( );

		for ( int32_t z = 0; z < across; z++ )
			for ( int32_t x = 0; x < across; x++ )
				waters_point ( into, static_cast < float > ( x - half ) * cell, static_cast < float > ( z - half ) * cell );

		auto corner = [ & ] ( int32_t x, int32_t z ) {

			if ( ring + 1 < WATERS_RINGS && ( x == 0 || x == WATERS_SIDE ) )
				z = z / 2 * 2;

			if ( ring + 1 < WATERS_RINGS && ( z == 0 || z == WATERS_SIDE ) )
				x = x / 2 * 2;

			return static_cast < uint32_t > ( first + z * across + x );

		};

		for ( int32_t z = 0; z < WATERS_SIDE; z++ ) {

			for ( int32_t x = 0; x < WATERS_SIDE; x++ ) {

				if ( ring > 0 && x >= half / 2 && x < half / 2 + half && z >= half / 2 && z < half / 2 + half )
					continue;

				const uint32_t four [ 4 ] = { corner ( x, z ), corner ( x + 1, z ), corner ( x + 1, z + 1 ), corner ( x, z + 1 ) };
				const int32_t order [ 6 ] = { 0, 2, 1, 0, 3, 2 };

				for ( int32_t t = 0; t < 2; t++ ) {

					uint32_t a = four [ order [ t * 3 ] ];
					uint32_t b = four [ order [ t * 3 + 1 ] ];
					uint32_t c = four [ order [ t * 3 + 2 ] ];

					if ( a == b || b == c || a == c )
						continue;

					into.indices.push ( a );
					into.indices.push ( b );
					into.indices.push ( c );

				}

			}

		}

	}

	part.index_count = into.indices.count ( );
	into.parts.push ( part );
	models::model_bounds ( into );

}

void graphics::waters_knob ( models::material& into, const char* name, float a, float b, float c, float d ) {

	models::material_knob made;

	made.name = stock::text ( name );
	made.values [ 0 ] = a;
	made.values [ 1 ] = b;
	made.values [ 2 ] = c;
	made.values [ 3 ] = d;
	made.count = 4;
	into.knobs.push ( stock::move ( made ) );

}

void graphics::waters_look ( const water_item& from, models::material& out ) {

	const lathe::water_3d& of = from.settings;
	lathe::water_waves waves = lathe::water_make ( of );

	out = models::material ( );
	out.code = stock::text ( WATERS_CODE );
	out.moving = stock::text ( WATERS_MOVING );
	out.moving_reach = stock::clamp ( of.height, 0.0f, 60.0f ) * 2.0f;
	out.glass = 1.0f;
	out.bend = 1.33f;
	out.rough = 0.05f;
	out.blend = models::material_blend::SOLID;
	out.sides = models::material_sides::BOTH;

	for ( int32_t i = 0; i < LATHE_WATER_WAVES; i++ ) {

		const lathe::water_wave& one = waves.rows [ i ];

		waters_knob ( out, stock::writer ( ).add ( "waves_" ).number ( i ).take ( ).get ( ), one.across, one.along, one.rises, one.turns );

	}

	bool ends = of.size.x > 0.0f && of.size.y > 0.0f;

	waters_knob ( out, "tint_color", of.color.x, of.color.y, of.color.z, stock::clamp ( of.clear, 0.05f, 1000.0f ) );
	waters_knob ( out, "area", from.place [ 0 ], from.place [ 1 ], ends ? of.size.x : 0.0f, ends ? of.size.y : 0.0f );
	waters_knob ( out, "looks", stock::clamp ( of.ripples, 0.0f, 1.0f ), stock::clamp ( of.foam, 0.0f, 1.0f ), stock::clamp ( of.shore, 0.0f, 20.0f ), waves.sharp );
	waters_knob ( out, "edges", 0.0f, stock::clamp ( of.steep, 0.0f, 1.0f ), 0.0f, 0.0f );

}

void graphics::waters_show ( mesh_drawer& drawer, const stock::list < water_item >& all ) {

	for ( const water_item& one : all ) {

		water_item* found = nullptr;

		for ( water_item& was : drawer.waters )
			if ( was.look == one.look )
				found = &was;

		if ( found && stock::bytes_equal ( &found->settings, &one.settings, sizeof ( one.settings ) ) && stock::bytes_equal ( found->place, one.place, sizeof ( one.place ) ) && materials_slot ( drawer, one.look ) >= 0 )
			continue;

		models::material look;

		if ( !found )
			found = &drawer.waters.push ( water_item ( ) );

		*found = one;
		waters_look ( one, look );
		materials_show ( drawer, one.look, look );

	}

}