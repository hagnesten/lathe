#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/types/types.h"

#define ROWS_FIELD( type, member, ... ) rows_field < decltype ( type::member ) > ( #member, __builtin_offsetof ( type, member ), { __VA_ARGS__ } )
#define ROWS_TYPE( type, slot, ... ) rows_type < type > ( #slot, &type_registry::slot, { __VA_ARGS__ } )

namespace world {

	typedef int32_t type_registry::* type_slot;

	struct row_shape {

		field_kind kind = field_kind::RECORD;
		type_slot record = nullptr;
		int32_t count = 1;
		field_kind item = field_kind::BUFFER;
		type_slot item_record = nullptr;

	};

	struct row_words {

		const char* const* words = nullptr;
		int32_t count = 0;

	};

	struct field_options {

		row_words names;
		bool color = false;
		int32_t asset = TYPES_ASSET_NONE;
		field_layers layers = field_layers::NONE;
		uint8_t replicate = TYPES_REPLICATE_FOLLOW;
		float step = 0.0f;
		double least = 0.0;
		double most = 0.0;
		const char* tip = "";
		uint32_t shown_for = 0;
		int32_t boxes = 0;
		bool spare = false;
		bool hidden = false;

	};

	struct field_row {

		const char* name = "";
		int32_t offset = 0;
		int32_t size = 0;
		row_shape shape;
		field_options options;

	};

	struct type_options {

		type_role role = type_role::COMPONENT;
		type_clock clock = type_clock::TICK;
		bool replicated = false;
		bool inner = false;
		bool waits = false;
		uint8_t flow = TYPES_FLOW_NONE;

	};

	struct type_row {

		const char* name = "";
		type_slot slot = nullptr;
		int32_t size = 0;
		int32_t align = 1;
		const field_row* fields = nullptr;
		int32_t count = 0;
		const void* fresh = nullptr;
		type_options options;

	};

	struct row_anything {

		template < typename type >
		constexpr operator type ( ) const;

	};

	template < typename type, type... at >
	struct row_indices {

	};

	template < typename type >
	inline constexpr row_shape rows_shape = { };

	template < >
	inline constexpr row_shape rows_shape < bool > = { field_kind::BOOLEAN };

	template < >
	inline constexpr row_shape rows_shape < int32_t > = { field_kind::INT32 };

	template < >
	inline constexpr row_shape rows_shape < int64_t > = { field_kind::INT64 };

	template < >
	inline constexpr row_shape rows_shape < uint32_t > = { field_kind::UINT32 };

	template < >
	inline constexpr row_shape rows_shape < uint64_t > = { field_kind::UINT64 };

	template < >
	inline constexpr row_shape rows_shape < float > = { field_kind::FLOAT32 };

	template < >
	inline constexpr row_shape rows_shape < double > = { field_kind::FLOAT64 };

	template < >
	inline constexpr row_shape rows_shape < lathe::entity > = { field_kind::ENTITY };

	template < >
	inline constexpr row_shape rows_shape < lathe::text > = { field_kind::TEXT };

	template < >
	inline constexpr row_shape rows_shape < lathe::vector2 > = { field_kind::RECORD, &type_registry::vector2 };

	template < >
	inline constexpr row_shape rows_shape < lathe::vector3 > = { field_kind::RECORD, &type_registry::vector3 };

	template < >
	inline constexpr row_shape rows_shape < lathe::vector4 > = { field_kind::RECORD, &type_registry::vector4 };

	template < >
	inline constexpr row_shape rows_shape < lathe::quaternion > = { field_kind::RECORD, &type_registry::quaternion };

	template < >
	inline constexpr row_shape rows_shape < lathe::vector2d > = { field_kind::RECORD, &type_registry::vector2d };

	template < >
	inline constexpr row_shape rows_shape < lathe::vector3d > = { field_kind::RECORD, &type_registry::vector3d };

	template < >
	inline constexpr row_shape rows_shape < lathe::gradient > = { field_kind::RECORD, &type_registry::gradient };

	template < >
	inline constexpr row_shape rows_shape < lathe::curve > = { field_kind::RECORD, &type_registry::curve };

	template < >
	inline constexpr row_shape rows_shape < lathe::input_event > = { field_kind::RECORD, &type_registry::input_event };

	template < >
	inline constexpr row_shape rows_shape < lathe::walker_order > = { field_kind::RECORD, &type_registry::walker_order };

	template < >
	inline constexpr row_shape rows_shape < lathe::input > = { field_kind::RECORD, &type_registry::input };

	template < >
	inline constexpr row_shape rows_shape < lathe::input_mark > = { field_kind::RECORD, &type_registry::input_mark };

	template < >
	inline constexpr row_shape rows_shape < lathe::attack_rule > = { field_kind::RECORD, &type_registry::attack_rule };

	template < >
	inline constexpr row_shape rows_shape < lathe::nav_leap > = { field_kind::RECORD, &type_registry::nav_leap };

	template < >
	inline constexpr row_shape rows_shape < lathe::sensed > = { field_kind::RECORD, &type_registry::sensed };

	template < >
	inline constexpr row_shape rows_shape < lathe::bag_slot > = { field_kind::RECORD, &type_registry::bag_slot };

	template < >
	inline constexpr row_shape rows_shape < lathe::stat > = { field_kind::RECORD, &type_registry::stat };

	template < >
	inline constexpr row_shape rows_shape < lathe::effect > = { field_kind::RECORD, &type_registry::effect };

	template < >
	inline constexpr row_shape rows_shape < lathe::ability > = { field_kind::RECORD, &type_registry::ability };

	template < >
	inline constexpr row_shape rows_shape < lathe::quest > = { field_kind::RECORD, &type_registry::quest };

	template < typename type >
	inline constexpr row_shape rows_shape < lathe::buffer < type > > = { field_kind::BUFFER, nullptr, 1, rows_shape < type >.record || rows_shape < type >.kind != field_kind::RECORD ? rows_shape < type >.kind : field_kind::BUFFER, rows_shape < type >.record };

	template < typename type, int32_t count >
	inline constexpr row_shape rows_shape < type [ count ] > = { rows_shape < type >.kind, rows_shape < type >.record, count, rows_shape < type >.item, rows_shape < type >.item_record };

	template < typename type >
	extern const field_row rows_fields [ ];

	template < typename kind >
	extern const char* const rows_words [ ];

	template < typename type >
	inline constexpr type rows_fresh = { };

	template < typename type >
	consteval field_row rows_field ( const char* name, int32_t offset, field_options options ) {

		constexpr row_shape shape = rows_shape < type >;

		static_assert ( shape.kind != field_kind::RECORD || shape.record, "this member's type has no field kind: add it to rows_shape" );

		return { name, offset, static_cast < int32_t > ( sizeof ( type ) ), shape, options };

	}

	template < typename type, int32_t... at >
	consteval bool rows_takes ( row_indices < int32_t, at... > ) {

		return requires { type { ( static_cast < void > ( at ), row_anything ( ) )... }; };

	}

	template < typename type >
	consteval int32_t rows_elements ( ) {

		int32_t elements = 0;

		for ( const field_row& field : rows_fields < type > )
			elements += field.shape.count;

		return elements;

	}

	template < typename type >
	consteval bool rows_ordered ( ) {

		int32_t end = 0;

		for ( const field_row& field : rows_fields < type > ) {

			if ( field.offset < end )
				return false;

			end = field.offset + field.size;

		}

		return true;

	}

	constexpr bool rows_handle ( const field_row& field ) {

		return field.shape.kind == field_kind::ENTITY || field.shape.kind == field_kind::TEXT || field.shape.kind == field_kind::BUFFER;

	}

	template < typename type >
	consteval int32_t rows_align ( ) {

		int32_t align = static_cast < int32_t > ( alignof ( type ) );

		for ( const field_row& field : rows_fields < type > )
			if ( rows_handle ( field ) )
				align = 8;

		return align;

	}

	template < typename type >
	consteval bool rows_settled ( ) {

		for ( const field_row& field : rows_fields < type > )
			if ( rows_handle ( field ) && field.offset % 8 != 0 )
				return false;

		return sizeof ( type ) % rows_align < type > ( ) == 0;

	}

	template < typename type >
	consteval type_row rows_type ( const char* name, type_slot slot, type_options options ) {

		if constexpr ( __is_empty ( type ) ) {

			return { name, slot, 0, 1, nullptr, 0, nullptr, options };

		} else {

			constexpr int32_t elements = rows_elements < type > ( );

			static_assert ( rows_ordered < type > ( ), "the rows of this type are not in the order of its members" );
			static_assert ( !rows_takes < type > ( __make_integer_seq < row_indices, int32_t, elements + 1 > ( ) ), "a member of this type has no row" );
			static_assert ( rows_settled < type > ( ), "entities, texts and buffers sit at multiples of eight, and so must the size of a type that holds them: add a spare member" );

			return { name, slot, static_cast < int32_t > ( sizeof ( type ) ), rows_align < type > ( ), rows_fields < type >, static_cast < int32_t > ( sizeof ( rows_fields < type > ) / sizeof ( field_row ) ), &rows_fresh < type >, options };

		}

	}

	template < typename kind, kind value >
	consteval bool rows_spells ( const char* word ) {

		const char* text = __PRETTY_FUNCTION__;
		int32_t end = static_cast < int32_t > ( __builtin_strlen ( text ) ) - 1;
		int32_t size = static_cast < int32_t > ( __builtin_strlen ( word ) );

		if ( end < size + 1 || text [ end - size - 1 ] != '_' )
			return false;

		for ( int32_t i = 0; i < size; i++ )
			if ( text [ end - size + i ] != ( word [ i ] >= 'a' && word [ i ] <= 'z' ? word [ i ] - 'a' + 'A' : word [ i ] ) )
				return false;

		return true;

	}

	template < typename kind, kind value >
	consteval bool rows_declares ( ) {

		const char* text = __PRETTY_FUNCTION__;

		for ( int32_t i = static_cast < int32_t > ( __builtin_strlen ( text ) ) - 1; i > 0; i-- )
			if ( text [ i ] == '=' )
				return text [ i + 2 ] != '(';

		return false;

	}

	template < typename kind, int32_t... at >
	consteval bool rows_named ( row_indices < int32_t, at... > ) {

		return ( rows_spells < kind, static_cast < kind > ( at ) > ( rows_words < kind > [ at ] ) && ... );

	}

	template < typename kind >
	consteval row_words rows_names ( ) {

		constexpr int32_t count = static_cast < int32_t > ( sizeof ( rows_words < kind > ) / sizeof ( const char* ) );

		static_assert ( rows_named < kind > ( __make_integer_seq < row_indices, int32_t, count > ( ) ), "the words of this enum are not its values' names, in order from zero" );
		static_assert ( !rows_declares < kind, static_cast < kind > ( count ) > ( ), "a value of this enum has no word" );

		return { rows_words < kind >, count };

	}

}