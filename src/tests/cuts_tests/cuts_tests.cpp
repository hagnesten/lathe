#include "tests/cuts_tests/cuts_tests.h"
#include "tests/shards_tests/shards_tests.h"
#include "physics/breaking/recipes/recipes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool tests::cuts_made ( check& report, const physics::fill_surface& from, const char* recipe, physics::shard_set& out ) {

	stock::list < physics::cut_step > steps;
	stock::text why;

	return report.expect ( physics::recipes_read ( recipe, steps, why ) && physics::cuts_build ( from, steps, out, why ), why.get ( ) );

}

void tests::cuts_whole_and_closed ( check& report, const physics::shard_set& of, float volume ) {

	float open = 0.0f;
	bool mutual = true;

	for ( int32_t i = 0; i < of.pieces.count ( ); i++ ) {

		open = stock::max ( open, shards_open ( of.pieces [ i ] ) );

		for ( int32_t next : of.pieces [ i ].next )
			mutual = mutual && next != i && of.pieces [ next ].next.find ( i ) >= 0;

	}

	report.close ( of.volume, volume, volume * 0.001f, "the pieces hold as much as the whole" );
	report.expect ( open < 0.0005f, stock::writer ( ).add ( "each is closed all round, " ).fixed ( static_cast < double > ( open ), 6 ).get ( ) );
	report.expect ( mutual, "and two that touch each know the other" );

}

const physics::shard_piece* tests::cuts_numbered ( const physics::shard_set& of, int32_t number ) {

	for ( const physics::shard_piece& piece : of.pieces )
		if ( piece.number == number )
			return &piece;

	return nullptr;

}

void tests::cuts_fill_a_box_in_slabs_and_bricks ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	int32_t ends = 0;
	bool even = true;

	physics::filling_box ( { 2.0f, 1.0f, 0.5f }, 1, surface );

	if ( !cuts_made ( report, surface, "slabs count=4 along=0,1,0", made ) )
		return;

	for ( const physics::shard_piece& piece : made.pieces ) {

		even = even && stock::abs ( piece.volume - 0.25f ) < 0.0001f && stock::abs ( piece.box.most.y - piece.box.least.y - 0.25f ) < 0.0001f;
		ends += piece.next.count ( ) == 1 ? 1 : 0;

	}

	report.same ( made.pieces.count ( ), 4, "four slabs" );
	report.expect ( even, "of 25 cm each" );
	report.same ( ends, 2, "in a stack, so only the first and the last touch one other" );
	cuts_whole_and_closed ( report, made, 1.0f );

	if ( !cuts_made ( report, surface, "bricks along=0,1,0 size=0.5,0.25,0.5 shift=0", made ) )
		return;

	report.same ( made.pieces.count ( ), 16, "four rows of four bricks" );
	cuts_whole_and_closed ( report, made, 1.0f );

	if ( !cuts_made ( report, surface, "bricks along=0,1,0 size=0.5,0.25,0.5 shift=0.5", made ) )
		return;

	const physics::shard_piece* corner = cuts_numbered ( made, 0 );
	int32_t halves = 0;

	for ( const physics::shard_piece& piece : made.pieces )
		halves += stock::abs ( piece.volume - 0.03125f ) < 0.0001f ? 1 : 0;

	report.same ( made.pieces.count ( ), 18, "laid half over each other every second row has five" );
	report.same ( halves, 4, "with half a brick at both of its ends" );
	report.expect ( corner && corner->next.count ( ) == 3, "and the corner brick touches the one beside it and the two on it" );
	cuts_whole_and_closed ( report, made, 1.0f );

}

void tests::cuts_part_a_round_thing_in_wedges ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	bool beside = true;
	float least = 1.0f;
	float most = 0.0f;

	shards_tube ( 1.0f, 0.8f, 2.0f, 32, surface );

	float ring = 16.0f * stock::sin ( 2.0f * stock::pi_float / 32.0f ) * ( 1.0f - 0.64f ) * 2.0f;

	if ( !cuts_made ( report, surface, "wedges count=8 along=0,1,0", made ) )
		return;

	for ( const physics::shard_piece& piece : made.pieces ) {

		beside = beside && piece.next.count ( ) == 2;
		least = stock::min ( least, piece.volume );
		most = stock::max ( most, piece.volume );

	}

	report.same ( made.pieces.count ( ), 8, "a pipe parts into eight wedges" );
	report.expect ( beside, "each between two others" );
	report.close ( least, ring / 8.0f, 0.001f, "the smallest an eighth of it" );
	report.close ( most, ring / 8.0f, 0.001f, "the largest, too" );
	cuts_whole_and_closed ( report, made, ring );

}

void tests::cuts_go_through_one_piece_and_join_again ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	int32_t inside = 0;

	physics::filling_box ( { 2.0f, 1.0f, 0.5f }, 1, surface );

	if ( !cuts_made ( report, surface, "knife along=1,0,0 at=0.3,0,0; knife piece=0 along=0,1,0 at=0,0.25,0", made ) )
		return;

	const physics::shard_piece* low = cuts_numbered ( made, 0 );
	const physics::shard_piece* right = cuts_numbered ( made, 1 );
	const physics::shard_piece* high = cuts_numbered ( made, 2 );

	if ( !report.expect ( made.pieces.count ( ) == 3 && low && right && high, "two cuts, the second through one piece, leave three" ) )
		return;

	report.close ( low->volume, 0.4875, 0.0001, "1.3 by 0.75 by 0.5 meters" );
	report.close ( high->volume, 0.1625, 0.0001, "1.3 by 0.25 by 0.5" );
	report.close ( right->volume, 0.35, 0.0001, "and 0.7 by 1 by 0.5" );
	report.same ( right->next.count ( ), 2, "the uncut one touches both halves" );
	cuts_whole_and_closed ( report, made, 1.0f );

	if ( !cuts_made ( report, surface, "knife along=1,0,0 at=0.3,0,0; knife piece=0 along=0,1,0 at=0,0.25,0; join piece=2 with=1", made ) )
		return;

	const physics::shard_piece* joined = cuts_numbered ( made, 2 );

	if ( !report.expect ( made.pieces.count ( ) == 2 && joined && !cuts_numbered ( made, 1 ), "joined, the second goes into the first" ) )
		return;

	report.close ( joined->volume, 0.5125, 0.0001, "with the volume of both" );
	report.same ( joined->solids.count ( ), 2, "it collides as the two it was made of, not as the bent shape around them" );
	cuts_whole_and_closed ( report, made, 1.0f );

	if ( !cuts_made ( report, surface, "knife along=1,0,0 at=0.3,0,0; join piece=0 with=1", made ) )
		return;

	for ( const physics::shard_face& face : made.pieces [ 0 ].faces )
		inside += face.side == SHARDS_OUTSIDE ? 0 : 1;

	report.expect ( made.pieces.count ( ) == 1 && inside == 0, "a cut that is joined again leaves nothing inside" );
	cuts_whole_and_closed ( report, made, 1.0f );

}

void tests::cuts_break_a_piece_as_the_whole_breaks ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	physics::shard_set plain;
	physics::shard_rule how;
	stock::text why;
	bool alike = true;

	how.pieces = 20;
	how.seed = 7;
	physics::filling_box ( { 2.0f, 1.0f, 0.5f }, 1, surface );

	if ( !cuts_made ( report, surface, "shards count=20 seed=7", made ) || !report.expect ( physics::shards_build ( surface, how, plain, why ), why.get ( ) ) )
		return;

	alike = made.pieces.count ( ) == plain.pieces.count ( );

	for ( int32_t i = 0; alike && i < plain.pieces.count ( ); i++ )
		alike = made.pieces [ i ].volume == plain.pieces [ i ].volume && made.pieces [ i ].center == plain.pieces [ i ].center && made.pieces [ i ].next.count ( ) == plain.pieces [ i ].next.count ( );

	report.expect ( alike, "a cut into shards gives the very pieces that the same count and seed give" );

	if ( !cuts_made ( report, surface, "slabs count=2 along=1,0,0; shards piece=1 count=10 seed=3", made ) )
		return;

	const physics::shard_piece* left = cuts_numbered ( made, 0 );

	report.same ( made.pieces.count ( ), 11, "broken into ten, one of two slabs leaves eleven pieces" );
	report.expect ( left && left->volume > 0.4999f && left->next.count ( ) > 1, "the other is whole and touches several of them" );
	cuts_whole_and_closed ( report, made, 1.0f );

	if ( !cuts_made ( report, surface, "slabs count=3 along=1,0,0; shards count=8", made ) )
		return;

	report.same ( made.pieces.count ( ), 24, "with no piece named every one is broken" );
	cuts_whole_and_closed ( report, made, 1.0f );

}

void tests::cuts_part_what_no_longer_hangs_together ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;

	shards_tube ( 1.0f, 0.8f, 2.0f, 32, surface );

	float ring = 16.0f * stock::sin ( 2.0f * stock::pi_float / 32.0f ) * ( 1.0f - 0.64f ) * 2.0f;

	if ( !cuts_made ( report, surface, "slabs count=3 along=1,0,0", made ) )
		return;

	report.same ( made.pieces.count ( ), 4, "three slabs of a pipe are four pieces: the middle one is two strips" );
	cuts_whole_and_closed ( report, made, ring );

}

void tests::cuts_are_written_as_they_are_read ( check& report ) {

	stock::list < physics::cut_step > steps;
	stock::list < physics::cut_step > again;
	stock::text why;
	const char* written = "shards count=20 seed=7; slabs piece=3 count=4 seed=2 along=0,1,0 uneven=0.5; bricks along=0,1,0 size=0.4,0.2,0.2 shift=0.5; wedges count=6 along=0,0,1 at=0.1,0,0; knife piece=2 along=1,0,0 at=0.3,-0.25,0; join piece=1 with=4";
	const char* wrong [ ] = { "saw", "slabs count=x", "slabs count=4x", "knife at=1,2", "knife at=1,2,3,4", "count=4", "slabs; ; knife", "join piece" };

	if ( !report.expect ( physics::recipes_read ( written, steps, why ), why.get ( ) ) )
		return;

	stock::text back = physics::recipes_write ( steps );

	report.same ( steps.count ( ), 6, "six cuts" );
	report.expect ( back == written, back.get ( ) );
	report.expect ( physics::recipes_read ( back.get ( ), again, why ) && again.count ( ) == 6 && again [ 4 ] == steps [ 4 ], "the same when read again" );
	report.expect ( physics::recipes_read ( "", steps, why ) && steps.empty ( ), "nothing is no cuts" );

	for ( const char* one : wrong ) {

		why = stock::text ( );
		report.expect ( !physics::recipes_read ( one, steps, why ) && !why.empty ( ), stock::writer ( ).add ( "refused with a reason: " ).add ( one ).get ( ) );

	}

}

void tests::cuts_tests ( suite& into ) {

	into.add ( "cuts_fill_a_box_in_slabs_and_bricks", cuts_fill_a_box_in_slabs_and_bricks );
	into.add ( "cuts_part_a_round_thing_in_wedges", cuts_part_a_round_thing_in_wedges );
	into.add ( "cuts_go_through_one_piece_and_join_again", cuts_go_through_one_piece_and_join_again );
	into.add ( "cuts_break_a_piece_as_the_whole_breaks", cuts_break_a_piece_as_the_whole_breaks );
	into.add ( "cuts_part_what_no_longer_hangs_together", cuts_part_what_no_longer_hangs_together );
	into.add ( "cuts_are_written_as_they_are_read", cuts_are_written_as_they_are_read );

}