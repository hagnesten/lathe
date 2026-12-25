#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/languages/phrases/phrases.h"
#include "workshop/actions/actions.h"

#define PHRASING_EXTENSION ".phrases"
#define PHRASING_FOLDER "languages"
#define PHRASING_ENGLISH "en"

namespace workshop {

	void phrasing_register ( action_registry& registry );

	void phrasing_folders ( stock::list < stock::text >& out );

	void phrasing_languages ( const stock::list < stock::text >& folders, stock::list < gui::language_table >& out );

	bool phrasing_find ( const stock::list < stock::text >& folders, const char* code, stock::text& out );

	bool phrasing_open ( const stock::text& path, gui::phrase_book& book, stock::text& why );

	bool phrasing_pick ( const char* code, gui::phrase_book& book, stock::text& why );

	bool phrasing_use ( action_context& at, const action_values& given, action_result& out );

	bool phrasing_gather ( action_context& at, const action_values& given, action_result& out );

}