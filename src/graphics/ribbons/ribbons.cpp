#include "graphics/ribbons/ribbons.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::ribbons_source =
	"\n"
	"vertex mesh_to_pixel ribbon_vertex ( mesh_point point, mesh_instance from ) {\n"
	"\tmesh_to_pixel out;\n"
	"\tout.world = point.position;\n"
	"\tout.normal = point.normal;\n"
	"\tout.position = mesh_camera.view_projection * float4 ( point.position, 1 );\n"
	"\tout.color = point.tangent * from.color;\n"
	"\tout.uv = point.uv;\n"
	"\tout.finish = from.surface;\n"
	"\tout.tangent = from.across;\n"
	"\tout.glow = from.glow;\n"
	"\tout.own = from.own;\n"
	"\tout.fill = from.fill;\n"
	"\tout.top = from.top;\n"
	"\tout.lit = from.lit.xy;\n"
	"\tout.tint = float4 ( 1, 1, 1, 1 );\n"
	"\tout.baked = float4 ( 0.0 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel mesh_shown ribbon_pixel ( mesh_to_pixel from ) {\n"
	"\tfloat4 made = sample ( mesh_picture, mesh_picture_filter, from.uv ) * from.color;\n"
	"\treturn mixing_shown ( float4 ( fog_over ( made.rgb, from.world, ( uint ( from.lit.x ) & 131072u ) != 0u ), made.a ), from.world - mesh_camera.eye.xyz );\n"
	"}\n";

bool graphics::ribbons_begin ( mesh_drawer& drawer ) {

	ribbon_drawer& ribbons = drawer.ribbons;
	shade::result vertex;
	shade::result pixel;
	stock::writer source;

	meshes_source ( source );
	source.add ( ribbons_source );

	if ( !shaders_compile ( source.get ( ), "ribbon_vertex", vertex, drawer.problem ) || !shaders_compile ( source.get ( ), "ribbon_pixel", pixel, drawer.problem ) )
		return false;

	ribbons.vertex = shaders_make ( drawer.on, vertex );
	ribbons.pixel = shaders_make ( drawer.on, pixel );

	if ( !ribbons.vertex.value || !ribbons.pixel.value ) {

		drawer.problem = stock::text ( "the shaders that draw trails could not be made" );

		return false;

	}

	ribbons.blended.desc = drawer.glass [ 1 ].desc;
	ribbons.added.desc = drawer.shine [ 1 ].desc;
	ribbons.mixed.desc = drawer.mixed [ 1 ].desc;

	sampled_pipeline* all [ 3 ] = { &ribbons.blended, &ribbons.added, &ribbons.mixed };

	for ( sampled_pipeline* one : all ) {

		one->desc.vertex = ribbons.vertex;
		one->desc.pixel = ribbons.pixel;
		one->desc.name = "trails";

	}

	return true;

}

bool graphics::ribbons_ready ( mesh_drawer& drawer ) {

	return drawer.ribbons.vertex.value || ribbons_begin ( drawer );

}

bool graphics::ribbons_take ( mesh_drawer& drawer ) {

	return sampling_take ( drawer.on, drawer.ribbons.blended, drawer.samples ).value && sampling_take ( drawer.on, drawer.ribbons.added, drawer.samples ).value && ( !drawer.mixes || sampling_take ( drawer.on, drawer.ribbons.mixed, drawer.samples ).value );

}

void graphics::ribbons_end ( mesh_drawer& drawer ) {

	sampling_drop ( drawer.on, drawer.ribbons.blended );
	sampling_drop ( drawer.on, drawer.ribbons.added );
	sampling_drop ( drawer.on, drawer.ribbons.mixed );
	gpu::shader_destroy ( drawer.on, drawer.ribbons.vertex );
	gpu::shader_destroy ( drawer.on, drawer.ribbons.pixel );
	drawer.ribbons = ribbon_drawer ( );

}

void graphics::ribbons_across ( stock::list < ribbon_point >& into, const ribbon_point ( &from ) [ 2 ], const ribbon_point ( &to ) [ 2 ] ) {

	const ribbon_point corners [ RIBBONS_CORNERS ] = { from [ 0 ], from [ 1 ], to [ 0 ], to [ 0 ], from [ 1 ], to [ 1 ] };

	into.add ( corners, RIBBONS_CORNERS );

}

bool graphics::ribbons_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const mesh_item& item ) {

	ribbon_drawer& ribbons = drawer.ribbons;
	gpu::bind_set look = meshes_item_set ( drawer, item, false );

	if ( !look.value || !ribbons.points )
		return true;

	if ( !ribbons_ready ( drawer ) )
		return false;

	int64_t offset = 0;
	int64_t bytes = static_cast < int64_t > ( item.ribbon_count ) * SOLIDS_POINT_BYTES;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, bytes + MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	mesh_instance made = meshes_instance ( item );
	sampled_pipeline& pipeline = item.blend == MESH_BLEND_ADD ? ribbons.added : drawer.mixing_open ? ribbons.mixed : ribbons.blended;

	stock::bytes_copy ( into, ribbons.points->data ( ) + item.ribbon_first, bytes );
	stock::bytes_copy ( into + bytes, &made, MESH_INSTANCE_BYTES );
	drawer.draws++;

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, pipeline, drawer.samples, drawer.way ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps ) && gpu::bind_set_use ( list, 2, look ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, offset ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset + bytes ) && gpu::draw ( list, item.ribbon_count );

}