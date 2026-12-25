#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define HDF_WORK_MOST 1073741824ll
#define HDF_DATA_MOST 1073741824ll
#define HDF_DEEPEST 32
#define HDF_DIMENSIONS_MOST 32
#define HDF_FILTERS_MOST 32
#define HDF_SHRUNK_MOST 1100
#define HDF_NOWHERE -1ll

namespace stock {

	enum class hdf_kind : uint8_t {

		NONE,
		WHOLE,
		REAL,
		WORDS,
		OTHER

	};

	enum class hdf_layout : uint8_t {

		NONE,
		INSIDE,
		WHOLE,
		CHUNKS,
		OTHER

	};

	enum class hdf_filter : uint16_t {

		NONE,
		DEFLATE,
		SHUFFLE,
		CHECKSUM

	};

	struct hdf_file {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t base = 0;
		int64_t root = HDF_NOWHERE;
		int64_t work = 0;
		int32_t offsets = 8;
		int32_t lengths = 8;
		text why;

	};

	struct hdf_cursor {

		const uint8_t* bytes = nullptr;
		int64_t at = 0;
		int64_t end = 0;
		bool bad = false;

		uint64_t take ( int32_t width );

		void skip ( int64_t amount );

		bool sign ( const char* letters );

		int64_t left ( ) const;

	};

	struct hdf_type {

		hdf_kind kind = hdf_kind::NONE;
		int32_t size = 0;
		bool swapped = false;

	};

	struct hdf_space {

		int64_t count = 0;
		int32_t rank = 0;

	};

	struct hdf_value {

		text name;
		hdf_type type;
		hdf_space space;
		int64_t at = 0;
		int64_t order = -1;

	};

	struct hdf_link {

		text name;
		int64_t at = 0;
		int64_t order = -1;

	};

	struct hdf_object {

		list < hdf_value > values;
		list < hdf_link > links;
		list < hdf_filter > filters;
		hdf_type type;
		hdf_space space;
		hdf_layout layout = hdf_layout::NONE;
		int64_t at = HDF_NOWHERE;
		int64_t size = 0;
		int64_t chunk = 0;

	};

	struct hdf_span {

		int64_t at = 0;
		int64_t size = 0;

	};

	struct hdf_heap {

		int64_t root = HDF_NOWHERE;
		int64_t start = 0;
		int64_t direct_most = 0;
		int64_t managed_most = 0;
		int32_t width = 0;
		int32_t bits = 0;
		int32_t rows = 0;

	};

	struct hdf_tree {

		int32_t kind = 0;
		int32_t node = 0;
		int32_t record = 0;
		int32_t depth = 0;
		list < int64_t > most;
		list < int64_t > below;

	};

	struct hdf_groups {

		int64_t link_heap = HDF_NOWHERE;
		int64_t link_tree = HDF_NOWHERE;
		int64_t value_heap = HDF_NOWHERE;
		int64_t value_tree = HDF_NOWHERE;
		int64_t names = HDF_NOWHERE;
		int64_t letters = HDF_NOWHERE;

	};

	bool hdf_is ( const uint8_t* bytes, int64_t size );

	bool hdf_open ( const uint8_t* bytes, int64_t size, hdf_file& out );

	bool hdf_fail ( hdf_file& from, const char* why );

	bool hdf_spend ( hdf_file& from, int64_t amount );

	hdf_cursor hdf_at ( const hdf_file& from, int64_t at, int64_t size );

	int64_t hdf_address ( const hdf_file& from, hdf_cursor& in );

	int32_t hdf_width_of ( uint64_t most );

	int32_t hdf_log ( int64_t value );

	bool hdf_read ( hdf_file& from, int64_t at, hdf_object& out );

	bool hdf_block ( hdf_file& from, const hdf_span& span, bool newer, bool ordered, list < hdf_span >& blocks, hdf_groups& groups, hdf_object& out );

	bool hdf_message ( hdf_file& from, int32_t kind, bool shared, bool newer, int64_t order, hdf_cursor in, list < hdf_span >& blocks, hdf_groups& groups, hdf_object& out );

	bool hdf_message_space ( const hdf_file& from, hdf_cursor in, hdf_space& out );

	bool hdf_message_type ( hdf_cursor in, hdf_type& out );

	bool hdf_message_link ( hdf_file& from, hdf_cursor in, int64_t order, hdf_object& out );

	bool hdf_message_value ( hdf_file& from, hdf_cursor in, int64_t order, hdf_object& out );

	bool hdf_message_layout ( hdf_file& from, hdf_cursor in, hdf_object& out );

	bool hdf_message_filters ( hdf_file& from, hdf_cursor in, hdf_object& out );

	bool hdf_names ( hdf_file& from, int64_t tree, int64_t letters, int64_t letters_size, int32_t depth, hdf_object& out );

	bool hdf_names_leaf ( hdf_file& from, int64_t at, int64_t letters, int64_t letters_size, hdf_object& out );

	bool hdf_dense ( hdf_file& from, int64_t heap, int64_t tree, bool links, hdf_object& out );

	bool hdf_heap_open ( hdf_file& from, int64_t at, hdf_heap& out );

	bool hdf_heap_find ( hdf_file& from, const hdf_heap& heap, hdf_cursor id, hdf_span& out );

	bool hdf_tree_open ( hdf_file& from, int64_t at, hdf_tree& out, list < int64_t >& records );

	bool hdf_tree_node ( hdf_file& from, const hdf_tree& tree, int64_t at, int64_t count, int32_t depth, list < int64_t >& records );

	bool hdf_load ( hdf_file& from, const hdf_object& in, list < uint8_t >& out );

	bool hdf_load_chunks ( hdf_file& from, const hdf_object& in, int64_t node, int32_t depth, list < uint8_t >& out );

	bool hdf_unfilter ( const hdf_object& in, uint32_t left_out, int64_t most, list < uint8_t >& data );

	bool hdf_value_load ( hdf_file& from, const hdf_value& in, list < uint8_t >& out );

	void hdf_turn ( const hdf_type& type, list < uint8_t >& data );

	int32_t hdf_find_value ( const hdf_object& in, const char* name, int32_t from = 0 );

	int32_t hdf_find_link ( const hdf_object& in, const char* name, int32_t from = 0 );

	bool hdf_before_value ( const hdf_value& a, const hdf_value& b );

	bool hdf_before_link ( const hdf_link& a, const hdf_link& b );

}