#pragma once

#include "basics.h"

namespace lathe {

	enum class asset_state : uint32_t {

		ABSENT,
		LOADING,
		READY,
		MISSING

	};

	enum class part_state : uint32_t {

		ABSENT,
		COMING,
		READY,
		FAILED

	};

	enum class part_verb : uint32_t {

		STATE,
		FETCH,
		STOP,
		SIZE,
		GOT

	};

	enum class asset_verb : uint32_t {

		STATE,
		LOAD,
		DROP,
		LEFT

	};

	struct asset {

		uint64_t key = 0;

		bool valid ( ) const {

			return key != 0;

		}

		bool operator == ( const asset& other ) const {

			return key == other.key;

		}

	};

	template < typename type >
	struct buffer {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	template < typename kind, typename held >
	struct map_entry {

		kind key { };
		held value { };

	};

	template < typename type >
	struct map_given {

		using plain = type;

	};

	template < typename kind, typename held >
	struct map {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	template < typename kind >
	bool map_before ( const kind& a, const kind& b ) {

		return a < b;

	}

	inline bool map_before ( const entity& a, const entity& b ) {

		return a.index != b.index ? a.index < b.index : a.generation < b.generation;

	}

	inline bool map_before ( const asset& a, const asset& b ) {

		return a.key < b.key;

	}

	struct chunk_view {

		int32_t count = 0;
		const entity* ids = nullptr;
		void* arrays [ LATHE_QUERY_TERMS ] = { };

	};

	struct row_value {

		double number = 0.0;
		const char* words = "";
		asset file;

	};

}