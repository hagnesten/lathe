#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define MONITOR_HDR_SDR_WHITE 80.0f

namespace os {

	enum class monitor_space : int32_t {

		STANDARD,
		HDR10,
		LINEAR,
		OTHER

	};

	struct monitor_hdr {

		bool supported = false;
		bool enabled = false;
		bool wide_color = false;
		bool forced_off = false;
		bool measured = false;
		int32_t bits = 8;
		monitor_space space = monitor_space::STANDARD;
		float least = 0.0f;
		float most = 0.0f;
		float full_frame = 0.0f;
		float white = MONITOR_HDR_SDR_WHITE;
		float red [ 2 ] = { 0.0f, 0.0f };
		float green [ 2 ] = { 0.0f, 0.0f };
		float blue [ 2 ] = { 0.0f, 0.0f };
		float white_point [ 2 ] = { 0.0f, 0.0f };

	};

	bool monitor_hdr_read ( uint64_t id, monitor_hdr& out, stock::text& why );

	bool monitor_hdr_config ( const wchar_t* device, monitor_hdr& out );

	bool monitor_hdr_measure ( void* handle, monitor_hdr& out );

	void* monitor_hdr_method ( void* object, int32_t index );

	const char* monitor_space_name ( monitor_space space );

}