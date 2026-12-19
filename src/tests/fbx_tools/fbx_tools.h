#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define FBX_TOOLS_LINE_VALUES 16

namespace tests {

	struct fbx_out_value {

		char kind = 'L';
		int64_t whole = 0;
		double real = 0.0;
		stock::text letters;
		stock::text second;
		stock::list < uint8_t > bytes;
		stock::list < double > reals;
		stock::list < int64_t > wholes;

	};

	struct fbx_out_node {

		stock::text name;
		stock::list < fbx_out_value > values;
		stock::list < int32_t > children;

	};

	struct fbx_out {

		stock::list < fbx_out_node > nodes;
		bool packed = false;
		int32_t objects = -1;
		int32_t links = -1;
		int32_t templates = -1;

	};

	void fbx_out_start ( fbx_out& tree, int32_t version );

	int32_t fbx_out_add ( fbx_out& tree, int32_t parent, const char* name );

	void fbx_out_whole ( fbx_out& tree, int32_t node, int64_t value, char kind );

	void fbx_out_real ( fbx_out& tree, int32_t node, double value );

	void fbx_out_text ( fbx_out& tree, int32_t node, const char* value );

	void fbx_out_named ( fbx_out& tree, int32_t node, const char* name, const char* kind );

	void fbx_out_raw ( fbx_out& tree, int32_t node, const stock::list < uint8_t >& bytes );

	void fbx_out_reals ( fbx_out& tree, int32_t node, const double* values, int32_t count, char kind );

	void fbx_out_wholes ( fbx_out& tree, int32_t node, const int64_t* values, int32_t count, char kind );

	int32_t fbx_out_leaf_text ( fbx_out& tree, int32_t parent, const char* name, const char* value );

	int32_t fbx_out_leaf_whole ( fbx_out& tree, int32_t parent, const char* name, int64_t value );

	int32_t fbx_out_leaf_reals ( fbx_out& tree, int32_t parent, const char* name, const double* values, int32_t count );

	int32_t fbx_out_leaf_wholes ( fbx_out& tree, int32_t parent, const char* name, const int64_t* values, int32_t count, char kind );

	int32_t fbx_out_object ( fbx_out& tree, const char* type, int64_t id, const char* name, const char* kind, const char* subclass );

	int32_t fbx_out_properties ( fbx_out& tree, int32_t object );

	int32_t fbx_out_property ( fbx_out& tree, int32_t properties, const char* name, const char* type, const char* label, const char* flags );

	void fbx_out_number ( fbx_out& tree, int32_t properties, const char* name, double value );

	void fbx_out_integer ( fbx_out& tree, int32_t properties, const char* name, int64_t value );

	void fbx_out_time ( fbx_out& tree, int32_t properties, const char* name, int64_t value );

	void fbx_out_vector ( fbx_out& tree, int32_t properties, const char* name, double x, double y, double z );

	void fbx_out_link ( fbx_out& tree, int64_t child, int64_t parent, const char* property );

	void fbx_out_settings ( fbx_out& tree, int64_t up, int64_t up_sign, int64_t front, int64_t front_sign, int64_t coord, int64_t coord_sign, double unit );

	int32_t fbx_out_template ( fbx_out& tree, const char* type, const char* kind );

	void fbx_out_binary ( const fbx_out& tree, int32_t version, stock::list < uint8_t >& out );

	void fbx_out_record ( const fbx_out& tree, int32_t node, bool wide, stock::list < uint8_t >& out );

	void fbx_out_number_bytes ( stock::list < uint8_t >& out, uint64_t value, int32_t size );

	void fbx_out_ascii ( const fbx_out& tree, int32_t version, stock::list < uint8_t >& out );

	void fbx_out_ascii_node ( const fbx_out& tree, int32_t node, int32_t depth, stock::writer& out );

	void fbx_out_ascii_value ( const fbx_out_value& value, int32_t depth, stock::writer& out );

}