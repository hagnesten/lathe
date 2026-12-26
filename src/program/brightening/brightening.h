#pragma once

#include "program/editing/editing.h"

namespace program {

	void editing_hdr_facts ( workshop::shell& made, const os::window* shown );

	bool editing_hdr_surface ( gpu::device on, gpu::surface& screen, gpu::surface_desc wanted, workshop::shell& made, const os::window* shown, editing_hdr& kept, graphics::canvas& paint );

	bool editing_hdr_frame ( gpu::device on, editing_hdr& kept, gpu::format into, int32_t width, int32_t height );

	void editing_hdr_stop ( gpu::device on, editing_hdr& kept );

}