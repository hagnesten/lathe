#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/fbx/document/document.h"
#include "models/fbx/objects/objects.h"

#define FBX_OLDER_CUSTOM_RATE 14
#define FBX_OLDER_TYPES 6

namespace models {

	struct fbx_older_object {

		stock::text name;
		int64_t id = 0;
		int64_t mesh = 0;
		int64_t trim = 0;
		int32_t element = -1;
		int32_t picture = -1;
		fbx_class kind = fbx_class::OTHER;
		stock::list < int32_t > looks;
		stock::list < int32_t > pictures;
		stock::list < stock::text > shapes;
		stock::list < int64_t > channels;

	};

	struct fbx_older_run {

		fbx_document* in = nullptr;
		int32_t root = -1;
		int32_t objects = -1;
		int32_t links = -1;
		int64_t next = 1;
		bool full = false;
		stock::table < stock::text, int32_t > places;
		stock::list < fbx_older_object > found;

	};

	struct fbx_older_keys {

		stock::list < int64_t > times;
		stock::list < int64_t > flags;
		stock::list < int64_t > uses;
		stock::list < double > values;
		stock::list < double > slopes;
		stock::list < bool > smooth;

	};

	bool fbx_renew ( fbx_document& into, stock::text& why );

	int32_t fbx_older_add ( fbx_older_run& run, int32_t parent, const char* name );

	void fbx_older_put ( fbx_older_run& run, int32_t element, int64_t value );

	void fbx_older_put ( fbx_older_run& run, int32_t element, double value );

	void fbx_older_put ( fbx_older_run& run, int32_t element, const stock::text& value );

	void fbx_older_list ( fbx_older_run& run, int32_t parent, const char* name, const stock::list < int64_t >& values );

	void fbx_older_list ( fbx_older_run& run, int32_t parent, const char* name, const stock::list < double >& values );

	void fbx_older_property ( fbx_older_run& run, int32_t properties, const char* name, double value );

	bool fbx_older_packs ( const fbx_older_run& run, int32_t element );

	void fbx_older_pack ( fbx_older_run& run, int32_t from, int32_t into );

	int32_t fbx_older_copy ( fbx_older_run& run, int32_t from, int32_t parent );

	void fbx_older_settings ( fbx_older_run& run );

	int32_t fbx_older_make ( fbx_older_run& run, const char* type, const stock::text& name, const char* kind, int64_t& id );

	bool fbx_older_stage ( const fbx_older_run& run, const stock::text& name );

	void fbx_older_object_read ( fbx_older_run& run, int32_t element );

	void fbx_older_model ( fbx_older_run& run, int32_t element, const stock::text& kind, int32_t made, fbx_older_object& into );

	void fbx_older_shape ( fbx_older_run& run, int32_t element, int32_t properties, int64_t& blend, fbx_older_object& into );

	void fbx_older_link ( fbx_older_run& run, int64_t child, int64_t parent, const char* property );

	void fbx_older_links ( fbx_older_run& run );

	void fbx_older_looks ( fbx_older_run& run, int32_t model );

	int32_t fbx_older_look ( fbx_older_run& run, int32_t like );

	void fbx_older_take ( fbx_older_run& run, int32_t take );

	int32_t fbx_older_channel ( const fbx_older_run& run, int32_t holder, const char* name );

	bool fbx_older_track ( fbx_older_run& run, int32_t channel, const char* const* axes, const char* const* parts, int32_t count, int64_t target, const char* property, int64_t layer );

	char fbx_older_letter ( const fbx_older_run& run, int32_t element, int32_t index );

	bool fbx_older_key_at ( const fbx_older_run& run, int32_t element, int32_t index );

	void fbx_older_keys_read ( const fbx_older_run& run, int32_t element, fbx_older_keys& out );

	void fbx_older_smooth ( fbx_older_keys& keys );

}