#include "graphics/beams/beams.h"
#include "graphics/shaders/shaders.h"
#include "graphics/shines/shines.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::beam_source =
	"struct beam_instance {\n"
	"\tfloat4 place;\n"
	"\tfloat4 aim;\n"
	"\tfloat4 color;\n"
	"\tfloat4 shape;\n"
	"\tfloat4 box;\n"
	"\tfloat4 own;\n"
	"\tfloat4 map;\n"
	"}\n"
	"\n"
	"[draw] uniform beam_camera {\n"
	"\tfloat4x4 view;\n"
	"}\n"
	"\n"
	"[material] texture2d beam_surface;\n"
	"[material] texture2d beam_picture;\n"
	"[material] sampler beam_filter;\n"
	"[material] buffer < float4 > beam_rows;\n"
	"\n"
	"struct beam_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 at;\n"
	"\tfloat2 screen;\n"
	"\tfloat4 place;\n"
	"\tfloat4 aim;\n"
	"\tfloat4 color;\n"
	"\tfloat4 shape;\n"
	"\tfloat4 own;\n"
	"\tfloat4 map;\n"
	"}\n"
	"\n"
	"float4 light_picture ( float2 uv ) {\n"
	"\treturn sample_level ( beam_picture, beam_filter, uv, 0.0 );\n"
	"}\n"
	"\n"
	"vertex beam_to_pixel beam_vertex ( beam_instance from, uint corner_index : vertex_index ) {\n"
	"\tbeam_to_pixel out;\n"
	"\tfloat2 corner = float2 ( float ( corner_index & 1u ), float ( ( corner_index >> 1u ) & 1u ) );\n"
	"\tout.at = lerp ( from.box.xy, from.box.zw, corner );\n"
	"\tout.position = beam_camera.view * float4 ( out.at, 0, 1 );\n"
	"\tout.screen = float2 ( out.position.x * 0.5 + 0.5, 0.5 - out.position.y * 0.5 );\n"
	"\tout.place = from.place;\n"
	"\tout.aim = from.aim;\n"
	"\tout.color = from.color;\n"
	"\tout.shape = from.shape;\n"
	"\tout.own = from.own;\n"
	"\tout.map = from.map;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float beam_turn ( float2 toward ) {\n"
	"\tfloat whole = abs ( toward.x ) + abs ( toward.y );\n"
	"\tif ( whole <= 0.0 )\n"
	"\t\treturn 0.0;\n"
	"\tfloat side = toward.x / whole;\n"
	"\treturn toward.y >= 0.0 ? 1.0 - side : 3.0 + side;\n"
	"}\n"
	"\n"
	"uint beam_low ( int count ) {\n"
	"\tif ( count >= 32 )\n"
	"\t\treturn 0xffffffffu;\n"
	"\treturn count <= 0 ? 0u : ( 1u << uint ( count ) ) - 1u;\n"
	"}\n"
	"\n"
	"float beam_open ( float2 at, float2 source, float span, int rows, int bin ) {\n"
	"\tfloat2 toward = source - at;\n"
	"\tfloat reach = length ( toward );\n"
	"\tfloat2 along = toward / reach;\n"
	"\tfloat2 side = float2 ( -along.y, along.x );\n"
	"\tfloat scale = reach / max ( span, 0.01 );\n"
	"\tfloat4 head = beam_rows [ uint ( rows + bin / 2 ) ];\n"
	"\tfloat2 list = ( bin & 1 ) != 0 ? head.zw : head.xy;\n"
	"\tint first = rows + int ( list.x + 0.5 );\n"
	"\tint count = int ( list.y + 0.5 );\n"
	"\tuint low = 0u;\n"
	"\tuint high = 0u;\n"
	"\tfor ( int k = 0; k < count; k++ ) {\n"
	"\t\tfloat4 edge = beam_rows [ uint ( first + k ) ];\n"
	"\t\tfloat2 a = edge.xy - at;\n"
	"\t\tfloat2 b = edge.zw - at;\n"
	"\t\tif ( a.x * b.y - a.y * b.x <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat2 from = float2 ( dot ( a, along ), dot ( a, side ) );\n"
	"\t\tfloat2 until = float2 ( dot ( b, along ), dot ( b, side ) );\n"
	"\t\tif ( max ( from.x, until.x ) < 0.001 || min ( from.x, until.x ) > reach )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat2 step = until - from;\n"
	"\t\tif ( from.x < 0.001 )\n"
	"\t\t\tfrom += step * ( ( 0.001 - from.x ) / step.x );\n"
	"\t\telse if ( from.x > reach )\n"
	"\t\t\tfrom += step * ( ( reach - from.x ) / step.x );\n"
	"\t\tif ( until.x < 0.001 )\n"
	"\t\t\tuntil += step * ( ( 0.001 - until.x ) / step.x );\n"
	"\t\telse if ( until.x > reach )\n"
	"\t\t\tuntil += step * ( ( reach - until.x ) / step.x );\n"
	"\t\tfloat one = from.y / from.x * scale;\n"
	"\t\tfloat two = until.y / until.x * scale;\n"
	"\t\tint begin = int ( clamp ( ceil ( min ( one, two ) * 32.0 + 31.5 ), 0.0, 64.0 ) );\n"
	"\t\tint end = int ( clamp ( ceil ( max ( one, two ) * 32.0 + 31.5 ), 0.0, 64.0 ) );\n"
	"\t\tlow |= beam_low ( end ) & ~beam_low ( begin );\n"
	"\t\thigh |= beam_low ( end - 32 ) & ~beam_low ( begin - 32 );\n"
	"\t\tif ( ( low & high ) == 0xffffffffu )\n"
	"\t\t\treturn 0.0;\n"
	"\t}\n"
	"\treturn 1.0 - float ( count_bits ( low ) + count_bits ( high ) ) / 64.0;\n"
	"}\n"
	"\n"
	"pixel float4 beam_pixel ( beam_to_pixel from ) {\n"
	"\tfloat radius = from.place.z;\n"
	"\tint form = int ( from.place.w + 0.5 );\n"
	"\tbool pictured = ( form & 4 ) != 0;\n"
	"\tbool coded = ( form & 8 ) != 0;\n"
	"\tint kind = form & 3;\n"
	"\tfloat2 aim = from.aim.xy;\n"
	"\tfloat2 across = float2 ( -aim.y, aim.x );\n"
	"\tfloat2 off = from.at - from.place.xy;\n"
	"\tfloat2 local = float2 ( dot ( off, aim ), dot ( off, across ) );\n"
	"\tfloat2 gap = off;\n"
	"\tfloat2 source = from.place.xy;\n"
	"\tfloat3 light = from.color.rgb;\n"
	"\tlight_place place;\n"
	"\tplace.world = float2 ( from.map.y + from.at.x * from.map.x, from.map.z - from.at.y * from.map.x );\n"
	"\tplace.center = float2 ( from.map.y + from.place.x * from.map.x, from.map.z - from.place.y * from.map.x );\n"
	"\tplace.off = float2 ( local.x, -local.y ) * from.map.x;\n"
	"\tplace.far = 0.0;\n"
	"\tplace.reach = radius * from.map.x;\n"
	"\tplace.share = 1.0;\n"
	"\tplace.cone = 1.0;\n"
	"\tplace.uv = from.screen;\n"
	"\tplace.color = light * 2.0;\n"
	"\tplace.time = from.map.w;\n"
	"\tplace.own = from.own;\n"
	"\tif ( kind == 3 ) {\n"
	"\t\tgap = aim * radius;\n"
	"\t\tsource = from.at - gap;\n"
	"\t} else {\n"
	"\t\tif ( kind == 2 ) {\n"
	"\t\t\tfloat2 past = local - clamp ( local, -from.aim.zw, from.aim.zw );\n"
	"\t\t\tgap = aim * past.x + across * past.y;\n"
	"\t\t}\n"
	"\t\tfloat away = length ( gap );\n"
	"\t\tfloat2 uv = local / ( from.aim.zw + radius ) * 0.5 + 0.5;\n"
	"\t\tif ( ( pictured || coded ) && ( min ( uv.x, uv.y ) < 0.0 || max ( uv.x, uv.y ) > 1.0 ) )\n"
	"\t\t\tdiscard;\n"
	"\t\tplace.uv = uv;\n"
	"\t\tplace.far = away * from.map.x;\n"
	"\t\tplace.share = max ( 1.0 - away / radius, 0.0 );\n"
	"\t\tif ( pictured ) {\n"
	"\t\t\tfloat4 seen = light_picture ( uv );\n"
	"\t\t\tlight = light * seen.rgb * seen.a;\n"
	"\t\t} else {\n"
	"\t\t\tif ( away >= radius && !coded )\n"
	"\t\t\t\tdiscard;\n"
	"\t\t\tfloat share = place.share;\n"
	"\t\t\tlight = light * ( share * share * ( 3.0 - 2.0 * share ) );\n"
	"\t\t}\n"
	"\t\tif ( kind == 1 && away > 0.0001 )\n"
	"\t\t\tplace.cone = smoothstep ( from.shape.y, from.shape.x, local.x / away );\n"
	"\t\tlight = light * place.cone;\n"
	"\t}\n"
	"\tlight = max ( shine ( light * 2.0, place ) * 0.5, float3 ( 0.0 ) );\n"
	"\tif ( max ( light.r, max ( light.g, light.b ) ) <= 0.0 )\n"
	"\t\tdiscard;\n"
	"\tfloat4 surface = sample_level ( beam_surface, beam_filter, from.screen, 0.0 );\n"
	"\tif ( surface.a > 0.5 ) {\n"
	"\t\tfloat2 facing = surface.rg * 2.0 - 1.0;\n"
	"\t\tfloat3 normal = float3 ( facing, sqrt ( max ( 1.0 - dot ( facing, facing ), 0.0 ) ) );\n"
	"\t\tlight = light * max ( dot ( normal, normalize ( float3 ( -gap.x, gap.y, from.color.w + 0.0001 ) ) ), 0.0 );\n"
	"\t}\n"
	"\tint rows = int ( floor ( from.shape.w + 0.5 ) );\n"
	"\tif ( rows >= 0 && surface.b < 0.5 && dot ( gap, gap ) > 0.0001 ) {\n"
	"\t\tfloat span = from.shape.z;\n"
	"\t\tfloat bin = beam_turn ( off ) * 16.0;\n"
	"\t\tif ( kind == 2 ) {\n"
	"\t\t\tfloat2 side = normalize ( float2 ( -off.y, off.x ) );\n"
	"\t\t\tspan = abs ( dot ( aim, side ) ) * from.aim.z + abs ( dot ( across, side ) ) * from.aim.w;\n"
	"\t\t} else if ( kind == 3 ) {\n"
	"\t\t\tfloat4 scale = beam_rows [ uint ( rows + 32 ) ];\n"
	"\t\t\tbin = ( dot ( from.at, across ) - scale.x ) * scale.y;\n"
	"\t\t}\n"
	"\t\tfloat open = beam_open ( from.at, source, span, rows, int ( clamp ( bin, 0.0, 63.0 ) ) );\n"
	"\t\tlight = max ( shadow ( light * 2.0, open, place ) * 0.5, float3 ( 0.0 ) );\n"
	"\t}\n"
	"\treturn float4 ( light, 0 );\n"
	"}";

bool graphics::beams_begin ( beam_drawer& drawer, gpu::device on ) {

	drawer = beam_drawer ( );
	drawer.on = on;
	drawer.instances.name = "2d lights";
	drawer.rows.name = "2d light casters";
	drawer.rows.uses = GPU_BUFFER_STORAGE;
	drawer.rows.alignment = 16;

	shade::result vertex_code;
	shade::result pixel_code;
	stock::text source = stock::writer ( ).add ( shines_place_source ).add ( shines_fall_source ).add ( shines_shade_source ).add ( beam_source ).take ( );

	if ( !shaders_compile ( source.get ( ), "beam_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "beam_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	const char* names [ BEAMS_BINDINGS ] = { "beam_surface", "beam_picture", "beam_filter", "beam_rows" };
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );

	for ( int32_t i = 0; i < BEAMS_BINDINGS; i++ )
		drawer.slots [ i ] = shaders_binding ( pixel_code.reflect, names [ i ] );

	filter.larger = gpu::filter::LINEAR;
	filter.smaller = gpu::filter::LINEAR;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "2d lights";
	drawer.filter = gpu::sampler_make ( on, filter );

	bool laid = shaders_layouts ( on, stages, 2, drawer.layouts );

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = 64;
	desc.streams [ 0 ].stride = BEAMS_INSTANCE_BYTES;
	desc.streams [ 0 ].per_instance = true;
	desc.stream_count = 1;

	for ( int32_t i = 0; i < BEAMS_INSTANCE_ROWS; i++ )
		desc.attributes [ i ] = gpu::vertex_attribute { i, 0, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attribute_count = BEAMS_INSTANCE_ROWS;
	desc.shape = gpu::topology::TRIANGLE_STRIP;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.blends [ 0 ] = gpu::blend_add ( );
	desc.color_count = 1;
	desc.name = "2d lights";
	drawer.pipeline = laid ? gpu::pipeline_make ( on, desc ) : gpu::pipeline ( );
	drawer.codes.on = on;
	drawer.codes.plain = desc;

	if ( !drawer.pipeline.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the 2D light shaders, layouts or sampler could not be made" );

		return false;

	}

	return true;

}

void graphics::beams_end ( beam_drawer& drawer ) {

	for ( const beam_set& one : drawer.sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	shines_end ( drawer.codes );
	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( gpu::bind_layout layout : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, layout );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	instances_drop ( drawer.on, drawer.instances );
	instances_drop ( drawer.on, drawer.rows );
	drawer = beam_drawer ( );

}

void graphics::beams_clear ( beam_drawer& drawer ) {

	drawer.placed.clear ( );
	drawer.spans.clear ( );
	drawer.written.clear ( );
	drawer.points.clear ( );
	drawer.outlines.clear ( );

}

void graphics::beams_outline ( beam_drawer& drawer, const stock::vector2* points, int32_t count ) {

	beam_outline made;
	bool backward = stock::polygon_area ( points, count ) < 0.0f;

	made.first = drawer.points.count ( );
	made.count = count;
	made.box = stock::polygon_bounds ( points, count );

	for ( int32_t i = 0; i < count; i++ )
		drawer.points.push ( points [ backward ? count - 1 - i : i ] );

	drawer.outlines.push ( made );

}

float graphics::beams_turn ( stock::vector2 toward ) {

	float whole = stock::abs ( toward.x ) + stock::abs ( toward.y );

	if ( whole <= 0.0f )
		return 0.0f;

	float side = toward.x / whole;

	return toward.y >= 0.0f ? 1.0f - side : 3.0f + side;

}

void graphics::beams_edge_bins ( const flat_light& light, float reach, beam_edge& edge ) {

	stock::vector2 center = { light.center [ 0 ], light.center [ 1 ] };
	stock::vector2 a = edge.from - center;
	stock::vector2 b = edge.to - center;
	stock::vector2 along = b - a;
	float size = light.kind == flat_light_kind::AREA ? stock::sqrt ( light.half [ 0 ] * light.half [ 0 ] + light.half [ 1 ] * light.half [ 1 ] ) : light.soft;
	float share = stock::clamp ( -stock::dot ( a, along ) / stock::max ( stock::length_squared ( along ), BEAMS_SLACK ), 0.0f, 1.0f );
	float nearest = stock::length ( a + along * share );
	float facing = stock::polygon_cross ( edge.from, edge.to, center );

	edge.bins = 0;

	if ( nearest > reach || facing > size * stock::length ( along ) )
		return;

	float first = stock::atan2 ( a.y, a.x );
	float turn = stock::atan2 ( a.x * b.y - a.y * b.x, stock::dot ( a, b ) );
	float spare = nearest > size ? stock::asin ( size / nearest ) + BEAMS_SLACK : stock::pi_float;
	float low = stock::min ( first, first + turn ) - spare;
	float high = stock::max ( first, first + turn ) + spare;

	if ( high - low >= stock::pi_float * 2.0f ) {

		edge.bin = 0;
		edge.bins = BEAMS_BINS;

		return;

	}

	const float per = static_cast < float > ( BEAMS_BINS ) / 4.0f;
	int32_t until = stock::min ( static_cast < int32_t > ( beams_turn ( { stock::cos ( high ), stock::sin ( high ) } ) * per ), BEAMS_BINS - 1 );

	edge.bin = stock::min ( static_cast < int32_t > ( beams_turn ( { stock::cos ( low ), stock::sin ( low ) } ) * per ), BEAMS_BINS - 1 );
	edge.bins = ( until - edge.bin + BEAMS_BINS ) % BEAMS_BINS + 1;

	if ( edge.bins == 1 && high - low > stock::pi_float )
		edge.bins = BEAMS_BINS;

}

int32_t graphics::beams_rows ( beam_drawer& drawer, const flat_light& light, stock::polygon_box shown ) {

	bool sun = light.kind == flat_light_kind::SUN;
	stock::vector2 center = { light.center [ 0 ], light.center [ 1 ] };
	stock::vector2 across = { -light.direction [ 1 ], light.direction [ 0 ] };
	const stock::vector2 corners [ 4 ] = { { shown.low_x, shown.low_y }, { shown.high_x, shown.low_y }, { shown.high_x, shown.high_y }, { shown.low_x, shown.high_y } };
	float low = stock::dot ( corners [ 0 ], across );
	float high = low;
	int32_t counts [ BEAMS_BINS ] = { };
	int32_t firsts [ BEAMS_BINS ] = { };
	int32_t total = 0;
	int32_t at = drawer.written.count ( );
	float head [ BEAMS_HEAD_ROWS * 4 ] = { };

	for ( int32_t c = 1; c < 4; c++ ) {

		low = stock::min ( low, stock::dot ( corners [ c ], across ) );
		high = stock::max ( high, stock::dot ( corners [ c ], across ) );

	}

	float per = static_cast < float > ( BEAMS_BINS ) / stock::max ( high - low, 1.0f );
	float reach = light.radius + stock::max ( stock::sqrt ( light.half [ 0 ] * light.half [ 0 ] + light.half [ 1 ] * light.half [ 1 ] ), light.soft );

	drawer.edges.clear ( );

	for ( const beam_outline& one : drawer.outlines ) {

		const stock::vector2* points = drawer.points.data ( ) + one.first;
		stock::polygon_box seen = shown;

		if ( sun ) {

			seen.low_x -= reach;
			seen.low_y -= reach;
			seen.high_x += reach;
			seen.high_y += reach;

		} else {

			seen = { center.x - reach, center.y - reach, center.x + reach, center.y + reach };

		}

		if ( !stock::polygon_boxes_touch ( one.box, seen, 0.0f ) || ( !sun && stock::polygon_holds ( points, one.count, center ) ) )
			continue;

		for ( int32_t p = 0; p < one.count; p++ ) {

			beam_edge edge;

			edge.from = points [ p ];
			edge.to = points [ ( p + 1 ) % one.count ];

			if ( sun ) {

				float a = stock::dot ( edge.from, across );
				float b = stock::dot ( edge.to, across );
				int32_t begin = stock::floor_to_int32 ( ( stock::min ( a, b ) - light.soft - low ) * per );
				int32_t end = stock::floor_to_int32 ( ( stock::max ( a, b ) + light.soft - low ) * per );

				if ( end < 0 || begin >= BEAMS_BINS )
					continue;

				edge.bin = stock::max ( begin, 0 );
				edge.bins = stock::min ( end, BEAMS_BINS - 1 ) - edge.bin + 1;

			} else {

				beams_edge_bins ( light, reach, edge );

			}

			if ( edge.bins == 0 )
				continue;

			for ( int32_t b = 0; b < edge.bins; b++ )
				counts [ ( edge.bin + b ) % BEAMS_BINS ]++;

			drawer.edges.push ( edge );

		}

	}

	for ( int32_t b = 0; b < BEAMS_BINS; b++ ) {

		firsts [ b ] = BEAMS_HEAD_ROWS + total;
		head [ b * 2 ] = static_cast < float > ( firsts [ b ] );
		head [ b * 2 + 1 ] = static_cast < float > ( counts [ b ] );
		total += counts [ b ];

	}

	head [ ( BEAMS_HEAD_ROWS - 1 ) * 4 ] = low;
	head [ ( BEAMS_HEAD_ROWS - 1 ) * 4 + 1 ] = per;
	drawer.written.add ( head, BEAMS_HEAD_ROWS * 4 );
	drawer.written.resize ( at + ( BEAMS_HEAD_ROWS + total ) * 4 );

	for ( const beam_edge& edge : drawer.edges ) {

		const float row [ 4 ] = { edge.from.x, edge.from.y, edge.to.x, edge.to.y };

		for ( int32_t b = 0; b < edge.bins; b++ )
			stock::bytes_copy ( drawer.written.data ( ) + at + firsts [ ( edge.bin + b ) % BEAMS_BINS ]++ * 4, row, 16 );

	}

	return at / 4;

}

bool graphics::beams_add ( beam_drawer& drawer, const flat_light& light, gpu::texture surface, gpu::texture picture, stock::polygon_box shown ) {

	stock::vector2 aim = { light.direction [ 0 ], light.direction [ 1 ] };
	float wide = light.half [ 0 ] + light.radius;
	float high = light.half [ 1 ] + light.radius;
	float reach_x = light.radius + stock::abs ( aim.x ) * light.half [ 0 ] + stock::abs ( aim.y ) * light.half [ 1 ];
	float reach_y = light.radius + stock::abs ( aim.y ) * light.half [ 0 ] + stock::abs ( aim.x ) * light.half [ 1 ];
	int32_t code = shines_find ( drawer.codes, light.code );

	if ( !shines_pipeline ( drawer.codes, code ).value )
		code = SHINES_NONE;

	if ( light.picture || code != SHINES_NONE ) {

		reach_x = stock::abs ( aim.x ) * wide + stock::abs ( aim.y ) * high;
		reach_y = stock::abs ( aim.y ) * wide + stock::abs ( aim.x ) * high;

	}

	stock::polygon_box box = { light.center [ 0 ] - reach_x, light.center [ 1 ] - reach_y, light.center [ 0 ] + reach_x, light.center [ 1 ] + reach_y };

	bool sun = light.kind == flat_light_kind::SUN;

	if ( sun )
		box = shown;

	if ( !( sun ? light.radius >= 0.0f : light.radius > 0.0f ) || !stock::polygon_boxes_touch ( box, shown, 0.0f ) )
		return false;

	int32_t rows = light.shadows ? beams_rows ( drawer, light, shown ) : -1;
	float kind = static_cast < float > ( light.kind ) + ( light.picture ? BEAMS_PICTURED : 0.0f ) + ( code != SHINES_NONE ? BEAMS_CODED : 0.0f );
	beam_instance made = { {
		{ light.center [ 0 ], light.center [ 1 ], light.radius, kind },
		{ aim.x, aim.y, light.half [ 0 ], light.half [ 1 ] },
		{ light.color [ 0 ] * LIGHTING_HELD, light.color [ 1 ] * LIGHTING_HELD, light.color [ 2 ] * LIGHTING_HELD, light.height },
		{ light.inner, light.outer, light.soft, static_cast < float > ( rows ) },
		{ stock::max ( box.low_x, shown.low_x ), stock::max ( box.low_y, shown.low_y ), stock::min ( box.high_x, shown.high_x ), stock::min ( box.high_y, shown.high_y ) },
		{ light.own [ 0 ], light.own [ 1 ], light.own [ 2 ], light.own [ 3 ] },
		{ light.unit, light.across [ 0 ], light.across [ 1 ], light.time }
	} };

	if ( drawer.spans.empty ( ) || drawer.spans.back ( ).surface.value != surface.value || drawer.spans.back ( ).picture.value != picture.value || drawer.spans.back ( ).code != code )
		drawer.spans.push ( beam_span { surface, picture, code, drawer.placed.count ( ), 0 } );

	drawer.spans.back ( ).count++;
	drawer.placed.push ( made );

	return true;

}

gpu::bind_set graphics::beams_set ( beam_drawer& drawer, gpu::texture surface, gpu::texture picture ) {

	for ( const beam_set& one : drawer.sets )
		if ( one.surface == surface.value && one.picture == picture.value )
			return one.set;

	if ( drawer.sets.count ( ) >= BEAMS_SETS_MOST ) {

		gpu::bind_set_destroy ( drawer.on, drawer.sets [ 0 ].set );
		drawer.sets.remove ( 0 );

	}

	gpu::bind_item items [ BEAMS_BINDINGS ];
	beam_set made;

	for ( int32_t i = 0; i < BEAMS_BINDINGS; i++ )
		items [ i ].slot = drawer.slots [ i ];

	items [ 0 ].picture = gpu::texture_view ( drawer.on, surface );
	items [ 1 ].picture = gpu::texture_view ( drawer.on, picture );
	items [ 2 ].filter = drawer.filter;
	items [ 3 ].data = drawer.rows.buffer;
	items [ 3 ].size = drawer.rows.capacity;
	made.surface = surface.value;
	made.picture = picture.value;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, BEAMS_BINDINGS );

	if ( made.set.value )
		drawer.sets.push ( made );

	return made.set;

}

void graphics::beams_forget ( beam_drawer& drawer, gpu::texture surface ) {

	for ( int32_t i = drawer.sets.count ( ) - 1; i >= 0; i-- ) {

		if ( drawer.sets [ i ].surface != surface.value )
			continue;

		gpu::bind_set_destroy ( drawer.on, drawer.sets [ i ].set );
		drawer.sets.remove ( i );

	}

}

bool graphics::beams_prepare ( beam_drawer& drawer ) {

	if ( drawer.placed.empty ( ) )
		return true;

	if ( drawer.written.empty ( ) )
		drawer.written.fill ( 4, 0.0f );

	int64_t bytes = static_cast < int64_t > ( drawer.placed.count ( ) ) * BEAMS_INSTANCE_BYTES;
	int64_t rows_bytes = static_cast < int64_t > ( drawer.written.count ( ) ) * 4;
	int64_t rows_at = 0;
	uint8_t* rows = instances_take ( drawer.on, drawer.rows, rows_bytes, rows_at );
	uint8_t* into = instances_take ( drawer.on, drawer.instances, bytes, drawer.offset );

	if ( !rows || !into )
		return false;

	for ( beam_instance& one : drawer.placed )
		if ( one.rows [ 3 ] [ 3 ] >= 0.0f )
			one.rows [ 3 ] [ 3 ] += static_cast < float > ( rows_at / 16 );

	stock::bytes_copy ( rows, drawer.written.data ( ), rows_bytes );
	stock::bytes_copy ( into, drawer.placed.data ( ), bytes );

	if ( drawer.rows_bound == drawer.rows.buffer.value )
		return true;

	for ( const beam_set& one : drawer.sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	drawer.sets.clear ( );
	drawer.rows_bound = drawer.rows.buffer.value;

	return true;

}

bool graphics::beams_draw ( beam_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count ) {

	bool fine = true;
	int32_t set_code = SHINES_NONE - 1;

	for ( int32_t s = first; fine && s < first + count; s++ ) {

		const beam_span& span = drawer.spans [ s ];
		gpu::bind_set set = beams_set ( drawer, span.surface, span.picture );

		if ( span.code != set_code ) {

			gpu::pipeline own = shines_pipeline ( drawer.codes, span.code );

			fine = gpu::pipeline_set ( list, own.value ? own : drawer.pipeline ) && gpu::draw_data ( list, camera, 64 ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, drawer.offset );
			set_code = span.code;

		}

		fine = fine && set.value && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 4, span.count, 0, span.first );

	}

	return fine;

}