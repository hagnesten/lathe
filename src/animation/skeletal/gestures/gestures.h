#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "animation/skeletal/machines/machines.h"

#define GESTURES_MOST 128
#define GESTURES_SECTIONS_MOST 32

namespace animation {

	bool gestures_read ( const stock::json_document& json, machine& out, stock::text& why );

	bool gestures_read_section ( const stock::json_document& json, int32_t node, machine_gesture& into, stock::text& why );

	bool gestures_link ( machine_gesture& in, stock::text& why );

	bool gestures_check ( const machine& made, stock::text& why );

	void gestures_write ( stock::json_writer& to, const machine& from );

	void gestures_write_section ( stock::json_writer& to, const machine_gesture& of, const machine_section& section );

	int32_t gestures_find ( const machine& in, uint32_t key );

	int32_t gestures_section_find ( const machine_gesture& in, uint32_t key );

	void gestures_section_name ( machine_section& into, const char* name );

}