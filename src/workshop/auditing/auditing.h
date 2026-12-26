#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "code/reflect/tokens/tokens.h"
#include "workshop/actions/actions.h"

#define AUDITING_SHADOWS_MOST 16
#define AUDITING_RING_MOST 4096u
#define AUDITING_RING_FINE 2048
#define AUDITING_PARTICLES_MOST 20000u
#define AUDITING_PICTURE_MOST 4096
#define AUDITING_NAME_MOST 64
#define AUDITING_FILES_MOST 4096
#define AUDITING_STAMP "checkup.txt"
#define AUDITING_STAMP_MOST 16

namespace workshop {

	enum class audit_kind : uint8_t {

		SCENE,
		FILES,
		CODE

	};

	struct audit_finding {

		audit_kind kind = audit_kind::SCENE;
		const char* title = "";
		stock::text place;
		stock::text words;
		stock::text fix;
		uint64_t id = 0;
		int32_t line = 0;

	};

	struct audit_sheet {

		stock::list < audit_finding > found;
		stock::text root;
		bool ran = false;
		bool renewed = false;

	};

	struct audit_lamp {

		uint64_t id = 0;
		float range = 0.0f;

	};

	void auditing_register ( action_registry& registry );

	const char* auditing_kind_name ( audit_kind kind );

	void auditing_scene ( const world::world& in, stock::list < audit_finding >& out );

	void auditing_twins ( const world::world& in, stock::list < audit_finding >& out );

	bool auditing_files ( action_context& at, stock::list < audit_finding >& out, stock::text& why );

	int32_t auditing_png_side ( const stock::text& path );

	void auditing_tokens ( const stock::text& letters, stock::list < code::token >& out );

	void auditing_names ( const stock::text& folder, stock::list < stock::text >& names, stock::group < stock::text >& known );

	int32_t auditing_apart ( const stock::text& a, const stock::text& b );

	stock::text auditing_nearest ( const stock::list < stock::text >& names, const stock::text& wanted );

	void auditing_code ( const stock::text& root, stock::list < audit_finding >& out );

	void auditing_code_file ( const stock::text& path, const stock::text& letters, const stock::list < stock::text >& names, const stock::group < stock::text >& known, stock::list < audit_finding >& out );

	bool auditing_endless ( const stock::text& letters, const stock::list < code::token >& tokens, int32_t at );

	bool auditing_lost ( const stock::text& letters, const stock::list < code::token >& tokens, int32_t at );

	stock::text auditing_stamp ( const project& game );

	bool auditing_renewed ( const project& game );

	bool auditing_run ( action_context& at, const action_values& given, action_result& out );

	bool auditing_swap ( action_context& at, const action_values& given, action_result& out );

}