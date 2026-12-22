#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/text/text.h"

#define INTROS_WORD "intro"
#define INTROS_HOLD "hold"
#define INTROS_MOST 16

namespace content {

	struct intro_film {

		stock::text path;
		bool held = false;

	};

	bool intros_add ( stock::list < intro_film >& all, const stock::text& path, bool held, stock::text& why );

	void intros_write ( const stock::list < intro_film >& all, stock::lines_writer& out );

	bool intros_read ( const stock::lines_document& document, int32_t line, stock::list < intro_film >& all, stock::text& why );

}