#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/devices/pads/evdev/evdev.h"
#include "os/devices/pads/pad_hub/pad_hub.h"

#if defined ( __linux__ )

#define LINUX_INPUT_FOLDER "/dev/input"
#define LINUX_INPUT_GET_ID 0x80084502u
#define LINUX_INPUT_GET_NAME 0x06u
#define LINUX_INPUT_GET_PROPERTIES 0x09u
#define LINUX_INPUT_GET_KEYS 0x18u
#define LINUX_INPUT_GET_BITS 0x20u
#define LINUX_INPUT_GET_RANGE 0x80184540u
#define LINUX_INPUT_SET_FORCE 0x40304580u
#define LINUX_INPUT_REMOVE_FORCE 0x40044581u
#define LINUX_INPUT_SET_CLOCK 0x400445A0u
#define LINUX_INPUT_NAME_ROOM 256
#define LINUX_INPUT_READ_EVENTS 64
#define LINUX_INPUT_NOTICE_ROOM 4096

namespace os {

	struct pad_device {

		int32_t file = -1;
		int32_t source = -1;
		stock::text path;
		evdev_abilities abilities;
		evdev_layout layout;
		pad_state pending;
		bool dropped = false;
		bool writable = false;
		bool stamped = false;
		int16_t effect = -1;
		int16_t pulls [ PAD_PULLS ] = { -1, -1, -1 };
		float told [ PAD_PULLS ] = { };

	};

	struct pad_refused {

		stock::text name;
		int64_t modified = 0;

	};

	struct pad_devices {

		stock::list < pad_device* > open;
		stock::list < pad_refused > refused;
		stock::text folder;
		int32_t notify = -1;
		bool changed = true;
		int64_t searched = 0;
		bool searched_once = false;
		int32_t next_source = PAD_HUB_DEVICE_SOURCE;

	};

	inline uint32_t linux_input_ask ( uint32_t number, int32_t size ) {

		return ( 2u << 30 ) | ( static_cast < uint32_t > ( size ) << 16 ) | ( static_cast < uint32_t > ( 'E' ) << 8 ) | number;

	}

	bool linux_pad_abilities ( int32_t file, evdev_abilities& out );

	bool linux_pad_open ( pad_hub& hub, const stock::text& path );

	void linux_pad_close ( pad_hub& hub, int32_t at );

	bool linux_pad_watch ( pad_devices& devices, const stock::text& folder );

	void linux_pad_unwatch ( pad_devices& devices );

	bool linux_pad_notices ( pad_devices& devices );

	void linux_pad_forget ( pad_devices& devices, const stock::text& name );

	void linux_pad_search ( pad_hub& hub, int64_t now );

	void linux_pad_read ( pad_hub& hub, int32_t at );

	void linux_pad_resync ( pad_device& device );

	bool linux_pad_rumble ( pad_device& device, float low, float high, int64_t lasting );

	bool linux_pad_play ( const pad_device& device, int16_t effect, bool on );

	void linux_pad_pull ( pad_device& device, const float ( &wanted ) [ PAD_PULLS ] );

}

#endif