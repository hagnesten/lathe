#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "code/errands/errands.h"
#include "workshop/views/inspector/inspector.h"

#define PANES_NAME_WIDTH 136.0f
#define PANES_ROWS_MOST 2048
#define PANES_STEP 0.01

namespace workshop {

	struct pane_visit {

		shell* made = nullptr;
		const world::world* in = nullptr;
		stock::text pane;
		stock::list < stock::text* > said;
		stock::list < uint64_t > found;
		world::entity owner;
		int32_t type = -1;
		inspector_keying* keying = nullptr;
		stock::text* pending = nullptr;
		int32_t index = 0;
		int32_t rows = 0;

		pane_visit ( ) = default;

		pane_visit ( const pane_visit& ) = delete;

		pane_visit& operator = ( const pane_visit& ) = delete;

		~pane_visit ( );

	};

	void views_panes ( shell& made );

	void views_panes_draw ( pane_visit& visit, const code::errand& one, const void* const* parts );

	bool views_panes_inspect ( shell& made, const world::world& in, world::entity one, int32_t type, inspector_keying& keying, stock::text& pending );

	void views_panes_settle ( shell& made );

	void views_panes_calls ( lathe::pane_calls& out );

	const char* views_panes_said ( pane_visit& visit, const stock::text& words );

	bool views_panes_full ( pane_visit& visit );

	int32_t views_panes_row ( pane_visit& visit, const char* title );

	void views_panes_words ( void* self, lathe::pane_look look, const char* words, const lathe::report_value* given, int32_t count );

	bool views_panes_button ( void* self, const char* title );

	bool views_panes_check ( void* self, const char* title, bool value );

	bool views_panes_number ( void* self, const char* title, double* value, double least, double most, bool slides );

	const char* views_panes_text ( void* self, const char* title, const char* fallback );

	int32_t views_panes_choice ( void* self, const char* title, const char* const* names, int32_t count, int32_t now );

	void views_panes_side ( void* self, bool begins );

	double* views_panes_keep ( void* self, const char* key, double fallback, bool shared );

	void views_panes_run ( void* self, const char* command, const lathe::report_value* given, int32_t count );

	const char* views_panes_answer ( void* self );

	int32_t views_panes_count ( void* self );

	uint64_t views_panes_selected ( void* self, int32_t index );

	int32_t views_panes_find ( void* self, const char* component );

	uint64_t views_panes_found ( void* self, int32_t index );

	const char* views_panes_name ( void* self, uint64_t id );

	const char* views_panes_read ( void* self, uint64_t id, const char* field );

	bool views_panes_playing ( void* self );

	uint64_t views_panes_owner ( void* self );

	void views_panes_field ( void* self, const char* name );

	void views_panes_set ( void* self, const char* field, const lathe::report_value* value );

}