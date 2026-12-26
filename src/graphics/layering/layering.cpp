#include "graphics/layering/layering.h"
#include "graphics/meshes/meshes.h"
#include "graphics/picturing/picturing.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::layering_plain_source =
	"surface layers_add ( surface made, float2 uv, float4 tint ) {\n"
	"\treturn made;\n"
	"}\n"
	"\n";

constinit const char* const graphics::layering_picture_names [ MESH_MATERIAL_PICTURES ] = { "picture", "bumps", "finish", "glow", "shade" };

void graphics::layering_source ( stock::writer& out ) {

	out.add ( "[material] uniform mesh_over {\n\tfloat4 layer [ 30 ];\n\tfloat4 edge;\n}\n[material] texture2d mesh_over_mask;\n" );

	for ( int32_t l = 0; l < MATERIAL_LAYERS; l++ )
		for ( const char* name : layering_picture_names )
			out.add ( "[material] texture2d mesh_over" ).number ( l + 1 ).letter ( '_' ).add ( name ).add ( ";\n" );

	out.add (
		"\n"
		"surface layers_blend ( surface below, surface above, float amount ) {\n"
		"\tsurface made;\n"
		"\tmade.color = lerp ( below.color, above.color, amount );\n"
		"\tmade.bump = lerp ( below.bump, above.bump, amount );\n"
		"\tmade.metal = lerp ( below.metal, above.metal, amount );\n"
		"\tmade.rough = lerp ( below.rough, above.rough, amount );\n"
		"\tmade.glow = lerp ( below.glow, above.glow, amount );\n"
		"\tmade.shade = lerp ( below.shade, above.shade, amount );\n"
		"\tmade.coat = lerp ( below.coat, above.coat, amount );\n"
		"\tmade.coat_rough = lerp ( below.coat_rough, above.coat_rough, amount );\n"
		"\tmade.cloth = lerp ( below.cloth, above.cloth, amount );\n"
		"\tmade.cloth_rough = lerp ( below.cloth_rough, above.cloth_rough, amount );\n"
		"\tmade.through = lerp ( below.through, above.through, amount );\n"
		"\tmade.soft = lerp ( below.soft, above.soft, amount );\n"
		"\tmade.soft_depth = lerp ( below.soft_depth, above.soft_depth, amount );\n"
		"\tmade.soft_spread = lerp ( below.soft_spread, above.soft_spread, amount );\n"
		"\tmade.stretch = lerp ( below.stretch, above.stretch, amount );\n"
		"\tmade.stretch_turn = lerp ( below.stretch_turn, above.stretch_turn, amount );\n"
		"\tmade.glass = lerp ( below.glass, above.glass, amount );\n"
		"\tmade.bend = lerp ( below.bend, above.bend, amount );\n"
		"\tmade.thick = lerp ( below.thick, above.thick, amount );\n"
		"\tmade.hair = lerp ( below.hair, above.hair, amount );\n"
		"\tmade.hair_lift = lerp ( below.hair_lift, above.hair_lift, amount );\n"
		"\treturn made;\n"
		"}\n"
		"\n"
		"surface layers_add ( surface made, float2 uv, float4 tint ) {\n"
		"\tfloat3 shown = saturate ( ( sample_bias ( mesh_over_mask, mesh_picture_filter, uv, mesh_finer ( ) ).rgb - 0.5 ) * mesh_over.edge.x + 0.5 );\n"
		"\tfloat2 at;\n"
		"\tfloat4 worn;\n"
		"\tfloat3 carved;\n"
		"\tsurface above;\n"
	);

	for ( int32_t l = 0; l < MATERIAL_LAYERS; l++ ) {

		int32_t first = l * 10;

		out.add ( "\tat = uv * mesh_over.layer [ " ).number ( first + 3 ).add ( " ].xy + mesh_over.layer [ " ).number ( first + 3 ).add ( " ].zw;\n" );
		out.add ( "\tworn = sample_bias ( mesh_over" ).number ( l + 1 ).add ( "_finish, mesh_picture_filter, at, mesh_finer ( ) );\n" );
		out.add ( "\tabove.color = tint * mesh_over.layer [ " ).number ( first ).add ( " ] * sample_bias ( mesh_over" ).number ( l + 1 ).add ( "_picture, mesh_picture_filter, at, mesh_finer ( ) );\n" );
		out.add ( "\tcarved = sample_bias ( mesh_over" ).number ( l + 1 ).add ( "_bumps, mesh_picture_filter, at, mesh_finer ( ) ).xyz * 2.0 - 1.0;\n\tabove.bump = carved * float3 ( mesh_over.layer [ " ).number ( first + 1 ).add ( " ].zz, 1.0 );\n" );
		out.add ( "\tabove.metal = mesh_over.layer [ " ).number ( first + 1 ).add ( " ].x * worn.b;\n\tabove.rough = mesh_rough_far ( mesh_over.layer [ " ).number ( first + 1 ).add ( " ].y * worn.g, carved, mesh_over.layer [ " ).number ( first + 1 ).add ( " ].z, at );\n" );
		out.add ( "\tabove.glow = mesh_over.layer [ " ).number ( first + 2 ).add ( " ].rgb * sample_bias ( mesh_over" ).number ( l + 1 ).add ( "_glow, mesh_picture_filter, at, mesh_finer ( ) ).rgb;\n" );
		out.add ( "\tabove.shade = lerp ( 1.0, sample_bias ( mesh_over" ).number ( l + 1 ).add ( "_shade, mesh_picture_filter, at, mesh_finer ( ) ).r, mesh_over.layer [ " ).number ( first + 2 ).add ( " ].w );\n" );
		out.add ( "\tabove.coat = mesh_over.layer [ " ).number ( first + 4 ).add ( " ].x;\n\tabove.coat_rough = mesh_over.layer [ " ).number ( first + 4 ).add ( " ].y;\n" );
		out.add ( "\tabove.stretch = mesh_over.layer [ " ).number ( first + 4 ).add ( " ].z;\n\tabove.stretch_turn = mesh_over.layer [ " ).number ( first + 4 ).add ( " ].w;\n" );
		out.add ( "\tabove.cloth = mesh_over.layer [ " ).number ( first + 5 ).add ( " ].rgb;\n\tabove.cloth_rough = mesh_over.layer [ " ).number ( first + 5 ).add ( " ].w;\n" );
		out.add ( "\tabove.through = mesh_over.layer [ " ).number ( first + 6 ).add ( " ].rgb;\n\tabove.soft_spread = mesh_over.layer [ " ).number ( first + 6 ).add ( " ].w;\n" );
		out.add ( "\tabove.soft = mesh_over.layer [ " ).number ( first + 7 ).add ( " ].rgb;\n\tabove.soft_depth = mesh_over.layer [ " ).number ( first + 7 ).add ( " ].w;\n" );
		out.add ( "\tabove.glass = mesh_over.layer [ " ).number ( first + 8 ).add ( " ].x;\n\tabove.bend = mesh_over.layer [ " ).number ( first + 8 ).add ( " ].y;\n\tabove.thick = mesh_over.layer [ " ).number ( first + 8 ).add ( " ].z;\n" );
		out.add ( "\tabove.hair = mesh_over.layer [ " ).number ( first + 9 ).add ( " ].x;\n\tabove.hair_lift = mesh_over.layer [ " ).number ( first + 9 ).add ( " ].y;\n" );
		out.add ( "\tmade = layers_blend ( made, above, shown." ).add ( l == 0 ? "r" : l == 1 ? "g" : "b" ).add ( " * mesh_over.edge." ).add ( l == 0 ? "y" : l == 1 ? "z" : "w" ).add ( " );\n" );

	}

	out.add ( "\treturn made;\n}\n\n" );

}

void graphics::layering_values_of ( const models::material& look, layering_values& out ) {

	out.edge [ 0 ] = 1.0f / stock::max ( 1.0f - look.layer_edge, 0.004f );

	for ( int32_t l = 0; l < look.over.count ( ); l++ ) {

		materials_values ( look.over [ l ], out.layers [ l ] );
		out.edge [ 1 + l ] = look.layers [ l ].empty ( ) ? 0.0f : 1.0f;

	}

}

stock::text graphics::layering_binding ( int32_t picture ) {

	if ( picture == LAYERING_PICTURES - 1 )
		return stock::text ( "mesh_over_mask" );

	return stock::writer ( ).add ( "mesh_over" ).number ( picture / MESH_MATERIAL_PICTURES + 1 ).letter ( '_' ).add ( layering_picture_names [ picture % MESH_MATERIAL_PICTURES ] ).take ( );

}

void graphics::layering_gather ( mesh_drawer& drawer, const models::material& look ) {

	for ( const models::material& layer : look.over )
		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			picturing_file ( drawer, stock::name ( layer.pictures [ p ] ), materials_shows ( p ), layer.packing );

}

void graphics::layering_pictures ( const mesh_drawer& drawer, const models::material& look, uint32_t* out ) {

	for ( int32_t i = 0; i < LAYERING_PICTURES; i++ ) {

		int32_t layer = i / MESH_MATERIAL_PICTURES;
		int32_t picture = i % MESH_MATERIAL_PICTURES;
		bool mask = i == LAYERING_PICTURES - 1;
		gpu::texture found = mask ? picturing_found ( drawer, stock::name ( look.pictures [ MATERIAL_MASK ] ), false ) : layer < look.over.count ( ) ? picturing_found ( drawer, stock::name ( look.over [ layer ].pictures [ picture ] ), materials_shows ( picture ) ) : gpu::texture ( );

		out [ i ] = found.value ? found.value : !mask && picture == 1 ? drawer.flat.value : drawer.white.value;

	}

}