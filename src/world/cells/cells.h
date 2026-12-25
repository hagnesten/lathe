#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/memory/bytes/bytes.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "world/resources/resources.h"
#include "world/links/hierarchy/hierarchy.h"

namespace world {

	template < typename part >
	bool cells_read ( const world& in, entity one, int32_t type, part& out ) {

		const uint8_t* cell = type >= 0 ? world_read ( in, one, type ) : nullptr;

		if ( !cell )
			return false;

		stock::bytes_copy ( &out, cell, sizeof ( part ) );

		return true;

	}

	template < typename part >
	bool cells_write ( world& in, entity one, int32_t type, const part& from ) {

		uint8_t* cell = type >= 0 ? world_write ( in, one, type ) : nullptr;

		if ( !cell )
			return false;

		stock::bytes_copy ( cell, &from, sizeof ( part ) );

		return true;

	}

	template < typename part >
	part* cells_edit ( world& in, entity one, int32_t type ) {

		return type >= 0 ? reinterpret_cast < part* > ( world_write ( in, one, type ) ) : nullptr;

	}

	template < typename part >
	bool cells_put ( world& in, entity one, int32_t type, const part& from ) {

		uint8_t* cell = type >= 0 ? world_write ( in, one, type ) : nullptr;

		if ( !cell && type >= 0 )
			cell = world_add ( in, one, type );

		if ( !cell )
			return false;

		stock::bytes_copy ( cell, &from, sizeof ( part ) );

		return true;

	}

	template < typename part >
	bool cells_resource ( const world& in, int32_t type, part& out ) {

		const uint8_t* cell = type >= 0 ? resource_read ( in, type ) : nullptr;

		if ( !cell )
			return false;

		stock::bytes_copy ( &out, cell, sizeof ( part ) );

		return true;

	}

	template < typename part >
	bool cells_resource_put ( world& in, int32_t type, const part& from ) {

		uint8_t* cell = type >= 0 ? resource_add ( in, type ) : nullptr;

		if ( !cell )
			return false;

		stock::bytes_copy ( cell, &from, sizeof ( part ) );

		return true;

	}

	template < typename handle >
	store_handle cells_handle ( const handle& of ) {

		return { of.slot, of.generation };

	}

	template < typename handle >
	void cells_hold ( handle& into, store_handle from ) {

		into.slot = from.slot;
		into.generation = from.generation;

	}

	inline const char* cells_text ( const world& in, const lathe::text& of ) {

		const char* letters = store_text ( in.data, cells_handle ( of ) );

		return letters ? letters : "";

	}

	inline entity cells_link ( const world& in, const lathe::entity& of ) {

		return world_link ( in, { of.index, of.generation } );

	}

	inline lathe::entity cells_entity ( entity of ) {

		lathe::entity made;

		made.index = of.index;
		made.generation = of.generation;

		return made;

	}

}