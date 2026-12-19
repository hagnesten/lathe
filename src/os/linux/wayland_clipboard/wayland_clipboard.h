#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/linux/wayland/wayland.h"

#if defined ( __linux__ )

#define WAYLAND_TEXT_KINDS 5
#define WAYLAND_PASTE_WAIT 1000000000ll
#define WAYLAND_PASTE_MOST 67108864ll
#define WAYLAND_PASTE_ROOM 65536
#define WAYLAND_COPY_WAIT 1000000000ll

namespace os {

	struct linux_clipboard;

	extern const char* const wayland_text_kinds [ WAYLAND_TEXT_KINDS ];

	int32_t wayland_text_kind ( const stock::text& mime );

	void wayland_clipboard_start ( wayland_link& link );

	void wayland_device_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_offer_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_source_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	wayland_offer* wayland_offer_of ( wayland_link& link, uint32_t id );

	void wayland_offer_drop ( wayland_link& link, uint32_t id );

	bool wayland_clipboard_held ( const wayland_link& link );

	bool wayland_clipboard_read ( wayland_link& link, stock::text& out );

	void wayland_source_send ( wayland_link& link, linux_clipboard& store, bool ours, int32_t kind );

	bool wayland_offer_take ( wayland_link& link, const wayland_offer& offer, uint32_t opcode, stock::text& out );

	bool wayland_clipboard_write ( wayland_link& link );

	bool wayland_pipe_read ( int32_t file, int64_t nanoseconds, int64_t most, stock::list < char >& out );

	bool wayland_pipe_write ( int32_t file, const char* letters, int64_t size, int64_t nanoseconds );

}

#endif