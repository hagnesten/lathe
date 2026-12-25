#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/formats/hdf/hdf.h"
#include "stock/strings/text/text.h"

#define OLDER_MOST 1073741824ll
#define OLDER_STEADY 1.0e301
#define OLDER_WIDE 8u
#define OLDER_OWN_NOTES 0xFF00000u
#define OLDER_TIMED 0x100u
#define OLDER_BOUNDED 0x200u

namespace models {

	struct older_form {

		stock::hdf_file from;
		stock::list < uint8_t > out;
		stock::table < uint64_t, uint64_t > laid;
		int32_t objects = 0;

	};

	struct older_property {

		stock::text name;
		uint32_t info = 0;
		uint32_t samples = 0;
		uint32_t first = 0;
		uint32_t last = 0;
		uint32_t timing = 0;

	};

	bool older_read ( const uint8_t* bytes, int64_t size, stock::list < uint8_t >& out, stock::text& why );

	void older_whole ( stock::list < uint8_t >& to, uint64_t value, int32_t width );

	bool older_data ( older_form& form, const uint8_t* bytes, int64_t size, bool keyed, uint64_t& place );

	bool older_group ( older_form& form, const stock::list < uint64_t >& parts, uint64_t& place );

	bool older_words ( older_form& form, const stock::hdf_object& in, const stock::text& name, stock::text& out );

	bool older_wholes ( older_form& form, const stock::hdf_value& in, stock::list < uint32_t >& out );

	bool older_real ( older_form& form, const stock::hdf_value& in, stock::list < double >& out );

	bool older_times ( older_form& form, const stock::hdf_object& in, uint64_t& place );

	bool older_object ( older_form& form, int64_t at, int32_t depth, stock::text& notes, uint64_t& place, bool& skipped );

	bool older_compound ( older_form& form, int64_t at, int32_t depth, uint64_t& place );

	bool older_facts ( older_form& form, const stock::hdf_object& in, const stock::hdf_value& value, older_property& out );

	bool older_samples ( older_form& form, const stock::hdf_object& in, const older_property& one, uint64_t& place );

	bool older_sample ( older_form& form, const stock::hdf_object& in, const stock::text& name, const older_property& one, int32_t& hint, uint64_t& place );

}