#include "shade/problems/problems.h"
#include "shade/types/types.h"
#include "stock/strings/writer/writer.h"

void shade::problem_place ( const source& file, int32_t at, int32_t& line, int32_t& column ) {

	int32_t end = stock::clamp ( at, 0, file.size );

	line = 1;
	column = 1;

	for ( int32_t i = 0; i < end; i++ ) {

		uint8_t letter = static_cast < uint8_t > ( file.letters [ i ] );

		if ( letter == '\n' ) {

			line++;
			column = 1;

		} else if ( ( letter & 0xC0 ) != 0x80 && letter != '\r' ) {

			column++;

		}

	}

}

void shade::problem_add ( problems& to, spot where, const char* format, const piece* parts, int32_t count ) {

	if ( to.full || !to.into )
		return;

	for ( const spot& each : to.spots )
		if ( each.file == where.file && each.at == where.at )
			return;

	if ( to.spots.count ( ) >= SHADE_PROBLEMS_MOST ) {

		to.full = true;

		return;

	}

	stock::writer line;
	int32_t used = 0;

	for ( int32_t i = 0; format [ i ]; i++ ) {

		if ( format [ i ] != '%' || used >= count ) {

			line.letter ( format [ i ] );

			continue;

		}

		const piece& part = parts [ used++ ];

		if ( part.kind == piece_kind::NUMBER )
			line.number ( part.number );
		else if ( part.kind == piece_kind::TYPE )
			type_write ( line, part.of );
		else if ( part.size >= 0 )
			line.add ( part.letters, part.size );
		else
			line.add ( part.letters );

	}

	error made;

	if ( to.files && where.file >= 0 && where.file < to.files->count ( ) ) {

		const source& file = ( *to.files ) [ where.file ];

		made.file = stock::text ( file.path.letters, file.path.size );
		problem_place ( file, where.at, made.line, made.column );

	}

	made.message = line.take ( );
	to.into->push ( stock::move ( made ) );
	to.spots.push ( where );

}

void shade::problems_sort ( problems& all ) {

	if ( !all.into )
		return;

	stock::list < error >& errors = *all.into;

	for ( int32_t i = 1; i < all.spots.count ( ) && i < errors.count ( ); i++ ) {

		for ( int32_t k = i; k > 0; k-- ) {

			spot& before = all.spots [ k - 1 ];
			spot& after = all.spots [ k ];

			if ( before.file < after.file || ( before.file == after.file && before.at <= after.at ) )
				break;

			stock::swap ( before, after );
			stock::swap ( errors [ k - 1 ], errors [ k ] );

		}

	}

}