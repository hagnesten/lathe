#pragma once

#include "basics.h"
#include "graphics.h"

namespace lathe {

	enum class report_level : uint8_t {

		DETAIL,
		NOTE,
		WARNING,
		FAULT

	};

	enum class report_kind : uint8_t {

		NOTHING,
		SWITCH,
		WHOLE,
		NATURAL,
		SINGLE,
		NUMBER,
		WORDS,
		TEXT,
		ENTITY,
		PLACE

	};

	struct report_spot {

		const char* words = "";
		const char* file = "";
		int32_t line = 0;

		report_spot ( ) = default;

		report_spot ( const char* said, const char* from = __builtin_FILE ( ), int32_t at = __builtin_LINE ( ) ) : words ( said ), file ( from ), line ( at ) {

		}

	};

	struct report_value {

		report_kind kind = report_kind::NOTHING;
		int32_t count = 0;
		int64_t whole = 0;
		double number = 0.0;
		const char* words = nullptr;
		text kept;
		entity which;
		double place [ 4 ] = { 0.0, 0.0, 0.0, 0.0 };

		report_value ( ) = default;

		report_value ( bool value ) : kind ( report_kind::SWITCH ), whole ( value ? 1 : 0 ) {

		}

		report_value ( int32_t value ) : kind ( report_kind::WHOLE ), whole ( value ) {

		}

		report_value ( uint32_t value ) : kind ( report_kind::WHOLE ), whole ( value ) {

		}

		report_value ( int64_t value ) : kind ( report_kind::WHOLE ), whole ( value ) {

		}

		report_value ( uint64_t value ) : kind ( report_kind::NATURAL ), whole ( static_cast < int64_t > ( value ) ) {

		}

		report_value ( float value ) : kind ( report_kind::SINGLE ), number ( static_cast < double > ( value ) ) {

		}

		report_value ( double value ) : kind ( report_kind::NUMBER ), number ( value ) {

		}

		report_value ( const char* value ) : kind ( report_kind::WORDS ), words ( value ) {

		}

		report_value ( const text& value ) : kind ( report_kind::TEXT ), kept ( value ) {

		}

		report_value ( entity value ) : kind ( report_kind::ENTITY ), which ( value ) {

		}

		report_value ( const vector2& value ) : kind ( report_kind::PLACE ), count ( 2 ), place { static_cast < double > ( value.x ), static_cast < double > ( value.y ), 0.0 } {

		}

		report_value ( const vector3& value ) : kind ( report_kind::PLACE ), count ( 3 ), place { static_cast < double > ( value.x ), static_cast < double > ( value.y ), static_cast < double > ( value.z ) } {

		}

		report_value ( const vector2d& value ) : kind ( report_kind::PLACE ), count ( 2 ), place { value.x, value.y, 0.0 } {

		}

		report_value ( const vector3d& value ) : kind ( report_kind::PLACE ), count ( 3 ), place { value.x, value.y, value.z } {

		}

		report_value ( const vector4& value ) : kind ( report_kind::PLACE ), count ( 4 ), place { static_cast < double > ( value.x ), static_cast < double > ( value.y ), static_cast < double > ( value.z ), static_cast < double > ( value.w ) } {

		}

		report_value ( const quaternion& value ) : kind ( report_kind::PLACE ), count ( 4 ), place { static_cast < double > ( value.x ), static_cast < double > ( value.y ), static_cast < double > ( value.z ), static_cast < double > ( value.w ) } {

		}

	};

}