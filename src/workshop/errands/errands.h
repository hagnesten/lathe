#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/errands/errands.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct errand_visit {

		action_context* at = nullptr;
		stock::list < uint64_t > selection;
		stock::list < stock::text* > answers;
		stock::writer said;
		stock::text refusal;
		bool refused = false;
		uint64_t owner = 0;
		stock::list < uint64_t > keyed;
		stock::list < uint32_t > keys;

		errand_visit ( ) = default;

		errand_visit ( const errand_visit& ) = delete;

		~errand_visit ( );

	};

	void errands_answer ( errand_visit& visit, const stock::text& words );

	bool errands_follow ( action_registry& registry, stock::text& trouble );

	void errands_define ( const code::errand& from, action_definition& out );

	bool errands_run ( action_context& at, const action_values& given, action_result& out );

	stock::text errands_command ( const world::world& in, const char* command, const lathe::report_value* given, int32_t count );

	stock::text errands_value ( const world::world& in, const lathe::report_value& one );

	void errands_calls ( lathe::desk_calls& out );

	uint64_t errands_desk_owner ( void* self );

	bool errands_desk_run ( void* self, const char* command, const lathe::report_value* given, int32_t count );

	const char* errands_desk_answer ( void* self );

	int32_t errands_desk_count ( void* self );

	uint64_t errands_desk_selected ( void* self, int32_t index );

	void errands_desk_say ( void* self, const char* words, const lathe::report_value* given, int32_t count );

	void errands_desk_refuse ( void* self, const char* words, const lathe::report_value* given, int32_t count );

}