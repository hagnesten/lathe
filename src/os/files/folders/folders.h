#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"

#define FOLDERS_TEMP_TRIES 64

namespace os {

	struct folder_entry {

		stock::text name;
		int64_t size = 0;
		int64_t modified = 0;
		bool folder = false;
		bool link = false;

	};

	file_error folder_create ( const stock::text& path );

	bool folder_ready ( const stock::text& folder );

	file_error folder_remove ( const stock::text& path );

	file_error folder_remove_tree ( const stock::text& path );

	file_error folder_list ( const stock::text& path, stock::list < folder_entry >& out );

	file_error folder_walk ( const stock::text& path, stock::list < folder_entry >& out );

	void folder_sort ( stock::list < folder_entry >& entries );

	void folder_sink ( stock::list < folder_entry >& entries, int32_t from, int32_t count );

	file_error folder_temp ( stock::text& out );

	file_error folder_temp_make ( const char* label, stock::text& out );

	file_error folder_current ( stock::text& out );

	file_error folder_program ( stock::text& out );

	file_error folder_settings ( const char* program, stock::text& out );

	file_error folder_fonts ( stock::text& out );

	file_error program_path ( stock::text& out );

}