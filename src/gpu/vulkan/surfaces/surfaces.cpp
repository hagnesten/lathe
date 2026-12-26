#include "gpu/vulkan/surfaces/surfaces.h"
#include "gpu/vulkan/submit/submit.h"
#include "gpu/vulkan/objects/objects.h"
#include "os/process/machine/machine.h"
#include "os/window/window/window.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool gpu::vulkan_surfaces_copied ( ) {

	return os::system_now ( ) != os::system_kind::WINDOWS;

}

bool gpu::vulkan_copies_build ( vulkan_device_state& state, vulkan_surface_object& surface, surface_images& images, stock::text& reason ) {

	os::window* shown = os::window_from_handle ( surface.desc.window );

	images = surface_images ( );
	state.opened->calls.device_wait ( state.opened->calls.device );
	vulkan_chain_release ( state, surface, false );

	if ( !shown ) {

		reason = stock::text ( "the window is not open" );

		return false;

	}

	if ( shown->minimized || shown->width <= 0 || shown->height <= 0 )
		return true;

	texture_desc wanted;
	buffer_desc copy;

	wanted.pixels = format::BGRA8_UNORM;
	wanted.width = shown->width;
	wanted.height = shown->height;
	wanted.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
	copy.size = static_cast < int64_t > ( shown->width ) * shown->height * 4;
	copy.uses = GPU_BUFFER_COPY_TARGET;
	copy.memory = memory_kind::READBACK;
	surface.readback = static_cast < vulkan_buffer_object* > ( vulkan_buffer_make ( &state, copy, "surface copy", surface.readback_bytes ) );

	bool made = surface.readback && surface.readback_bytes;

	for ( int32_t i = 0; made && i < VULKAN_COPIED_IMAGES; i++ ) {

		surface.images [ i ] = static_cast < vulkan_texture_object* > ( vulkan_texture_make ( &state, wanted, "surface image" ) );
		images.objects [ i ] = surface.images [ i ];
		made = surface.images [ i ] != nullptr;

	}

	if ( !made ) {

		for ( int32_t i = 0; i < VULKAN_COPIED_IMAGES; i++ )
			vulkan_texture_drop ( &state, surface.images [ i ] );

		vulkan_chain_release ( state, surface, false );
		images = surface_images ( );
		reason = stock::text ( "the pictures for the window could not be made" );

		return false;

	}

	surface.count = VULKAN_COPIED_IMAGES;
	surface.format = VULKAN_FORMAT_B8G8R8A8_UNORM;
	surface.color_space = VULKAN_COLOR_SPACE_SRGB;
	surface.width = static_cast < uint32_t > ( shown->width );
	surface.height = static_cast < uint32_t > ( shown->height );
	surface.mode = VULKAN_PRESENT_FIFO;
	surface.turn = 0;
	images.count = VULKAN_COPIED_IMAGES;
	images.width = shown->width;
	images.height = shown->height;
	images.pixels = format::BGRA8_UNORM;
	images.mode = present_mode::SYNC;
	images.range = color_range::STANDARD;

	return true;

}

void* gpu::vulkan_copies_make ( vulkan_device_state& state, const surface_desc& desc, surface_images& images, stock::text& reason ) {

	if ( !os::window_from_handle ( desc.window ) ) {

		reason = stock::text ( "the window is not one of this program's open windows" );

		return nullptr;

	}

	if ( !vulkan_format_usable ( &state, format::BGRA8_UNORM, GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE ) ) {

		reason = stock::text ( "this device cannot draw the BGRA pictures a window shows" );

		return nullptr;

	}

	vulkan_surface_object* made = stock::construct < vulkan_surface_object > ( stock::allocate ( sizeof ( vulkan_surface_object ), stock::memory_tag::GPU ) );

	made->desc = desc;
	made->desc.name = nullptr;
	made->copied = true;

	if ( !vulkan_copies_build ( state, *made, images, reason ) ) {

		vulkan_surface_drop ( &state, made );

		return nullptr;

	}

	return made;

}

void gpu::vulkan_copy_out ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_surface_object& surface, vulkan_texture_object& image ) {

	vulkan_buffer_image_copy copy;

	copy.row_length = surface.width;
	copy.image_height = surface.height;
	copy.image.aspects = VULKAN_ASPECT_COLOR;
	copy.image.layers = 1;
	copy.image_extent.width = surface.width;
	copy.image_extent.height = surface.height;
	copy.image_extent.depth = 1;
	vulkan_texture_use ( state, list, image, VULKAN_LAYOUT_TRANSFER_SOURCE, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_READ );
	state.opened->calls.command_copy_image_to_buffer ( list, image.image, VULKAN_LAYOUT_TRANSFER_SOURCE, surface.readback->handle, 1, &copy );

}

void gpu::vulkan_copies_show ( vulkan_device_state& state, vulkan_surface_object& surface ) {

	os::window* shown = os::window_from_handle ( surface.desc.window );

	if ( !shown || !surface.readback_bytes )
		return;

	vulkan_buffer_invalidate ( &state, surface.readback, 0, static_cast < int64_t > ( surface.width ) * surface.height * 4 );
	os::window_present ( shown, reinterpret_cast < const uint32_t* > ( surface.readback_bytes ), static_cast < int32_t > ( surface.width ), static_cast < int32_t > ( surface.height ) );

}

bool gpu::vulkan_chain_build ( vulkan_device_state& state, vulkan_surface_object& surface, surface_images& images, stock::text& reason ) {

	vulkan_calls& calls = state.opened->calls;
	vulkan_surface_capabilities abilities;

	images = surface_images ( );

	if ( calls.surface_capabilities ( calls.physical, surface.surface, &abilities ) != VULKAN_SUCCESS ) {

		reason = stock::text ( "the surface's capabilities could not be read" );

		return false;

	}

	if ( abilities.extent_now.width == 0 || abilities.extent_now.height == 0 ) {

		vulkan_chain_release ( state, surface, false );

		return true;

	}

	vulkan_surface_format formats [ 64 ];
	uint32_t format_count = 64;
	uint32_t modes [ 16 ] = { };
	uint32_t mode_count = 16;

	calls.surface_formats ( calls.physical, surface.surface, &format_count, formats );
	calls.surface_present_modes ( calls.physical, surface.surface, &mode_count, modes );

	if ( format_count == 0 ) {

		reason = stock::text ( "the surface offers no formats" );

		return false;

	}

	surface_offer offers [ 64 ];
	color_range range = color_range::STANDARD;
	bool colored = state.opened->instance_has.color_spaces;

	for ( uint32_t i = 0; i < format_count; i++ ) {

		offers [ i ] = vulkan_surface_offer ( formats [ i ] );

		if ( !colored && offers [ i ].space != color_space::SRGB )
			offers [ i ].space = color_space::OTHER;

	}

	int32_t pick = surface_pick ( offers, static_cast < int32_t > ( format_count ), surface.desc.range, range );

	if ( pick < 0 ) {

		reason = stock::text ( "the surface offers no 8-bit sRGB, HDR10 or scRGB format" );

		return false;

	}

	format chosen = offers [ pick ].pixels;
	uint32_t mode = VULKAN_PRESENT_FIFO;
	present_mode got = present_mode::SYNC;

	if ( surface.desc.mode == present_mode::MAILBOX && vulkan_mode_offered ( modes, mode_count, VULKAN_PRESENT_MAILBOX ) ) {

		mode = VULKAN_PRESENT_MAILBOX;
		got = present_mode::MAILBOX;

	} else if ( surface.desc.mode == present_mode::IMMEDIATE && vulkan_mode_offered ( modes, mode_count, VULKAN_PRESENT_IMMEDIATE ) ) {

		mode = VULKAN_PRESENT_IMMEDIATE;
		got = present_mode::IMMEDIATE;

	} else if ( surface.desc.mode == present_mode::IMMEDIATE && vulkan_mode_offered ( modes, mode_count, VULKAN_PRESENT_MAILBOX ) ) {

		mode = VULKAN_PRESENT_MAILBOX;
		got = present_mode::MAILBOX;

	} else if ( surface.desc.mode == present_mode::ADAPTIVE && vulkan_mode_offered ( modes, mode_count, VULKAN_PRESENT_FIFO_RELAXED ) ) {

		mode = VULKAN_PRESENT_FIFO_RELAXED;
		got = present_mode::ADAPTIVE;

	}

	uint32_t count = stock::max ( abilities.image_count_least, static_cast < uint32_t > ( surface.desc.images ) );

	if ( abilities.image_count_most > 0 )
		count = stock::min ( count, abilities.image_count_most );

	count = stock::min ( count, static_cast < uint32_t > ( GPU_SURFACE_IMAGES_MOST ) );

	vulkan_swapchain_create_info info;
	vulkan_swapchain made = nullptr;

	info.surface = surface.surface;
	info.image_count_least = count;
	info.format = formats [ pick ].format;
	info.color_space = formats [ pick ].color_space;
	info.extent = abilities.extent_now;
	info.usage = VULKAN_IMAGE_USAGE_COLOR_TARGET | ( abilities.usage & ( VULKAN_IMAGE_USAGE_TRANSFER_SOURCE | VULKAN_IMAGE_USAGE_TRANSFER_TARGET ) );
	info.transform = abilities.transform_now;
	info.composite_alpha = ( abilities.composite_alpha & VULKAN_COMPOSITE_OPAQUE ) != 0 ? VULKAN_COMPOSITE_OPAQUE : VULKAN_COMPOSITE_INHERIT;
	info.present_mode = mode;
	info.clipped = 1;
	info.old = surface.chain;
	calls.device_wait ( calls.device );

	int32_t result = calls.create_swapchain ( calls.device, &info, nullptr, &made );

	vulkan_chain_release ( state, surface, false );

	if ( result != VULKAN_SUCCESS ) {

		stock::writer line;

		line.add ( "the swap chain could not be made: " ).add ( vulkan_result_name ( result ) );
		reason = line.take ( );

		return false;

	}

	vulkan_image found [ GPU_SURFACE_IMAGES_MOST ] = { };
	uint32_t found_count = GPU_SURFACE_IMAGES_MOST;

	calls.swapchain_images ( calls.device, made, &found_count, found );
	surface.chain = made;
	surface.count = static_cast < int32_t > ( found_count );
	surface.format = info.format;
	surface.color_space = info.color_space;
	surface.width = info.extent.width;
	surface.height = info.extent.height;
	surface.mode = mode;

	for ( uint32_t i = 0; i < found_count; i++ ) {

		vulkan_texture_object* image = stock::construct < vulkan_texture_object > ( stock::allocate ( sizeof ( vulkan_texture_object ), stock::memory_tag::GPU ) );
		vulkan_semaphore_create_info semaphore;

		image->image = found [ i ];
		image->format = info.format;
		image->aspects = VULKAN_ASPECT_COLOR;
		image->owned = false;
		surface.images [ i ] = image;
		calls.create_semaphore ( calls.device, &semaphore, nullptr, &surface.acquired [ i ] );
		calls.create_semaphore ( calls.device, &semaphore, nullptr, &surface.presented [ i ] );
		images.objects [ i ] = image;

	}

	images.count = surface.count;
	images.width = static_cast < int32_t > ( surface.width );
	images.height = static_cast < int32_t > ( surface.height );
	images.pixels = chosen;
	images.mode = got;
	images.range = range;
	surface.turn = 0;
	vulkan_metadata_apply ( state, surface );

	return true;

}

gpu::surface_offer gpu::vulkan_surface_offer ( const vulkan_surface_format& given ) {

	surface_offer made;

	made.pixels = format::UNDEFINED;

	for ( int32_t i = 1; i < static_cast < int32_t > ( format::COUNT ); i++ )
		if ( vulkan_formats [ i ] == given.format )
			made.pixels = static_cast < format > ( i );

	made.space = given.color_space == VULKAN_COLOR_SPACE_SRGB ? color_space::SRGB : given.color_space == VULKAN_COLOR_SPACE_HDR10_ST2084 ? color_space::HDR10 : given.color_space == VULKAN_COLOR_SPACE_EXTENDED_SRGB_LINEAR ? color_space::EXTENDED_LINEAR : color_space::OTHER;

	return made;

}

bool gpu::vulkan_mode_offered ( const uint32_t* modes, uint32_t count, uint32_t mode ) {

	for ( uint32_t i = 0; i < count; i++ )
		if ( modes [ i ] == mode )
			return true;

	return false;

}

bool gpu::vulkan_surface_metadata ( void* native, void* object, const hdr_metadata& given ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_surface_object& surface = *static_cast < vulkan_surface_object* > ( object );

	surface.metadata = given;
	surface.metadata_kept = true;

	return vulkan_metadata_apply ( state, surface );

}

bool gpu::vulkan_metadata_apply ( vulkan_device_state& state, vulkan_surface_object& surface ) {

	vulkan_calls& calls = state.opened->calls;

	if ( !surface.metadata_kept || !surface.chain || surface.copied || !state.opened->hdr_metadata || !calls.set_hdr_metadata || surface.color_space == VULKAN_COLOR_SPACE_SRGB )
		return false;

	vulkan_hdr_metadata made;

	made.red.x = surface.metadata.red [ 0 ];
	made.red.y = surface.metadata.red [ 1 ];
	made.green.x = surface.metadata.green [ 0 ];
	made.green.y = surface.metadata.green [ 1 ];
	made.blue.x = surface.metadata.blue [ 0 ];
	made.blue.y = surface.metadata.blue [ 1 ];
	made.white.x = surface.metadata.white [ 0 ];
	made.white.y = surface.metadata.white [ 1 ];
	made.luminance_most = surface.metadata.luminance_most;
	made.luminance_least = surface.metadata.luminance_least;
	made.content_light_most = surface.metadata.content_light_most;
	made.frame_light_most = surface.metadata.frame_light_most;
	calls.set_hdr_metadata ( calls.device, 1, &surface.chain, &made );

	return true;

}

void gpu::vulkan_chain_release ( vulkan_device_state& state, vulkan_surface_object& surface, bool everything ) {

	vulkan_calls& calls = state.opened->calls;

	for ( int32_t i = 0; i < GPU_SURFACE_IMAGES_MOST; i++ ) {

		if ( surface.acquired [ i ] )
			calls.destroy_semaphore ( calls.device, surface.acquired [ i ], nullptr );

		if ( surface.presented [ i ] )
			calls.destroy_semaphore ( calls.device, surface.presented [ i ], nullptr );

		surface.acquired [ i ] = nullptr;
		surface.presented [ i ] = nullptr;
		surface.images [ i ] = nullptr;

	}

	if ( surface.chain )
		calls.destroy_swapchain ( calls.device, surface.chain, nullptr );

	if ( surface.readback )
		vulkan_buffer_drop ( &state, surface.readback );

	surface.chain = nullptr;
	surface.readback = nullptr;
	surface.readback_bytes = nullptr;
	surface.count = 0;

}

void* gpu::vulkan_surface_make ( void* native, const surface_desc& desc, surface_images& images, stock::text& reason ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;

	if ( vulkan_surfaces_copied ( ) )
		return vulkan_copies_make ( state, desc, images, reason );

	if ( !state.opened->swapchain || !calls.create_win32_surface || !calls.create_swapchain ) {

		reason = stock::text ( "this device cannot show pictures in windows" );

		return nullptr;

	}

	vulkan_win32_surface_create_info info;
	vulkan_surface handle = nullptr;
	uint32_t supported = 0;

	info.module = desc.module;
	info.window = desc.window;

	if ( calls.create_win32_surface ( calls.instance, &info, nullptr, &handle ) != VULKAN_SUCCESS ) {

		reason = stock::text ( "the window surface could not be made" );

		return nullptr;

	}

	calls.surface_support ( calls.physical, state.opened->family, handle, &supported );

	if ( !supported ) {

		calls.destroy_surface ( calls.instance, handle, nullptr );
		reason = stock::text ( "the device's queue cannot present to this window" );

		return nullptr;

	}

	vulkan_surface_object* made = stock::construct < vulkan_surface_object > ( stock::allocate ( sizeof ( vulkan_surface_object ), stock::memory_tag::GPU ) );

	made->surface = handle;
	made->desc = desc;
	made->desc.name = nullptr;

	if ( !vulkan_chain_build ( state, *made, images, reason ) ) {

		vulkan_surface_drop ( native, made );

		return nullptr;

	}

	return made;

}

void gpu::vulkan_surface_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_surface_object* dropped = static_cast < vulkan_surface_object* > ( object );

	if ( !dropped )
		return;

	state.opened->calls.device_wait ( state.opened->calls.device );
	vulkan_chain_release ( state, *dropped, true );

	if ( dropped->surface )
		state.opened->calls.destroy_surface ( state.opened->calls.instance, dropped->surface, nullptr );

	stock::destruct ( dropped );
	stock::release ( dropped );

}

int32_t gpu::vulkan_surface_acquire ( void* native, void* object, surface_images& images, bool& remade ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_surface_object& surface = *static_cast < vulkan_surface_object* > ( object );
	vulkan_surface_capabilities abilities;
	stock::text reason;

	remade = false;

	if ( surface.copied ) {

		os::window* shown = os::window_from_handle ( surface.desc.window );

		if ( !shown || shown->minimized || shown->width <= 0 || shown->height <= 0 )
			return -1;

		if ( surface.count == 0 || static_cast < uint32_t > ( shown->width ) != surface.width || static_cast < uint32_t > ( shown->height ) != surface.height ) {

			if ( !vulkan_copies_build ( state, surface, images, reason ) || surface.count == 0 )
				return -1;

			remade = true;

		}

		int32_t index = surface.turn;

		surface.turn = ( surface.turn + 1 ) % surface.count;

		return index;

	}

	calls.surface_capabilities ( calls.physical, surface.surface, &abilities );

	if ( abilities.extent_now.width == 0 || abilities.extent_now.height == 0 )
		return -1;

	if ( !surface.chain || abilities.extent_now.width != surface.width || abilities.extent_now.height != surface.height ) {

		if ( !vulkan_chain_build ( state, surface, images, reason ) || !surface.chain )
			return -1;

		remade = true;

	}

	for ( int32_t attempt = 0; attempt < 2; attempt++ ) {

		uint32_t index = 0;
		vulkan_semaphore signal = surface.acquired [ surface.turn ];
		int32_t result = vulkan_heed ( state, calls.acquire_image ( calls.device, surface.chain, ~0ull, signal, nullptr, &index ) );

		if ( result == VULKAN_SUCCESS || result == VULKAN_SUBOPTIMAL ) {

			vulkan_semaphore_submit_info wait;
			vulkan_semaphore_submit_info done;
			vulkan_submit_info submit;

			surface.turn = ( surface.turn + 1 ) % surface.count;
			wait.semaphore = signal;
			wait.stages = VULKAN_STAGE_ALL_COMMANDS;
			done.semaphore = state.timeline;
			done.value = ++state.submitted;
			done.stages = VULKAN_STAGE_ALL_COMMANDS;
			submit.wait_count = 1;
			submit.waits = &wait;
			submit.signal_count = 1;
			submit.signals = &done;
			vulkan_heed ( state, calls.queue_submit ( state.opened->queue, 1, &submit, nullptr ) );
			state.gate = done.value;

			return static_cast < int32_t > ( index );

		}

		if ( result != VULKAN_ERROR_OUT_OF_DATE || !vulkan_chain_build ( state, surface, images, reason ) || !surface.chain )
			return -1;

		remade = true;

	}

	return -1;

}

void gpu::vulkan_surfaces_present ( void* native, void* const* objects, const int32_t* indices, int32_t count ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_command_buffer list = static_cast < vulkan_command_buffer > ( vulkan_commands_begin ( native, state.current_slot ) );

	if ( !list )
		return;

	vulkan_semaphore_submit_info signals [ 17 ];
	vulkan_semaphore waits [ 16 ];
	vulkan_swapchain chains [ 16 ];
	uint32_t images [ 16 ] = { };
	int32_t chained = 0;
	bool copied = false;

	for ( int32_t i = 0; i < count; i++ ) {

		vulkan_surface_object& surface = *static_cast < vulkan_surface_object* > ( objects [ i ] );
		vulkan_texture_object& image = *surface.images [ indices [ i ] ];

		if ( surface.copied ) {

			vulkan_copy_out ( state, list, surface, image );
			copied = true;

			continue;

		}

		vulkan_texture_use ( state, list, image, VULKAN_LAYOUT_PRESENT, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_NONE );
		image.stages = VULKAN_STAGE_NONE;
		image.access = VULKAN_ACCESS_NONE;
		signals [ chained ].semaphore = surface.presented [ indices [ i ] ];
		signals [ chained ].stages = VULKAN_STAGE_ALL_COMMANDS;
		waits [ chained ] = surface.presented [ indices [ i ] ];
		chains [ chained ] = surface.chain;
		images [ chained ] = static_cast < uint32_t > ( indices [ i ] );
		chained++;

	}

	if ( copied )
		vulkan_memory_fence ( state, list, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE, VULKAN_STAGE_HOST, VULKAN_ACCESS_HOST_READ );

	calls.end_command_buffer ( list );

	vulkan_command_buffer_submit_info command;
	vulkan_semaphore_submit_info gate;
	vulkan_submit_info submit;

	command.commands = list;
	signals [ chained ].semaphore = state.timeline;
	signals [ chained ].value = ++state.submitted;
	signals [ chained ].stages = VULKAN_STAGE_ALL_COMMANDS;
	gate.semaphore = state.timeline;
	gate.value = state.gate;
	gate.stages = VULKAN_STAGE_ALL_COMMANDS;
	submit.wait_count = state.gate > 0 ? 1u : 0u;
	submit.waits = &gate;
	submit.command_count = 1;
	submit.commands = &command;
	submit.signal_count = static_cast < uint32_t > ( chained + 1 );
	submit.signals = signals;
	vulkan_heed ( state, calls.queue_submit ( state.opened->queue, 1, &submit, nullptr ) );

	if ( chained > 0 ) {

		vulkan_present_info present;

		present.wait_count = static_cast < uint32_t > ( chained );
		present.waits = waits;
		present.swapchain_count = static_cast < uint32_t > ( chained );
		present.swapchains = chains;
		present.image_indices = images;
		vulkan_heed ( state, calls.queue_present ( state.opened->queue, &present ) );

	}

	if ( copied )
		vulkan_wait_for ( native, signals [ chained ].value, -1 );

	for ( int32_t i = 0; i < count; i++ ) {

		vulkan_surface_object& surface = *static_cast < vulkan_surface_object* > ( objects [ i ] );

		if ( surface.copied )
			vulkan_copies_show ( state, surface );
		else
			surface.images [ indices [ i ] ]->layout = VULKAN_LAYOUT_UNDEFINED;

	}

}