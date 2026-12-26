#include "program/brightening/brightening.h"
#include "graphics/offscreen/offscreen.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/window/dialogs/dialogs.h"
#include "gpu/frames/frames.h"
#include "gpu/surfaces/surfaces.h"
#include "world/assets/assets.h"
#include "graphics/splats/stowing/stowing.h"
#include "workshop/calling/calling.h"
#include "os/window/cursors/cursors.h"
#include "os/window/clipboard/clipboard.h"
#include "os/window/monitor_hdr/monitor_hdr.h"
#include "workshop/display/display.h"
#include "stock/math/scalar/scalar.h"

void program::editing_hdr_facts ( workshop::shell& made, const os::window* shown ) {

	stock::text why;

	made.hdr_known = shown && os::monitor_hdr_read ( shown->monitor_id, made.hdr_facts, why );

}

bool program::editing_hdr_surface ( gpu::device on, gpu::surface& screen, gpu::surface_desc wanted, workshop::shell& made, const os::window* shown, editing_hdr& kept, graphics::canvas& paint ) {

	if ( screen.value ) {

		gpu::wait_idle ( on );
		gpu::surface_destroy ( on, screen );
		screen = gpu::surface ( );

	}

	wanted.range = static_cast < gpu::color_range > ( stock::clamp ( made.hdr_range, 0, DISPLAY_RANGES - 1 ) );
	screen = gpu::surface_make ( on, wanted );
	kept.range = made.hdr_range;

	if ( !screen.value )
		return false;

	gpu::color_range got = gpu::surface_range ( on, screen );
	gpu::format drawn = got != gpu::color_range::STANDARD ? gpu::format::BGRA8_UNORM : gpu::surface_format ( on, screen );

	made.hdr_shown = static_cast < int32_t > ( got );

	if ( got != gpu::color_range::STANDARD )
		gpu::surface_metadata ( on, screen, gpu::hdr_metadata_for ( made.hdr_facts ) );

	if ( paint.on.value && paint.format == drawn )
		return true;

	if ( paint.on.value ) {

		gpu::wait_idle ( on );
		graphics::canvas_stop ( paint );

	}

	return graphics::canvas_start ( paint, on, drawn );

}

bool program::editing_hdr_frame ( gpu::device on, editing_hdr& kept, gpu::format into, int32_t width, int32_t height ) {

	if ( kept.encoding && kept.encoder.target != into ) {

		gpu::wait_idle ( on );
		graphics::encoding_end ( kept.encoder );
		kept.encoding = false;

	}

	if ( !kept.encoding )
		kept.encoding = graphics::encoding_begin ( kept.encoder, on, into );

	if ( !kept.encoding )
		return false;

	if ( kept.picture.value && kept.width == width && kept.height == height )
		return true;

	gpu::texture_desc desc;

	gpu::texture_destroy ( on, kept.picture );
	desc.pixels = gpu::format::BGRA8_UNORM;
	desc.width = width;
	desc.height = height;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "editor before hdr";
	kept.picture = gpu::texture_make ( on, desc );
	kept.width = kept.picture.value ? width : 0;
	kept.height = kept.picture.value ? height : 0;

	return kept.picture.value != 0;

}

void program::editing_hdr_stop ( gpu::device on, editing_hdr& kept ) {

	if ( kept.encoding )
		graphics::encoding_end ( kept.encoder );

	gpu::texture_destroy ( on, kept.picture );
	kept = editing_hdr ( );

}