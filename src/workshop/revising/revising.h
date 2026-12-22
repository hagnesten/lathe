#pragma once

#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define REVISING_MOST 0x4000000

namespace workshop {

	bool revising_load ( const stock::text& path, stock::text& out );

	bool revising_write ( const stock::text& path, const stock::text& text, stock::text& why );

	bool revising_store ( action_context& at, const stock::text& path, const stock::text& after, const char* title, stock::text& why );

}