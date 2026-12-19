#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define FONT_FOLDERS_DEPTH_MOST 12
#define FONT_FOLDERS_CONFIG "/etc/fonts/fonts.conf"

namespace os {

	struct font_places {

		stock::text home;
		stock::text data_home;
		stock::text config_home;

	};

	void font_folders ( stock::list < stock::text >& out );

	font_places font_places_here ( );

	void font_folders_add ( stock::list < stock::text >& out, const stock::text& path );

	stock::text font_config_path ( const stock::text& given, const char* prefix, const stock::text& file, const stock::text& xdg, const font_places& places, bool include );

	void font_config_read ( const char* letters, int32_t size, const stock::text& file, const font_places& places, stock::list < stock::text >& folders, stock::list < stock::text >& includes );

	void font_config_walk ( const stock::text& given, const font_places& places, int32_t depth, stock::list < stock::text >& folders, stock::list < stock::text >& seen );

}