#pragma once

#include "program/editing/editing.h"

namespace program {

	bool editing_handled ( workshop::shell& made, const os::event& got );

	bool editing_event ( workshop::shell& made, const os::window* shown, const os::event& got, editing_hands& hands, editing_hdr& hdr );

	void editing_key ( workshop::shell& made, const os::window* shown, const os::event& got );

	bool editing_held ( const os::window* shown, os::key left, os::key right );

}