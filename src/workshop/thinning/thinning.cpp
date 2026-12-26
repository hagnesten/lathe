#include "workshop/thinning/thinning.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool workshop::thinning_thin ( const journal_op& op ) {

	return op.head > 0 || op.tail > 0;

}

void workshop::thinning_op ( journal_op& op ) {

	int32_t least = stock::min ( op.before.size ( ), op.after.size ( ) );
	const char* before = op.before.get ( );
	const char* after = op.after.get ( );
	int32_t head = 0;
	int32_t tail = 0;

	if ( op.write || op.type.empty ( ) || thinning_thin ( op ) || least < THINNING_LEAST )
		return;

	while ( head < least && before [ head ] == after [ head ] )
		head++;

	while ( tail < least - head && before [ op.before.size ( ) - 1 - tail ] == after [ op.after.size ( ) - 1 - tail ] )
		tail++;

	if ( head + tail < least / 2 )
		return;

	op.before = op.before.part ( head, op.before.size ( ) - head - tail );
	op.after = op.after.part ( head, op.after.size ( ) - head - tail );
	op.head = head;
	op.tail = tail;

}

stock::text workshop::thinning_joined ( const stock::text& whole, const journal_op& op, const stock::text& middle ) {

	stock::writer made;

	made.letters.reserve ( op.head + middle.size ( ) + op.tail );
	made.add ( whole.get ( ), op.head ).add ( middle ).add ( whole.get ( ) + whole.size ( ) - op.tail, op.tail );

	return made.take ( );

}

bool workshop::thinning_text ( const document& doc, const journal_op& op, bool forward, stock::text& out ) {

	const stock::text& now = forward ? op.before : op.after;
	stock::text whole = journal_capture ( *doc.in, journal_entity ( doc, op.id ), journal_type ( doc, op.type.get ( ) ) );

	if ( whole.size ( ) != op.head + now.size ( ) + op.tail || !stock::bytes_equal ( whole.get ( ) + op.head, now.get ( ), now.size ( ) ) )
		return false;

	out = thinning_joined ( whole, op, forward ? op.after : op.before );

	return true;

}

bool workshop::thinning_fill ( document& doc ) {

	bool any = false;
	bool fine = true;
	int32_t from = doc.at;

	for ( int32_t i = 0; i < doc.at; i++ )
		for ( const journal_op& op : doc.steps [ i ].ops )
			any = any || thinning_thin ( op );

	if ( !any )
		return true;

	for ( ; from > 0 && fine; from-- ) {

		journal_step& step = doc.steps [ from - 1 ];

		for ( int32_t i = step.ops.count ( ) - 1; i >= 0 && fine; i-- ) {

			journal_op& op = step.ops [ i ];

			if ( thinning_thin ( op ) ) {

				stock::text before;

				fine = thinning_text ( doc, op, false, before );

				if ( !fine )
					break;

				op.after = thinning_joined ( before, op, op.after );
				op.before = before;
				op.head = 0;
				op.tail = 0;

			}

			if ( !op.write )
				journal_apply ( doc, op, false );

		}

	}

	for ( int32_t i = from; i < doc.at; i++ )
		for ( const journal_op& op : doc.steps [ i ].ops )
			if ( !op.write )
				journal_apply ( doc, op, true );

	return fine;

}