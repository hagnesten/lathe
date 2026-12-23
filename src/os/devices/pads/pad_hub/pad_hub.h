#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"
#include "os/devices/pads/pad_rest/pad_rest.h"
#include "os/devices/pads/xinput/xinput.h"

#define PAD_HUB_SEATS 8
#define PAD_HUB_SEARCH_EVERY 1000000000ll
#define PAD_HUB_BATTERY_EVERY 5000000000ll
#define PAD_HUB_DEVICE_SOURCE 1000

namespace os {

	struct pad_devices;

	typedef uint32_t ( __stdcall *xinput_get_state ) ( uint32_t slot, xinput_report* out );

	typedef uint32_t ( __stdcall *xinput_set_state ) ( uint32_t slot, xinput_motors* motors );

	typedef uint32_t ( __stdcall *xinput_get_abilities ) ( uint32_t slot, uint32_t flags, xinput_abilities* out );

	typedef uint32_t ( __stdcall *xinput_get_battery ) ( uint32_t slot, uint8_t kind, xinput_battery* out );

	struct pad_report {

		int64_t time = 0;
		int32_t seat = 0;
		bool connected = false;
		pad_family family = pad_family::GENERIC;
		pad_state state;

	};

	struct pad_seat {

		bool connected = false;
		pad_info info;
		pad_state now;
		pad_state before;
		pad_rest rest;
		pad_dress dress;
		int32_t source = -1;
		uint32_t packet = 0;
		bool rumbling = false;
		int64_t rumble_until = 0;

	};

	struct pad_hub {

		void* library = nullptr;
		xinput_get_state get_state = nullptr;
		xinput_set_state set_state = nullptr;
		xinput_get_abilities get_abilities = nullptr;
		xinput_get_battery get_battery = nullptr;
		pad_devices* devices = nullptr;
		pad_seat seats [ PAD_HUB_SEATS ];
		stock::list < pad_report > reports;
		int64_t searched [ XINPUT_SLOTS ] = { };
		bool searched_once [ XINPUT_SLOTS ] = { };
		int64_t battery_read = 0;
		uint32_t next_id = 1;
		uint32_t changes = 0;

	};

	bool pads_start ( pad_hub& hub );

	void pads_stop ( pad_hub& hub );

	void pads_poll ( pad_hub& hub, int64_t now );

	void pads_poll_xinput ( pad_hub& hub, int32_t slot, int64_t now );

	bool pads_devices_start ( pad_hub& hub );

	void pads_devices_stop ( pad_hub& hub );

	void pads_devices_poll ( pad_hub& hub, int64_t now );

	bool pads_devices_rumble ( pad_hub& hub, pad_seat& seat, float low, float high, int64_t lasting );

	void pads_devices_dress ( pad_hub& hub, const pad_seat& seat );

	void pads_dress ( pad_hub& hub, int32_t seat, const pad_dress& dress );

	void pads_let_go ( pad_hub& hub, int32_t seat );

	void pads_report ( pad_hub& hub, pad_seat& seat, int64_t time );

	pad_seat* pads_seat_for ( pad_hub& hub, int32_t source );

	pad_seat* pads_free_seat ( pad_hub& hub );

	int32_t pads_connected ( const pad_hub& hub );

	bool pads_rumble ( pad_hub& hub, int32_t seat, float low, float high, int64_t lasting, int64_t now );

	void pads_rumble_all ( pad_hub& hub, float low, float high, int64_t lasting, int64_t now );

	bool pad_went_down ( const pad_seat& seat, pad_button which );

}