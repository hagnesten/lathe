#include "graphics/liquids/liquids.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/paints/paints.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::liquids_plain_source =
	"\n"
	"mesh_to_pixel liquid_cut ( mesh_to_pixel given ) {\n"
	"\treturn given;\n"
	"}\n"
	"\n"
	"float liquid_below ( mesh_to_pixel from ) {\n"
	"\treturn 0.0;\n"
	"}\n"
	"\n"
	"surface liquid_top ( surface made, mesh_to_pixel from ) {\n"
	"\treturn made;\n"
	"}\n";

constinit const char* const graphics::liquids_source =
	"\n"
	"mesh_to_pixel liquid_cut ( mesh_to_pixel given ) {\n"
	"\tmesh_to_pixel made = given;\n"
	"\tfloat over = dot ( given.fill.xyz, given.world ) - given.fill.w;\n"
	"\tfloat reach;\n"
	"\tfloat3 ray = met_ray ( given, reach );\n"
	"\tbool leaves = met_leaves ( given, ray );\n"
	"\tfloat falling = dot ( given.fill.xyz, ray );\n"
	"\tmade.top.a = 0;\n"
	"\tif ( over > 0 )\n"
	"\t\tdiscard;\n"
	"\tif ( falling < 0 && leaves ) {\n"
	"\t\tmade.world = given.world - ray * ( over / falling );\n"
	"\t\tmade.normal = given.fill.xyz;\n"
	"\t\tmade.tangent = float4 ( 0, 0, 0, 0 );\n"
	"\t\tmade.top.a = given.top.a;\n"
	"\t}\n"
	"\treturn made;\n"
	"}\n"
	"\n"
	"float liquid_below ( mesh_to_pixel from ) {\n"
	"\treturn max ( from.fill.w - dot ( from.fill.xyz, from.world ), 0.0 );\n"
	"}\n"
	"\n"
	"surface liquid_top ( surface made, mesh_to_pixel from ) {\n"
	"\tmade.color.rgb = lerp ( made.color.rgb, from.top.rgb, from.top.a );\n"
	"\treturn made;\n"
	"}\n";

void graphics::liquids_fill ( const mesh_item& from, const float* low, const float* high, mesh_instance& into ) {

	if ( !from.liquid )
		return;

	const stock::vector3 up = stock::normalize ( stock::vector3 { from.lean [ 0 ], 1.0f, from.lean [ 1 ] } );
	stock::vector3 middle = { from.model [ 12 ], from.model [ 13 ], from.model [ 14 ] };
	float reach [ 3 ] = { };

	for ( int32_t c = 0; c < 3; c++ ) {

		stock::vector3 side = { from.model [ c * 4 ], from.model [ c * 4 + 1 ], from.model [ c * 4 + 2 ] };

		middle = middle + side * ( ( low [ c ] + high [ c ] ) * 0.5f );
		reach [ c ] = stock::abs ( stock::dot ( side, up ) ) * ( high [ c ] - low [ c ] ) * 0.5f;

	}

	if ( from.file.empty ( ) && from.shape == solid::CAPSULE ) {

		reach [ 0 ] *= SOLIDS_CAPSULE_RADIUS * 2.0f;
		reach [ 2 ] *= SOLIDS_CAPSULE_RADIUS * 2.0f;

	}

	bool ball = from.file.empty ( ) && from.shape == solid::SPHERE;
	bool round = ball || ( from.file.empty ( ) && ( from.shape == solid::CYLINDER || from.shape == solid::CAPSULE ) );
	float across = round ? stock::sqrt ( reach [ 0 ] * reach [ 0 ] + reach [ 2 ] * reach [ 2 ] ) : reach [ 0 ] + reach [ 2 ];
	float most = ball ? stock::sqrt ( across * across + reach [ 1 ] * reach [ 1 ] ) : across + reach [ 1 ];

	stock::bytes_copy ( into.fill, &up, 12 );
	into.fill [ 3 ] = stock::dot ( up, middle ) + ( from.fill * 2.0f - 1.0f ) * most * LIQUIDS_MARGIN;
	stock::bytes_copy ( into.top, from.top, 16 );

}

float graphics::liquids_reach ( const mesh_drawer& drawer, const mesh_item& of ) {

	if ( !of.liquid )
		return 0.0f;

	int32_t slot = modeling_find ( drawer, of.file );
	float most = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		stock::vector3 side = { of.model [ c * 4 ], of.model [ c * 4 + 1 ], of.model [ c * 4 + 2 ] };

		most = stock::max ( most, stock::length ( side ) * ( slot < 0 ? 1.0f : drawer.files [ slot ].high [ c ] - drawer.files [ slot ].low [ c ] ) );

	}

	return most * 0.5f;

}

int32_t graphics::liquids_key ( int32_t paint ) {

	return PAINTS_MOST + 1 + paint;

}

graphics::liquid_look& graphics::liquids_look ( mesh_drawer& drawer, int32_t paint ) {

	uint64_t version = paint < 0 ? 0 : drawer.paints [ paint ].version;
	int32_t at = 0;

	while ( at < drawer.liquids.count ( ) && drawer.liquids [ at ].paint != paint )
		at++;

	if ( at == drawer.liquids.count ( ) )
		drawer.liquids.push ( liquid_look ( ) );
	else if ( drawer.liquids [ at ].version == version && ( drawer.liquids [ at ].traced || !drawer.met ) )
		return drawer.liquids [ at ];

	liquid_look& made = drawer.liquids [ at ];
	paint_ask ask = paint < 0 ? paint_ask ( ) : drawer.paints [ paint ].program.asked;
	paint_program program;

	ask.traced = drawer.met != nullptr;
	ask.walked = drawer.walks;
	liquids_drop ( drawer, made );
	made.paint = paint;
	made.version = version;

	if ( paints_compile ( drawer.content_root, ask, paint_use::LIQUID, program ) )
		liquids_shaders ( drawer, program, made );

	made.traced = ask.traced;

	return made;

}

void graphics::liquids_shaders ( mesh_drawer& drawer, const paint_program& from, liquid_look& into ) {

	into.traced = from.asked.traced;
	into.pixel = shaders_make ( drawer.on, from.made );
	into.met = into.traced ? shaders_make ( drawer.on, from.met ) : gpu::shader ( );

}

gpu::pipeline graphics::liquids_take ( mesh_drawer& drawer, int32_t paint, sampled_pipeline& plain, liquid_faces faces ) {

	liquid_look& from = liquids_look ( drawer, paint );

	if ( !from.pixel.value )
		return paints_take ( drawer, paint, plain );

	return sampling_take ( drawer.on, liquids_pipeline ( from, paint < 0 ? drawer.layouts [ 2 ] : drawer.paints [ paint ].layout, plain, faces ), drawer.samples, drawer.way );

}

void graphics::liquids_put ( mesh_drawer& drawer, liquid_look& made ) {

	int32_t at = 0;

	while ( at < drawer.liquids.count ( ) && drawer.liquids [ at ].paint != made.paint )
		at++;

	if ( at == drawer.liquids.count ( ) )
		drawer.liquids.push ( liquid_look ( ) );

	liquids_drop ( drawer, drawer.liquids [ at ] );
	drawer.liquids [ at ] = stock::move ( made );
	made = liquid_look ( );

}

graphics::sampled_pipeline& graphics::liquids_pipeline ( liquid_look& from, gpu::bind_layout layout, const sampled_pipeline& plain, liquid_faces faces ) {

	for ( liquid_pipeline& one : from.pipelines )
		if ( one.plain == &plain && one.faces == faces )
			return one.own;

	liquid_pipeline made;

	made.plain = &plain;
	made.faces = faces;
	made.own.desc = plain.desc;
	made.own.desc.pixel = plain.traced ? from.met : from.pixel;
	made.own.desc.layouts [ 2 ] = layout;
	made.own.desc.depth_write = !plain.traced;
	made.own.desc.culling = faces == liquid_faces::ALL ? gpu::cull::NONE : ( faces == liquid_faces::FRONTS ? gpu::cull::BACK : gpu::cull::FRONT );
	made.own.desc.name = "liquid";
	return from.pipelines.push ( made ).own;

}

bool graphics::liquids_use ( mesh_drawer& drawer, gpu::commands list, int32_t paint, sampled_pipeline& plain, liquid_faces faces ) {

	if ( drawer.painting == liquids_key ( paint ) )
		return true;

	drawer.painting = liquids_key ( paint );

	return gpu::pipeline_set ( list, liquids_take ( drawer, paint, plain, faces ) );

}

void graphics::liquids_drop ( mesh_drawer& drawer, liquid_look& from ) {

	if ( from.pixel.value )
		switching_halt ( drawer );

	for ( liquid_pipeline& one : from.pipelines )
		sampling_drop ( drawer.on, one.own );

	from.pipelines.clear ( );
	gpu::shader_destroy ( drawer.on, from.pixel );
	gpu::shader_destroy ( drawer.on, from.met );
	from.pixel = gpu::shader ( );
	from.met = gpu::shader ( );

}

void graphics::liquids_end ( mesh_drawer& drawer ) {

	for ( liquid_look& one : drawer.liquids )
		liquids_drop ( drawer, one );

}