#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/build/tools/tools.h"
#include "code/reflect/problems/problems.h"
#include "ship/manifest/manifest.h"

#define BUNDLE_MODULE "game.dll"
#define BUNDLE_CHECK_TICKS 60

namespace ship {

	struct ship_request {

		stock::text name;
		stock::text scene;
		stock::text scene_text;
		stock::text module;
		stock::text actions;
		stock::text out;
		stock::text build;
		stock::text sdk;
		stock::text program;
		int32_t width = 1280;
		int32_t height = 720;

	};

	struct ship_result {

		bool fine = false;
		stock::text problem;
		code::problems report;
		stock::list < stock::text > files;
		stock::text game;
		uint64_t hash = 0;

	};

	bool ship_make ( const ship_request& asked, const code::toolset& tools, ship_result& result );

	bool ship_fail ( ship_result& result, const char* what, const stock::text& detail );

	bool ship_copy ( const stock::text& from, const stock::text& folder, const stock::text& name, ship_result& result );

}