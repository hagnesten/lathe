#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	int32_t length ( const char* letters );

	bool equal ( const char* a, const char* b );

	bool starts ( const char* letters, const char* head );

	char lower ( char letter );

	char upper ( char letter );

	bool contains_folded ( const char* letters, const char* part );

	bool equal_folded ( const char* a, const char* b );

	struct text {

		char* letters = nullptr;
		int32_t used = 0;

		text ( ) = default;

		text ( const char* from );

		text ( const char* from, int32_t amount );

		text ( const text& other );

		text ( text&& other );

		~text ( );

		text& operator = ( const text& other );

		text& operator = ( text&& other );

		const char* get ( ) const;

		int32_t size ( ) const;

		bool empty ( ) const;

		char operator [ ] ( int32_t at ) const;

		bool operator == ( const text& other ) const;

		bool operator == ( const char* other ) const;

		bool operator != ( const text& other ) const;

		bool operator != ( const char* other ) const;

		bool operator < ( const text& other ) const;

		bool starts ( const char* head ) const;

		bool ends ( const char* tail ) const;

		int32_t find ( const char* part, int32_t from = 0 ) const;

		int32_t find_last ( char letter ) const;

		text part ( int32_t from, int32_t amount ) const;

		void set ( const char* from, int32_t amount );

	};

}