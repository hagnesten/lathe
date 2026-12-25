#pragma once

#include "importing.h"

namespace lathe {

	struct check_calls {

		void ( *say ) ( void* self, const char* words, int32_t line ) = nullptr;

	};

	struct check_notes {

		const check_calls* calls = nullptr;
		void* self = nullptr;

		void say ( const char* words, int32_t line = 0 ) const {

			calls->say ( self, words, line );

		}

	};

	struct check_info {

		const char* ending = "";
		uint64_t stamp = 0;
		void ( *run ) ( const import_source& from, check_notes& notes ) = nullptr;

	};

}