#include "code/compile/back/registers/rounds/rounds.h"
#include "code/compile/back/registers/copies/copies.h"
#include "code/compile/back/registers/joining/joining.h"
#include "code/compile/back/registers/pieces/pieces.h"
#include "code/compile/back/registers/placing/placing.h"

bool code::rounds_run ( machine_function& into, bool brief, stock::writer& why ) {

	register_state s;

	if ( !brief )
		copies_run ( into );

	s.into = &into;
	s.brief = brief;
	s.traits.resize ( into.classes.count ( ) );
	ranges_graph ( s );

	for ( int32_t round = 0; round < ROUNDS_MOST; round++ ) {

		if ( round == 0 || !brief )
			ranges_crossing ( s );

		ranges_trace ( s );

		if ( round == 0 || ( !brief && round < ROUNDS_JOINED ) )
			joining_run ( s );

		placing_run ( s );

		if ( s.failed.empty ( ) ) {

			joining_share ( s );
			accesses_rename_all ( into, s.places );

			return true;

		}

		for ( int32_t value : s.failed ) {

			if ( s.traits [ value ].part != register_part::USE )
				continue;

			why.add ( "an instruction needs more registers than there are" );

			return false;

		}

		joining_rename ( s );
		pieces_run ( s, brief || round >= ROUNDS_JOINED );

	}

	why.add ( "the registers of a function could not be settled" );

	return false;

}