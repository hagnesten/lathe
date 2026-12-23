#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/devices/pads/hid_pad/hid_pad.h"
#include "os/devices/pads/pad_hub/pad_hub.h"
#include "os/windows/files/files.h"
#include "os/windows/wheels/wheels.h"

#if defined ( _WIN32 )

#define WIN32_PAD_REST_WAIT 100
#define WIN32_HID_FINE 0x00110000
#define WIN32_HID_INPUT 0
#define WIN32_HID_NAME_ROOM 128
#define WIN32_HID_REPORT_MOST 4096
#define WIN32_HID_WAITING 64
#define WIN32_HID_READS_MOST 64
#define WIN32_PAD_PATHS_MOST 1048576
#define WIN32_PAD_DUALSHOCK_WAKE 0x02
#define WIN32_PAD_DUALSENSE_WAKE 0x05

namespace os {

	struct win32_hid_facts {

		uint32_t size;
		uint16_t vendor;
		uint16_t product;
		uint16_t version;

	};

	struct win32_hid_totals {

		uint16_t usage;
		uint16_t page;
		uint16_t input_bytes;
		uint16_t output_bytes;
		uint16_t feature_bytes;
		uint16_t reserved [ 17 ];
		uint16_t collections;
		uint16_t input_buttons;
		uint16_t input_values;
		uint16_t input_data;
		uint16_t output_buttons;
		uint16_t output_values;
		uint16_t output_data;
		uint16_t feature_buttons;
		uint16_t feature_values;
		uint16_t feature_data;

	};

	struct win32_hid_span {

		uint16_t usage_first;
		uint16_t usage_last;
		uint16_t words [ 4 ];
		uint16_t data_first;
		uint16_t data_last;

	};

	struct win32_hid_button {

		uint16_t page;
		uint8_t report;
		uint8_t alias;
		uint16_t flags;
		uint16_t collection;
		uint16_t collection_usage;
		uint16_t collection_page;
		uint8_t ranged;
		uint8_t rest [ 3 ];
		uint16_t count;
		uint16_t reserved_one;
		uint32_t reserved_two [ 9 ];
		win32_hid_span span;

	};

	struct win32_hid_value {

		uint16_t page;
		uint8_t report;
		uint8_t alias;
		uint16_t flags;
		uint16_t collection;
		uint16_t collection_usage;
		uint16_t collection_page;
		uint8_t ranged;
		uint8_t rest [ 3 ];
		uint8_t has_null;
		uint8_t reserved_one;
		uint16_t bits;
		uint16_t count;
		uint16_t reserved_two [ 5 ];
		uint32_t unit_exponent;
		uint32_t unit;
		int32_t logical_least;
		int32_t logical_most;
		int32_t physical_least;
		int32_t physical_most;
		win32_hid_span span;

	};

	static_assert ( sizeof ( win32_hid_totals ) == 64 && sizeof ( win32_hid_button ) == 72 && sizeof ( win32_hid_value ) == 72 && sizeof ( hid_datum ) == 8 );

	struct pad_device {

		void* file = nullptr;
		void* parsed = nullptr;
		win32_overlapped read = { };
		win32_overlapped write = { };
		stock::list < uint8_t > arriving;
		stock::list < uint8_t > leaving;
		stock::list < stock::list < uint8_t > > asks;
		stock::list < hid_datum > data;
		stock::text path;
		hid_pad pad;
		float low = 0.0f;
		float high = 0.0f;
		int32_t source = -1;
		int32_t output_bytes = 0;
		int32_t feature_bytes = 0;
		pad_dress dress;
		win32_wheel wheel;
		bool told = false;
		bool dirty = false;
		bool reading = false;
		bool writing = false;

	};

	struct pad_devices {

		stock::list < pad_device* > open;
		win32_wheels wheels;
		stock::list < stock::text > refused;
		int64_t searched = 0;
		bool searched_once = false;
		int32_t next_source = PAD_HUB_DEVICE_SOURCE;

	};

	void win32_pad_paths ( stock::list < stock::text >& out );

	bool win32_pad_skipped ( const stock::text& path );

	void win32_pad_search ( pad_hub& hub, int64_t now );

	bool win32_pad_open ( pad_hub& hub, const stock::text& path );

	void win32_pad_force ( pad_hub& hub, pad_device& device, pad_info& info );

	bool win32_pad_look ( pad_device& device );

	bool win32_pad_controls ( pad_device& device, const win32_hid_totals& totals );

	void win32_pad_control ( pad_device& device, const win32_hid_span& span, bool ranged, const hid_control& like );

	void win32_pad_wake ( pad_device& device );

	void win32_pad_drop ( pad_device* device );

	void win32_pad_rest ( pad_device& device );

	void win32_pad_close ( pad_hub& hub, int32_t at );

	bool win32_pad_read ( pad_hub& hub, int32_t at );

	bool win32_pad_heard ( pad_device& device, int32_t size, pad_state& state );

	void win32_pad_send ( pad_device& device );

}

extern "C" {

	__declspec ( dllimport ) void __stdcall HidD_GetHidGuid ( void* out );

	__declspec ( dllimport ) uint8_t __stdcall HidD_GetAttributes ( void* file, os::win32_hid_facts* out );

	__declspec ( dllimport ) uint8_t __stdcall HidD_GetPreparsedData ( void* file, void** out );

	__declspec ( dllimport ) uint8_t __stdcall HidD_FreePreparsedData ( void* parsed );

	__declspec ( dllimport ) uint8_t __stdcall HidD_GetProductString ( void* file, void* out, uint32_t bytes );

	__declspec ( dllimport ) uint8_t __stdcall HidD_GetFeature ( void* file, void* report, uint32_t bytes );

	__declspec ( dllimport ) uint8_t __stdcall HidD_SetNumInputBuffers ( void* file, uint32_t reports );

	__declspec ( dllimport ) int32_t __stdcall HidP_GetCaps ( void* parsed, os::win32_hid_totals* out );

	__declspec ( dllimport ) int32_t __stdcall HidP_GetButtonCaps ( int32_t kind, os::win32_hid_button* out, uint16_t* count, void* parsed );

	__declspec ( dllimport ) int32_t __stdcall HidP_GetValueCaps ( int32_t kind, os::win32_hid_value* out, uint16_t* count, void* parsed );

	__declspec ( dllimport ) int32_t __stdcall HidP_GetData ( int32_t kind, os::hid_datum* out, uint32_t* count, void* parsed, void* report, uint32_t bytes );

	__declspec ( dllimport ) uint32_t __stdcall CM_Get_Device_Interface_List_SizeW ( uint32_t* letters, const void* what, const wchar_t* device, uint32_t flags );

	__declspec ( dllimport ) uint32_t __stdcall CM_Get_Device_Interface_ListW ( const void* what, const wchar_t* device, wchar_t* out, uint32_t letters, uint32_t flags );

}

#endif