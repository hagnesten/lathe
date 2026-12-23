#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define COMPARING_NAME "name.value "

namespace workshop {

	struct compared_part {

		stock::text type;
		stock::text lines;

	};

	struct compared_entity {

		uint64_t id = 0;
		stock::text name;
		stock::text whole;
		int64_t order = 0;
		stock::list < compared_part > parts;

	};

	enum class compared_change : uint8_t {

		ADDED,
		REMOVED,
		CHANGED

	};

	struct compared_difference {

		uint64_t id = 0;
		stock::text name;
		compared_change change = compared_change::CHANGED;
		stock::text type;
		stock::text before;
		stock::text after;

	};

	void comparing_split ( const char* letters, int32_t size, stock::list < compared_entity >& out );

	void comparing_line ( const char* letters, int32_t size, int32_t& last, stock::list < compared_entity >& out );

	int32_t comparing_entity_for ( stock::list < compared_entity >& in, uint64_t id );

	int32_t comparing_part_for ( compared_entity& one, const stock::text& type );

	void comparing_append ( stock::text& lines, const stock::text& line );

	void comparing_name ( const stock::text& value, stock::text& out );

	int32_t comparing_find ( const stock::list < compared_entity >& in, uint64_t id );

	int32_t comparing_part ( const compared_entity& one, const char* type );

	void comparing_scenes ( const stock::list < compared_entity >& before, const stock::list < compared_entity >& after, stock::list < compared_difference >& out );

	void comparing_entity ( const compared_entity& before, const compared_entity& after, stock::list < compared_difference >& out );

	void comparing_tops ( const stock::list < compared_entity >& in, const stock::list < compared_entity >& other, stock::list < int32_t >& out );

	void comparing_moved ( const stock::list < compared_entity >& before, const stock::list < compared_entity >& after, stock::list < compared_difference >& out );

	stock::text comparing_place ( const stock::list < compared_entity >& in, const stock::list < int32_t >& tops, int32_t at );

	stock::text comparing_only ( const stock::text& lines, const stock::text& other );

	const char* comparing_change_name ( compared_change change );

}