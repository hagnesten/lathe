#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "code/errands/errands.h"

namespace workshop {

	struct aim_visit {

		shell* made = nullptr;
		const world::world* in = nullptr;
		stock::text tool;
		stock::text answer;

	};

	const code::errand* views_aiming_held ( shell& made );

	bool views_aiming_space ( shell& made, const world::world& in, const handle_view& view, bool over );

	bool views_aiming_flat ( shell& made, float x, float y, float width, float height, bool over );

	void views_aiming_run ( shell& made, const world::world& in, const code::errand& one, lathe::aim& aim );

	void views_aiming_draw ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height );

	void views_aiming_calls ( lathe::aim_calls& out );

	void views_aiming_line ( void* self, const lathe::vector3d* from, const lathe::vector3d* to, const lathe::vector4* ink );

	void views_aiming_words ( void* self, const lathe::vector3d* at, const char* said, const lathe::report_value* given, int32_t count );

	void views_aiming_say ( void* self, const char* said, const lathe::report_value* given, int32_t count );

	void views_aiming_command ( void* self, const char* command, const lathe::report_value* given, int32_t count );

	const char* views_aiming_answer ( void* self );

	double* views_aiming_keep ( void* self, const char* key, double fallback, bool shared );

	int32_t views_aiming_count ( void* self );

	uint64_t views_aiming_selected ( void* self, int32_t index );

}