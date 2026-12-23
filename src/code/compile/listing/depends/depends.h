#pragma once

#include "code/compile/front/expand/expand.h"

namespace code {

	struct depends_settings {

		stock::text target;

		int32_t own_folders = 0;

		bool system = true;
		bool stand_ins = false;

	};

	void depends_path ( const stock::text& path, stock::writer& out );

	void depends_write ( const expander& from, const depends_settings& settings, stock::writer& out );

}