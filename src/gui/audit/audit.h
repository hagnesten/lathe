#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "gui/nodes/nodes.h"

#define AUDIT_CUT 0
#define AUDIT_OVERLAP 1
#define AUDIT_SPILL 2
#define AUDIT_OUTSIDE 3
#define AUDIT_SQUASHED 4
#define AUDIT_KINDS 5
#define AUDIT_SLACK 0.5f
#define AUDIT_LEAST_HEIGHT 0.75f

namespace gui {

	struct audit_note {

		int32_t kind = AUDIT_CUT;
		int32_t node = 0;
		int32_t other = -1;
		stock::text words;
		float wanted = 0.0f;
		float room = 0.0f;

	};

	void audit_run ( const context& ui, stock::list < audit_note >& out );

	bool audit_cut ( const context& ui, const node& one, float& wanted, float& room );

	bool audit_meets ( const node& one, const node& other );

	stock::text audit_words ( const context& ui, int32_t at );

	void audit_write ( const context& ui, const audit_note& note, stock::writer& out );

}