#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

namespace workshop {

	struct action_line {

		stock::writer words;

		explicit action_line ( const char* name );

		action_line& text ( const char* name, const stock::text& value );

		action_line& text ( const char* name, const char* value );

		action_line& entity ( const char* name, uint64_t id );

		action_line& natural ( const char* name, uint64_t value );

		action_line& number ( const char* name, int64_t value );

		action_line& real ( const char* name, double value );

		action_line& real ( const char* name, float value );

		action_line& truth ( const char* name, bool value );

		stock::text take ( ) const;

	};

}