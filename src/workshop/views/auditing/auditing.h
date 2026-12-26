#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/auditing/auditing.h"
#include "workshop/shell/shell.h"

#define CHECKUP_TITLE_SHARE 0.4f
#define CHECKUP_TITLE_LEAST 180.0f
#define CHECKUP_TITLE_MOST 360.0f

namespace workshop {

	void views_auditing ( shell& made );

	void views_auditing_bar ( shell& made, bool ready, stock::text& wanted );

	void views_auditing_row ( shell& made, const audit_finding& one, int32_t index, float width, bool ready, stock::text& wanted );

	stock::text views_auditing_open ( const audit_finding& one );

}