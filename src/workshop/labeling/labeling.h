#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/database/database.h"
#include "content/importing/importing.h"

#define LABELING_FILE "labels.lines"
#define LABELING_SEARCHES "searches.lines"
#define LABELING_MOST 16

namespace workshop {

	struct action_registry;

	struct action_context;

	struct action_values;

	struct action_result;

	struct file_labels {

		stock::text path;
		stock::text id;
		stock::list < stock::text > labels;

	};

	struct saved_search {

		stock::text name;
		stock::text query;

	};

	void labeling_register ( action_registry& registry );

	void labeling_read ( const stock::text& project_folder, stock::list < file_labels >& out );

	bool labeling_write ( const stock::text& project_folder, const stock::list < file_labels >& all, stock::text& why );

	bool labeling_brought ( const stock::text& project_folder, const stock::text& root, const stock::list < content::import_result >& brought, stock::text& why );

	int32_t labeling_follow ( const stock::text& project_folder, const content::asset_database& base );

	const stock::list < stock::text >* labeling_of ( const stock::list < file_labels >& all, const stock::text& path );

	void labeling_set ( stock::list < file_labels >& all, const stock::text& path, const stock::list < stock::text >& labels );

	void labeling_split ( const stock::text& typed, stock::list < stock::text >& out );

	stock::text labeling_join ( const stock::list < stock::text >& labels );

	void searching_read ( const stock::text& project_folder, stock::list < saved_search >& out );

	bool searching_write ( const stock::text& project_folder, const stock::list < saved_search >& all, stock::text& why );

	int32_t searching_find ( const stock::list < saved_search >& all, const stock::text& name );

	bool labeling_label ( action_context& at, const action_values& given, action_result& out );

	bool labeling_list ( action_context& at, const action_values& given, action_result& out );

	bool searching_save ( action_context& at, const action_values& given, action_result& out );

	bool searching_forget ( action_context& at, const action_values& given, action_result& out );

	bool searching_list ( action_context& at, const action_values& given, action_result& out );

	bool searching_use ( action_context& at, const action_values& given, action_result& out );

}