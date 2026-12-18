#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	struct place {

		void* at = nullptr;

	};

	template < typename type >
	struct bare {

		typedef type kind;

	};

	template < typename type >
	struct bare < type& > {

		typedef type kind;

	};

	template < typename type >
	struct bare < type&& > {

		typedef type kind;

	};

	template < typename type >
	constexpr typename bare < type >::kind&& move ( type&& value ) {

		return static_cast < typename bare < type >::kind&& > ( value );

	}

	template < typename type >
	constexpr type&& forward ( typename bare < type >::kind& value ) {

		return static_cast < type&& > ( value );

	}

	template < typename type >
	constexpr type&& forward ( typename bare < type >::kind&& value ) {

		return static_cast < type&& > ( value );

	}

	template < typename type >
	constexpr void swap ( type& a, type& b ) {

		type held = move ( a );

		a = move ( b );
		b = move ( held );

	}

	template < typename type >
	constexpr type min ( type a, type b ) {

		return b < a ? b : a;

	}

	template < typename type >
	constexpr type max ( type a, type b ) {

		return a < b ? b : a;

	}

	template < typename type >
	constexpr type clamp ( type value, type least, type most ) {

		return value < least ? least : most < value ? most : value;

	}

	template < typename type, typename... parts >
	type* construct ( void* at, parts&&... given );

	template < typename type >
	void destruct ( type* at ) {

		at->~type ( );

	}

}

inline void* operator new ( size_t, stock::place where ) noexcept {

	return where.at;

}

inline void operator delete ( void*, stock::place ) noexcept {

}

template < typename type, typename... parts >
type* stock::construct ( void* at, parts&&... given ) {

	return new ( place { at } ) type ( forward < parts > ( given )... );

}