#pragma once

#include "basics.h"
#include "saves.h"
#include "storage.h"

#define LATHE_AWARD_NAME 64
#define LATHE_BOARD_ROWS 50
#define LATHE_BOARD_WHO 64

namespace lathe {

	struct award {

		const char* name = "";
		const char* title = "";
		const char* about = "";
		float goal = 1.0f;
		bool secret = false;

	};

	struct board_row {

		double value = 0.0;
		const char* who = "";

	};

	struct award_name {

		char letters [ LATHE_AWARD_NAME + 1 ] = { };
		int32_t size = 0;

		award_name ( const char* before, const char* name, int32_t number = -1 ) {

			add ( before );
			add ( name );

			if ( number < 0 )
				return;

			const char digits [ 4 ] = { '.', static_cast < char > ( '0' + number / 10 % 10 ), static_cast < char > ( '0' + number % 10 ), 0 };

			add ( digits );

		}

		void add ( const char* words ) {

			for ( int32_t i = 0; words && words [ i ] && size < LATHE_AWARD_NAME; i++ )
				letters [ size++ ] = words [ i ];

			letters [ size ] = 0;

		}

	};

	struct awards {

		choices kept;

		float reached ( const award& one ) const {

			return kept.number ( award_name ( "award.", one.name ).letters );

		}

		float share ( const award& one ) const {

			float part = one.goal > 0.0f ? reached ( one ) / one.goal : 0.0f;

			return part < 0.0f ? 0.0f : part > 1.0f ? 1.0f : part;

		}

		bool has ( const award& one ) const {

			return kept.on ( award_name ( "award-won.", one.name ).letters );

		}

		bool reach ( const award& one, float value ) const {

			if ( has ( one ) || !( value > reached ( one ) ) )
				return false;

			kept.set_number ( award_name ( "award.", one.name ).letters, value );

			if ( value < one.goal )
				return false;

			return kept.turn ( award_name ( "award-won.", one.name ).letters, true );

		}

		bool add ( const award& one, float amount = 1.0f ) const {

			return amount > 0.0f && reach ( one, reached ( one ) + amount );

		}

		bool give ( const award& one ) const {

			return reach ( one, one.goal > 0.0f ? one.goal : 1.0f );

		}

		void forget ( const award& one ) const {

			kept.drop ( award_name ( "award.", one.name ).letters );
			kept.drop ( award_name ( "award-won.", one.name ).letters );

		}

		template < int32_t count >
		int32_t won ( const award ( &list ) [ count ] ) const {

			int32_t total = 0;

			for ( const award& one : list )
				total += has ( one ) ? 1 : 0;

			return total;

		}

	};

	struct board {

		choices kept;
		const char* name = "";
		bool lowest = false;
		int32_t rows = 10;

		int32_t most ( ) const {

			return rows < 1 ? 1 : rows > LATHE_BOARD_ROWS ? LATHE_BOARD_ROWS : rows;

		}

		int32_t count ( ) const {

			int32_t held = kept.whole ( award_name ( "board.", name ).letters );

			return held < 0 ? 0 : held > most ( ) ? most ( ) : held;

		}

		board_row row ( int32_t place ) const {

			board_row out;

			if ( place < 0 || place >= count ( ) )
				return out;

			kept.ask ( choice_act::NUMBER, award_name ( "board.", name, place ).letters, &out.value, nullptr );
			out.who = kept.words ( award_name ( "board-who.", name, place ).letters );

			return out;

		}

		int32_t place_of ( double value ) const {

			int32_t held = count ( );
			int32_t place = 0;

			if ( value != value )
				return -1;

			while ( place < held && ( lowest ? row ( place ).value <= value : row ( place ).value >= value ) )
				place++;

			return place < most ( ) ? place : -1;

		}

		int32_t add ( double value, const char* who = "" ) const {

			int32_t place = place_of ( value );
			int32_t held = count ( );

			if ( place < 0 )
				return -1;

			int32_t last = held < most ( ) ? held : most ( ) - 1;

			for ( int32_t i = last; i > place; i-- ) {

				board_row moved = row ( i - 1 );

				put ( i, moved.value, moved.who );

			}

			put ( place, value, who );
			kept.set_whole ( award_name ( "board.", name ).letters, held < most ( ) ? held + 1 : held );

			return place;

		}

		void put ( int32_t place, double value, const char* who ) const {

			char copied [ LATHE_BOARD_WHO + 1 ] = { };
			int32_t size = 0;

			while ( who && who [ size ] && size < LATHE_BOARD_WHO ) {

				copied [ size ] = who [ size ];
				size++;

			}

			while ( size > 0 && who [ size ] && ( static_cast < uint8_t > ( who [ size ] ) & 0xC0u ) == 0x80u )
				size--;

			copied [ size ] = 0;
			kept.ask ( choice_act::SET_NUMBER, award_name ( "board.", name, place ).letters, &value, nullptr );
			kept.set_words ( award_name ( "board-who.", name, place ).letters, copied );

		}

		void forget ( ) const {

			for ( int32_t i = 0; i < LATHE_BOARD_ROWS; i++ ) {

				kept.drop ( award_name ( "board.", name, i ).letters );
				kept.drop ( award_name ( "board-who.", name, i ).letters );

			}

			kept.drop ( award_name ( "board.", name ).letters );

		}

	};

}