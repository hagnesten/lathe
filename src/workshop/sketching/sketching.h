#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

#define SKETCHING_KINDS "component behavior system resource event module match"
#define SKETCHING_NAME_MOST 48
#define SKETCHING_FILES 3
#define SKETCHING_COUNT 7
#define SKETCHING_TAKEN " alignas alignof and asm auto bitand bitor bool break case catch char class compl concept const constexpr continue default delete do double else enum explicit export extern false final float for friend game goto if import inline int lathe long module mutable namespace new noexcept not nullptr operator or override private protected public register requires return short signed sizeof static struct switch template this throw true try typedef typeid typename union unsigned using virtual void volatile while xor "

namespace workshop {

	struct sketch_file {

		const char* path = nullptr;
		const char* letters = nullptr;

	};

	struct sketch_kind {

		const char* key = nullptr;
		const char* title = nullptr;
		const char* about = nullptr;
		sketch_file files [ SKETCHING_FILES ];

	};

	extern const sketch_kind sketching_rows [ SKETCHING_COUNT ];

	void sketching_register ( action_registry& registry );

	const sketch_kind* sketching_find ( const stock::text& key );

	void sketching_titles ( stock::list < stock::text >& out );

	bool sketching_name_fits ( const stock::text& name, stock::text& why );

	stock::text sketching_fill ( const char* letters, const stock::text& name, const stock::text& place );

	bool sketching_make ( const project& game, const sketch_kind& kind, const stock::text& name, const stock::text& folder, stock::list < stock::text >& made, stock::text& why );

	bool sketching_new ( action_context& at, const action_values& given, action_result& out );

}