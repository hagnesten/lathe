#include "graphics/wind/wind.h"
#include "graphics/meshes/meshes.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::wind_values_source =
	"[material] uniform mesh_material {\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 tiling;\n"
	"\tfloat4 coat;\n"
	"\tfloat4 cloth;\n"
	"\tfloat4 through;\n"
	"\tfloat4 soft;\n"
	"\tfloat4 glass;\n"
	"\tfloat4 strand;\n"
	"\tfloat4 wind_bend;\n"
	"\tfloat4 wind_phase;\n"
	"}\n"
	"\n";

constinit const char* const graphics::wind_source =
	"float3 wind_moved ( float3 world, float3 local, float3 facing, float3 up, float2 span, float2 place ) {\n"
	"\tfloat4 bend = mesh_material.wind_bend;\n"
	"\tfloat4 phase = mesh_material.wind_phase;\n"
	"\tfloat share = ( local.y - span.x ) * span.y;\n"
	"\tif ( bend.z + bend.w <= 0 || share <= 0 )\n"
	"\t\treturn world;\n"
	"\tfloat force = length ( bend.xy );\n"
	"\tfloat2 toward = bend.xy / max ( force, 0.0001 );\n"
	"\tfloat2 aside = float2 ( -toward.y, toward.x );\n"
	"\tfloat first = phase.x + dot ( place, toward ) * 0.5;\n"
	"\tfloat second = phase.y + dot ( place, toward ) * 1.3 + dot ( place, aside ) * 0.9;\n"
	"\tfloat gust = 1.0 + phase.w * ( 0.6 * sin ( first ) + 0.4 * sin ( second ) );\n"
	"\tfloat2 lean = ( toward * gust + aside * ( 0.2 * sin ( phase.z + second ) ) ) * ( force * bend.z * share * share );\n"
	"\tfloat rise = ( local.y - span.x ) * length ( up );\n"
	"\tfloat far = max ( length ( lean ), 0.00001 );\n"
	"\tfloat kept = min ( far, rise * 0.9 );\n"
	"\tfloat3 moved = world + float3 ( lean.x, 0, lean.y ) * ( kept / far );\n"
	"\tmoved.y -= rise - sqrt ( rise * rise - kept * kept );\n"
	"\tfloat3 leaf = facing / max ( length ( facing ), 0.00001 );\n"
	"\treturn moved + leaf * ( bend.w * force * min ( share, 1.0 ) * sin ( phase.z * 5.0 + first * 3.0 + dot ( local, float3 ( 7, 5, 11 ) ) ) );\n"
	"}\n"
	"\n";

void graphics::wind_values_of ( const wind_state& wind, float sway, float flutter, wind_values& out ) {

	const double rates [ 3 ] = { -1.0, -1.7, 3.0 };

	out.bend [ 0 ] = wind.toward [ 0 ] * wind.strength;
	out.bend [ 1 ] = wind.toward [ 1 ] * wind.strength;
	out.bend [ 2 ] = wind.strength > 0.0f ? sway : 0.0f;
	out.bend [ 3 ] = wind.strength > 0.0f ? flutter : 0.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		double turns = wind.turns * rates [ i ];

		out.phase [ i ] = static_cast < float > ( ( turns - stock::floor ( turns ) ) * 2.0 * stock::pi );

	}

	out.phase [ 3 ] = wind.gusts;

}

float graphics::wind_reach ( const wind_state& wind, const material_slot& of ) {

	return ( of.sway * ( 1.2f + wind.gusts ) + of.flutter ) * wind.strength;

}

float graphics::wind_reach_most ( const mesh_drawer& drawer, const solid_batch& of ) {

	float most = 0.0f;

	for ( stock::name path : of.materials ) {

		const material_slot* look = materials_find ( drawer, path );

		most = look ? stock::max ( most, wind_reach ( drawer.wind, *look ) ) : most;

	}

	return most;

}

uint64_t graphics::wind_key ( const wind_state& wind ) {

	wind_values values;

	wind_values_of ( wind, 1.0f, 1.0f, values );

	return stock::hash_bytes ( &values, WIND_VALUE_BYTES );

}

uint64_t graphics::wind_shadow_key ( const mesh_drawer& drawer, const solid_batch* standing, const mesh_item* items, int32_t count, float texel ) {

	float most = standing ? wind_reach_most ( drawer, *standing ) : 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		const material_slot* look = items [ i ].casts ? materials_find ( drawer, items [ i ].material ) : nullptr;

		most = look ? stock::max ( most, wind_reach ( drawer.wind, *look ) ) : most;

	}

	return most > texel ? wind_key ( drawer.wind ) : 0;

}

bool graphics::wind_place ( const mesh_drawer& drawer, const mesh_item& item, float low, float high, mesh_instance& into ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( !look || look->sway + look->flutter <= 0.0f || high <= low )
		return false;

	into.model [ 3 ] = low;
	into.model [ 7 ] = 1.0f / ( high - low );
	into.model [ 11 ] = static_cast < float > ( drawer.origin [ 0 ] + item.model [ 12 ] );
	into.model [ 15 ] = static_cast < float > ( drawer.origin [ 2 ] + item.model [ 14 ] );

	return true;

}