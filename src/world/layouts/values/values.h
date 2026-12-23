#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::vector2 > [ ] = {

		ROWS_FIELD ( lathe::vector2, x ),
		ROWS_FIELD ( lathe::vector2, y )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::vector3 > [ ] = {

		ROWS_FIELD ( lathe::vector3, x ),
		ROWS_FIELD ( lathe::vector3, y ),
		ROWS_FIELD ( lathe::vector3, z )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::vector4 > [ ] = {

		ROWS_FIELD ( lathe::vector4, x ),
		ROWS_FIELD ( lathe::vector4, y ),
		ROWS_FIELD ( lathe::vector4, z ),
		ROWS_FIELD ( lathe::vector4, w )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quaternion > [ ] = {

		ROWS_FIELD ( lathe::quaternion, x ),
		ROWS_FIELD ( lathe::quaternion, y ),
		ROWS_FIELD ( lathe::quaternion, z ),
		ROWS_FIELD ( lathe::quaternion, w )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::vector2d > [ ] = {

		ROWS_FIELD ( lathe::vector2d, x ),
		ROWS_FIELD ( lathe::vector2d, y )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::vector3d > [ ] = {

		ROWS_FIELD ( lathe::vector3d, x ),
		ROWS_FIELD ( lathe::vector3d, y ),
		ROWS_FIELD ( lathe::vector3d, z )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::gradient > [ ] = {

		ROWS_FIELD ( lathe::gradient, keys ),
		ROWS_FIELD ( lathe::gradient, at ),
		ROWS_FIELD ( lathe::gradient, colors )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::curve > [ ] = {

		ROWS_FIELD ( lathe::curve, keys ),
		ROWS_FIELD ( lathe::curve, at ),
		ROWS_FIELD ( lathe::curve, level )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::input_event > [ ] = {

		ROWS_FIELD ( lathe::input_event, action ),
		ROWS_FIELD ( lathe::input_event, down ),
		ROWS_FIELD ( lathe::input_event, fraction ),
		ROWS_FIELD ( lathe::input_event, move ),
		ROWS_FIELD ( lathe::input_event, aim )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::input_mark > [ ] = {

		ROWS_FIELD ( lathe::input_mark, ago ),
		ROWS_FIELD ( lathe::input_mark, pressed ),
		ROWS_FIELD ( lathe::input_mark, way )

	};

}