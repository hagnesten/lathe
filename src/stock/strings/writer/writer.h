#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace stock {

	struct writer {

		list < char > letters;

		writer& add ( const char* from );

		writer& add ( const char* from, int32_t amount );

		writer& add ( const text& from );

		writer& letter ( char one );

		writer& repeat ( char one, int32_t times );

		writer& number ( int64_t value );

		writer& natural ( uint64_t value );

		writer& padded ( int64_t value, int32_t width, char fill );

		writer& hex ( uint64_t value, int32_t digits );

		writer& fixed ( double value, int32_t decimals );

		writer& real ( double value );

		writer& real ( float value );

		writer& code ( uint32_t point );

		writer& bytes ( int64_t count );

		writer& duration ( double seconds );

		const char* get ( ) const;

		int32_t size ( ) const;

		bool empty ( ) const;

		void clear ( );

		void seal ( );

		text take ( ) const;

	};

}