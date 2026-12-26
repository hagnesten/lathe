#include "gpu/vulkan/drawing/drawing.h"
#include "gpu/vulkan/submit/submit.h"

void gpu::vulkan_attachment_fill ( const target_native& target, bool depth, vulkan_rendering_attachment_info& into ) {

	const uint32_t loads [ 3 ] = { VULKAN_LOAD_LOAD, VULKAN_LOAD_CLEAR, VULKAN_LOAD_DISCARD };
	format_number number = format_about ( target.texture->pixels ).number;

	into.view = static_cast < vulkan_view_object* > ( target.view_object )->handle;
	into.layout = depth ? VULKAN_LAYOUT_DEPTH_TARGET : VULKAN_LAYOUT_COLOR_TARGET;
	into.load = loads [ static_cast < int32_t > ( target.load ) ];
	into.store = target.store == store_choice::STORE ? VULKAN_STORE_STORE : VULKAN_STORE_DISCARD;

	if ( depth ) {

		into.clear.depth_stencil.depth = target.clear.depth;
		into.clear.depth_stencil.stencil = target.clear.stencil;

	} else {

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( number == format_number::UINT )
				into.clear.color.natural [ i ] = target.clear.natural [ i ];
			else if ( number == format_number::SINT )
				into.clear.color.whole [ i ] = target.clear.whole [ i ];
			else
				into.clear.color.real [ i ] = target.clear.real [ i ];

		}

	}

	if ( target.resolve_view ) {

		into.resolve_mode = depth || format_is_integer ( target.texture->pixels ) ? VULKAN_RESOLVE_SAMPLE_ZERO : VULKAN_RESOLVE_AVERAGE;
		into.resolve_view = static_cast < vulkan_view_object* > ( target.resolve_view )->handle;
		into.resolve_layout = into.layout;

	}

}

void gpu::vulkan_pass_begin ( void* native, void* list, const pass_native& pass ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );
	vulkan_rendering_attachment_info colors [ 8 ];
	vulkan_rendering_attachment_info depth;
	vulkan_rendering_info info;

	for ( int32_t i = 0; i < pass.color_count; i++ ) {

		vulkan_texture_object& texture = *static_cast < vulkan_texture_object* > ( pass.colors [ i ].texture_object );

		if ( vulkan_level_alone ( texture, *pass.colors [ i ].view ) ) {

			vulkan_texture_settle ( state, commands, texture );
			vulkan_level_turn ( state, commands, texture, *pass.colors [ i ].view, true );

		} else {

			vulkan_texture_use ( state, commands, texture, VULKAN_LAYOUT_COLOR_TARGET, VULKAN_STAGE_COLOR_OUTPUT, VULKAN_ACCESS_COLOR_READ | VULKAN_ACCESS_COLOR_WRITE );

		}

		if ( pass.colors [ i ].resolve_texture )
			vulkan_texture_use ( state, commands, *static_cast < vulkan_texture_object* > ( pass.colors [ i ].resolve_texture ), VULKAN_LAYOUT_COLOR_TARGET, VULKAN_STAGE_COLOR_OUTPUT, VULKAN_ACCESS_COLOR_READ | VULKAN_ACCESS_COLOR_WRITE );

		vulkan_attachment_fill ( pass.colors [ i ], false, colors [ i ] );

	}

	if ( pass.has_depth ) {

		vulkan_texture_use ( state, commands, *static_cast < vulkan_texture_object* > ( pass.depth.texture_object ), VULKAN_LAYOUT_DEPTH_TARGET, VULKAN_STAGE_EARLY_TESTS | VULKAN_STAGE_LATE_TESTS, VULKAN_ACCESS_DEPTH_READ | VULKAN_ACCESS_DEPTH_WRITE );
		vulkan_attachment_fill ( pass.depth, true, depth );

	}

	vulkan_textures_settle ( state, commands );
	info.area.offset.x = pass.left;
	info.area.offset.y = pass.top;
	info.area.extent.width = static_cast < uint32_t > ( pass.width );
	info.area.extent.height = static_cast < uint32_t > ( pass.height );
	info.color_count = static_cast < uint32_t > ( pass.color_count );
	info.colors = colors;
	info.depth = pass.has_depth ? &depth : nullptr;
	info.stencil = pass.has_depth && format_about ( pass.depth.texture->pixels ).stencil ? &depth : nullptr;
	state.opened->calls.command_begin_rendering ( commands, &info );
	state.pass = pass;
	vulkan_viewport_set ( native, list, static_cast < float > ( pass.left ), static_cast < float > ( pass.top ), static_cast < float > ( pass.width ), static_cast < float > ( pass.height ), 0.0f, 1.0f );
	vulkan_scissor_set ( native, list, pass.left, pass.top, pass.width, pass.height );

}

void gpu::vulkan_pass_end ( void* native, void* list ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );

	state.opened->calls.command_end_rendering ( commands );

	for ( int32_t i = 0; i < state.pass.color_count; i++ ) {

		vulkan_texture_object& texture = *static_cast < vulkan_texture_object* > ( state.pass.colors [ i ].texture_object );

		if ( vulkan_level_alone ( texture, *state.pass.colors [ i ].view ) )
			vulkan_level_turn ( state, commands, texture, *state.pass.colors [ i ].view, false );
		else
			vulkan_texture_settle ( state, commands, texture );

		if ( state.pass.colors [ i ].resolve_texture )
			vulkan_texture_settle ( state, commands, *static_cast < vulkan_texture_object* > ( state.pass.colors [ i ].resolve_texture ) );

	}

	if ( state.pass.has_depth )
		vulkan_texture_settle ( state, commands, *static_cast < vulkan_texture_object* > ( state.pass.depth.texture_object ) );

	state.pass = pass_native ( );

}

void gpu::vulkan_pipeline_set ( void* native, void* list, void* pipeline_object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_pipeline_object& chosen = *static_cast < vulkan_pipeline_object* > ( pipeline_object );

	state.opened->calls.command_bind_pipeline ( static_cast < vulkan_command_buffer > ( list ), chosen.point, chosen.pipeline );

}

void gpu::vulkan_set_use ( void* native, void* list, void* pipeline_object, int32_t index, void* set_object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_pipeline_object& chosen = *static_cast < vulkan_pipeline_object* > ( pipeline_object );
	vulkan_set_object& set = *static_cast < vulkan_set_object* > ( set_object );

	if ( chosen.point == VULKAN_BIND_POINT_COMPUTE )
		vulkan_set_turn ( state, static_cast < vulkan_command_buffer > ( list ), set );

	state.opened->calls.command_bind_sets ( static_cast < vulkan_command_buffer > ( list ), chosen.point, chosen.layout, static_cast < uint32_t > ( index ), 1, &set.set, 0, nullptr );

}

void gpu::vulkan_draw_data ( void* native, void* list, void* pipeline_object, const void* data, int32_t size ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_pipeline_object& chosen = *static_cast < vulkan_pipeline_object* > ( pipeline_object );

	state.opened->calls.command_push_constants ( static_cast < vulkan_command_buffer > ( list ), chosen.layout, chosen.push_stages, 0, static_cast < uint32_t > ( size ), data );

}

void gpu::vulkan_vertices_set ( void* native, void* list, int32_t stream, void* buffer_object, int64_t offset ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	uint64_t at = static_cast < uint64_t > ( offset );

	state.opened->calls.command_bind_vertex_buffers ( static_cast < vulkan_command_buffer > ( list ), static_cast < uint32_t > ( stream ), 1, &static_cast < vulkan_buffer_object* > ( buffer_object )->handle, &at );

}

void gpu::vulkan_indices_set ( void* native, void* list, void* buffer_object, int64_t offset, bool wide ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	state.opened->calls.command_bind_index_buffer ( static_cast < vulkan_command_buffer > ( list ), static_cast < vulkan_buffer_object* > ( buffer_object )->handle, static_cast < uint64_t > ( offset ), wide ? VULKAN_INDEX_UINT32 : VULKAN_INDEX_UINT16 );

}

void gpu::vulkan_viewport_set ( void* native, void* list, float x, float y, float width, float height, float near, float far ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_viewport view;

	view.x = x;
	view.y = y + height;
	view.width = width;
	view.height = -height;
	view.depth_least = near;
	view.depth_most = far;
	state.opened->calls.command_set_viewport ( static_cast < vulkan_command_buffer > ( list ), 0, 1, &view );

}

void gpu::vulkan_scissor_set ( void* native, void* list, int32_t x, int32_t y, int32_t width, int32_t height ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_rect_2d area;

	area.offset.x = x;
	area.offset.y = y;
	area.extent.width = static_cast < uint32_t > ( width );
	area.extent.height = static_cast < uint32_t > ( height );
	state.opened->calls.command_set_scissor ( static_cast < vulkan_command_buffer > ( list ), 0, 1, &area );

}

void gpu::vulkan_draw ( void* native, void* list, int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	state.opened->calls.command_draw ( static_cast < vulkan_command_buffer > ( list ), static_cast < uint32_t > ( vertices ), static_cast < uint32_t > ( instances ), static_cast < uint32_t > ( first_vertex ), static_cast < uint32_t > ( first_instance ) );

}

void gpu::vulkan_draw_indexed ( void* native, void* list, int32_t indices, int32_t instances, int32_t first_index, int32_t vertex_offset, int32_t first_instance ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	state.opened->calls.command_draw_indexed ( static_cast < vulkan_command_buffer > ( list ), static_cast < uint32_t > ( indices ), static_cast < uint32_t > ( instances ), static_cast < uint32_t > ( first_index ), vertex_offset, static_cast < uint32_t > ( first_instance ) );

}

void gpu::vulkan_draw_indirect ( void* native, void* list, void* buffer_object, int64_t offset, int32_t count, int32_t stride, bool indexed ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );
	vulkan_buffer handle = static_cast < vulkan_buffer_object* > ( buffer_object )->handle;

	if ( indexed )
		state.opened->calls.command_draw_indexed_indirect ( commands, handle, static_cast < uint64_t > ( offset ), static_cast < uint32_t > ( count ), static_cast < uint32_t > ( stride ) );
	else
		state.opened->calls.command_draw_indirect ( commands, handle, static_cast < uint64_t > ( offset ), static_cast < uint32_t > ( count ), static_cast < uint32_t > ( stride ) );

}

void gpu::vulkan_dispatch ( void* native, void* list, int32_t x, int32_t y, int32_t z ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );

	vulkan_memory_fence ( state, commands, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_COMPUTE_SHADER, VULKAN_ACCESS_SHADER_READ | VULKAN_ACCESS_SHADER_WRITE );
	state.opened->calls.command_dispatch ( commands, static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), static_cast < uint32_t > ( z ) );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_COMPUTE_SHADER, VULKAN_ACCESS_SHADER_WRITE, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_READ | VULKAN_ACCESS_MEMORY_WRITE );

}

void gpu::vulkan_dispatch_indirect ( void* native, void* list, void* buffer_object, int64_t offset ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );

	vulkan_memory_fence ( state, commands, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_COMPUTE_SHADER | VULKAN_STAGE_DRAW_INDIRECT, VULKAN_ACCESS_SHADER_READ | VULKAN_ACCESS_SHADER_WRITE | VULKAN_ACCESS_INDIRECT_READ );
	state.opened->calls.command_dispatch_indirect ( commands, static_cast < vulkan_buffer_object* > ( buffer_object )->handle, static_cast < uint64_t > ( offset ) );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_COMPUTE_SHADER, VULKAN_ACCESS_SHADER_WRITE, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_READ | VULKAN_ACCESS_MEMORY_WRITE );

}

void gpu::vulkan_label_begin ( void* native, void* list, const char* name ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_label label;

	if ( !state.opened->calls.command_label_begin )
		return;

	label.name = name;
	state.opened->calls.command_label_begin ( static_cast < vulkan_command_buffer > ( list ), &label );

}

void gpu::vulkan_label_end ( void* native, void* list ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	if ( state.opened->calls.command_label_end )
		state.opened->calls.command_label_end ( static_cast < vulkan_command_buffer > ( list ) );

}