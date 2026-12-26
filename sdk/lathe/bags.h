#pragma once

#include "basics.h"

#define LATHE_BAG_SLOTS 40

namespace lathe {

	struct name_key {

		uint32_t key = 0;

		constexpr name_key ( const char* name ) : key ( name && name [ 0 ] ? event_key ( name ) : 0 ) {

		}

		constexpr name_key ( uint32_t made ) : key ( made ) {

		}

	};

	template < typename list >
	auto find_kind ( const list& rows, name_key what ) {

		auto found = rows.begin ( );

		for ( int32_t i = 0; i < rows.count ( ) && what.key != 0; i++, ++found )
			if ( event_key ( rows.key ( found ) ) == what.key )
				return found;

		found = nullptr;

		return found;

	}

	struct bag_slot {

		uint32_t what = 0;
		int32_t count = 0;
		float worn = 0.0f;
		uint32_t mark = 0;

		bool empty ( ) const {

			return what == 0 || count <= 0;

		}

	};

	struct bag {

		int32_t size = 24;
		int32_t held = 0;
		bag_slot slots [ LATHE_BAG_SLOTS ] = { };

		int32_t most ( ) const {

			return size < 0 ? 0 : size > LATHE_BAG_SLOTS ? LATHE_BAG_SLOTS : size;

		}

		int32_t find ( name_key what ) const {

			for ( int32_t i = 0; i < most ( ); i++ )
				if ( !slots [ i ].empty ( ) && slots [ i ].what == what.key )
					return i;

			return -1;

		}

		int32_t count ( name_key what ) const {

			int32_t total = 0;

			for ( int32_t i = 0; i < most ( ); i++ )
				total += !slots [ i ].empty ( ) && slots [ i ].what == what.key ? slots [ i ].count : 0;

			return total;

		}

		bool has ( name_key what, int32_t amount = 1 ) const {

			return count ( what ) >= amount;

		}

		int32_t room ( name_key what, int32_t stack = 99 ) const {

			int32_t total = 0;
			int32_t each = stack < 1 ? 1 : stack;

			for ( int32_t i = 0; i < most ( ); i++ ) {

				if ( slots [ i ].empty ( ) )
					total += each;
				else if ( slots [ i ].what == what.key && slots [ i ].worn == 0.0f && slots [ i ].count < each )
					total += each - slots [ i ].count;

			}

			return total;

		}

		int32_t add ( name_key what, int32_t amount = 1, int32_t stack = 99, float worn = 0.0f ) {

			int32_t each = stack < 1 ? 1 : stack;
			int32_t left = what.key == 0 || amount < 0 ? 0 : amount;

			for ( int32_t round = worn == 0.0f ? 0 : 1; round < 2; round++ ) {

				for ( int32_t i = 0; i < most ( ) && left > 0; i++ ) {

					bag_slot& one = slots [ i ];
					bool fits = round == 0 ? !one.empty ( ) && one.what == what.key && one.worn == 0.0f && one.count < each : one.empty ( );

					if ( !fits )
						continue;

					int32_t before = one.empty ( ) ? 0 : one.count;
					int32_t put = left < each - before ? left : each - before;

					if ( before == 0 )
						one = { what.key, 0, worn, 0 };

					one.count = before + put;
					left -= put;

				}

			}

			return left;

		}

		bool take ( name_key what, int32_t amount = 1 ) {

			int32_t left = amount;

			if ( amount <= 0 || !has ( what, amount ) )
				return false;

			for ( int32_t i = most ( ) - 1; i >= 0 && left > 0; i-- ) {

				if ( slots [ i ].empty ( ) || slots [ i ].what != what.key )
					continue;

				int32_t part = left < slots [ i ].count ? left : slots [ i ].count;

				left -= part;
				drop ( i, part );

			}

			return true;

		}

		bag_slot drop ( int32_t slot, int32_t amount = 2147483647 ) {

			bag_slot out;

			if ( slot < 0 || slot >= LATHE_BAG_SLOTS || amount <= 0 || slots [ slot ].empty ( ) )
				return out;

			out = slots [ slot ];
			out.count = amount < out.count ? amount : out.count;
			slots [ slot ].count -= out.count;

			if ( slots [ slot ].count <= 0 )
				slots [ slot ] = bag_slot ( );

			return out;

		}

		bool move ( int32_t from, int32_t to, int32_t stack = 99, int32_t amount = 2147483647 ) {

			if ( from == to || from < 0 || to < 0 || from >= most ( ) || to >= most ( ) || slots [ from ].empty ( ) || amount <= 0 )
				return false;

			bag_slot& a = slots [ from ];
			bag_slot& b = slots [ to ];
			int32_t part = amount < a.count ? amount : a.count;

			if ( b.empty ( ) || ( b.what == a.what && a.worn == b.worn && b.count < stack ) ) {

				int32_t before = b.empty ( ) ? 0 : b.count;
				int32_t fits = before == 0 ? part : part < stack - before ? part : stack - before;

				if ( before == 0 )
					b = { a.what, 0, a.worn, fits == a.count ? a.mark : 0 };

				b.count = before + fits;
				drop ( from, fits );

				return true;

			}

			if ( part < a.count )
				return false;

			bag_slot kept = a;

			a = b;
			b = kept;

			return true;

		}

		template < typename list >
		float weight ( const list& rows ) const {

			float total = 0.0f;

			for ( int32_t i = 0; i < most ( ); i++ ) {

				auto kind = slots [ i ].empty ( ) ? rows.end ( ) : find_kind ( rows, slots [ i ].what );

				if ( !slots [ i ].empty ( ) && kind )
					total += kind->weight * static_cast < float > ( slots [ i ].count );

			}

			return total;

		}

	};

	struct pickup {

		text item;
		int32_t count = 1;
		int32_t stack = 99;
		float again = 0.0f;
		float left = 0.0f;
		bool touch = true;
		bool spare [ 3 ] = { };
		int32_t whole = 0;

		bool there ( ) const {

			return count > 0 && !( left > 0.0f );

		}

	};

}