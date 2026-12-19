#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define PRIVATE_DESK_NAME_ROOM 256

namespace os {

	struct private_desk {

		void* station = nullptr;
		void* desktop = nullptr;
		void* old_station = nullptr;
		void* old_desktop = nullptr;
		stock::text name;

	};

	bool private_desk_enter ( private_desk& made, stock::text& why );

	void private_desk_leave ( private_desk& made );

	bool private_desk_current ( stock::text& out );

	stock::text private_desk_object_name ( void* object );

}