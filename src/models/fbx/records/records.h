#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define FBX_RECORDS_VERSION 7400
#define FBX_RECORDS_MOST 0x70000000ll
#define FBX_RECORDS_PACKED 128
#define FBX_RECORDS_ALIGN 16
#define FBX_RECORDS_GAP 120
#define FBX_RECORDS_TIME "1970-01-01 10:00:00:000"

namespace models {

	struct fbx_record_open {

		int32_t at = 0;
		int32_t values = 0;
		int32_t count = 0;
		bool filled = false;

	};

	struct fbx_records {

		stock::list < uint8_t > bytes;
		stock::list < fbx_record_open > open;
		bool full = false;

	};

	void fbx_records_start ( fbx_records& out );

	void fbx_records_finish ( fbx_records& out );

	void fbx_records_mark ( fbx_records& out, const char* name );

	void fbx_begin ( fbx_records& out, const char* name );

	void fbx_end ( fbx_records& out );

	void fbx_settle ( fbx_records& out );

	void fbx_bytes_add ( fbx_records& out, const void* bytes, int64_t count );

	void fbx_value_add ( fbx_records& out, char kind, const void* bytes, int32_t count );

	void fbx_put ( fbx_records& out, int32_t value );

	void fbx_put ( fbx_records& out, int64_t value );

	void fbx_put ( fbx_records& out, double value );

	void fbx_put ( fbx_records& out, const char* value );

	void fbx_put_letters ( fbx_records& out, const char* letters, int32_t count );

	void fbx_put_raw ( fbx_records& out, const stock::list < uint8_t >& bytes );

	void fbx_put_array ( fbx_records& out, char kind, const void* values, int32_t count, int32_t width );

	void fbx_put_list ( fbx_records& out, const stock::list < double >& values );

	void fbx_put_list ( fbx_records& out, const stock::list < float >& values );

	void fbx_put_list ( fbx_records& out, const stock::list < int32_t >& values );

	void fbx_put_list ( fbx_records& out, const stock::list < int64_t >& values );

	void fbx_say ( fbx_records& out, const char* name, int32_t value );

	void fbx_say ( fbx_records& out, const char* name, double value );

	void fbx_say ( fbx_records& out, const char* name, const char* value );

	void fbx_say_list ( fbx_records& out, const char* name, const stock::list < double >& values );

	void fbx_say_list ( fbx_records& out, const char* name, const stock::list < float >& values );

	void fbx_say_list ( fbx_records& out, const char* name, const stock::list < int32_t >& values );

	void fbx_say_list ( fbx_records& out, const char* name, const stock::list < int64_t >& values );

	void fbx_property ( fbx_records& out, const char* name, const char* kind, const char* label, const char* flags );

	void fbx_property_whole ( fbx_records& out, const char* name, const char* kind, const char* label, int32_t value );

	void fbx_property_time ( fbx_records& out, const char* name, int64_t value );

	void fbx_property_real ( fbx_records& out, const char* name, const char* kind, const char* label, const char* flags, double value );

	void fbx_property_vector ( fbx_records& out, const char* name, const char* kind, const char* label, const char* flags, double x, double y, double z );

	void fbx_property_text ( fbx_records& out, const char* name, const char* kind, const char* label, const char* value );

}