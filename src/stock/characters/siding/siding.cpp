#include "stock/characters/siding/siding.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/essentials/basics/basics.h"

#define SIDING_ANGLE_OPEN 0x2329u
#define SIDING_ANGLE_CLOSE 0x232Au
#define SIDING_CORNER_OPEN 0x3008u
#define SIDING_CORNER_CLOSE 0x3009u

stock::side_kind stock::siding_kind ( uint32_t code ) {

	return static_cast < side_kind > ( character_of ( code ).side );

}

bool stock::siding_starts_apart ( side_kind kind ) {

	return kind >= side_kind::LEFT_APART && kind <= side_kind::FIRST_APART;

}

bool stock::siding_is_dropped ( side_kind kind ) {

	return kind == side_kind::NOTHING || ( kind >= side_kind::LEFT_INSIDE && kind <= side_kind::INSIDE_END );

}

bool stock::siding_is_neutral ( side_kind kind ) {

	return ( kind >= side_kind::PARAGRAPH && kind <= side_kind::NEUTRAL ) || ( kind >= side_kind::LEFT_APART && kind <= side_kind::APART_END );

}

const stock::mirror_pair* stock::siding_mirror ( uint32_t code ) {

	int32_t low = 0;
	int32_t high = MIRRORS_KNOWN - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( mirrors_known [ middle ].code == code )
			return &mirrors_known [ middle ];

		if ( mirrors_known [ middle ].code < code )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

uint32_t stock::siding_mirrored ( uint32_t code ) {

	const mirror_pair* one = siding_mirror ( code );

	return one ? one->twin : code;

}

bool stock::siding_needed ( const uint32_t* codes, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( codes [ i ] < 0x0590u )
			continue;

		side_kind kind = siding_kind ( codes [ i ] );

		if ( kind == side_kind::RIGHT || kind == side_kind::ARABIC || kind == side_kind::ARABIC_NUMBER || kind >= side_kind::LEFT_INSIDE )
			return true;

	}

	return false;

}

int32_t stock::siding_first_strong ( const siding_state& state, int32_t from, int32_t to ) {

	for ( int32_t i = from; i < to; i++ ) {

		side_kind kind = state.first [ i ];

		if ( kind == side_kind::LEFT )
			return 0;

		if ( kind == side_kind::RIGHT || kind == side_kind::ARABIC )
			return 1;

		if ( siding_starts_apart ( kind ) ) {

			if ( state.partner [ i ] < 0 )
				return -1;

			i = state.partner [ i ];

		}

	}

	return -1;

}

void stock::siding_pair ( siding_state& state ) {

	list < int32_t > open;

	state.partner.resize ( state.count );

	for ( int32_t i = 0; i < state.count; i++ ) {

		state.partner [ i ] = -1;

		if ( siding_starts_apart ( state.first [ i ] ) )
			open.push ( i );

		if ( state.first [ i ] == side_kind::APART_END && !open.empty ( ) ) {

			state.partner [ i ] = open.back ( );
			state.partner [ open.back ( ) ] = i;
			open.pop ( );

		}

	}

}

void stock::siding_nest ( siding_state& state ) {

	list < siding_entry > nest;
	siding_entry bottom;
	int32_t lost_apart = 0;
	int32_t lost_inside = 0;
	int32_t open = 0;

	bottom.level = state.base;
	nest.push ( bottom );

	for ( int32_t i = 0; i < state.count; i++ ) {

		side_kind kind = state.first [ i ];
		bool apart = siding_starts_apart ( kind );
		bool inside = kind >= side_kind::LEFT_INSIDE && kind <= side_kind::RIGHT_FORCED;

		if ( kind == side_kind::PARAGRAPH ) {

			state.levels [ i ] = state.base;

			continue;

		}

		if ( kind == side_kind::APART_END ) {

			if ( lost_apart > 0 ) {

				lost_apart--;

			} else if ( open > 0 ) {

				lost_inside = 0;

				while ( !nest.back ( ).apart )
					nest.pop ( );

				nest.pop ( );
				open--;

			}

		}

		if ( kind == side_kind::INSIDE_END && lost_apart == 0 ) {

			if ( lost_inside > 0 )
				lost_inside--;
			else if ( !nest.back ( ).apart && nest.count ( ) > 1 )
				nest.pop ( );

		}

		siding_entry top = nest.back ( );

		state.levels [ i ] = top.level;

		if ( top.forced != side_kind::NEUTRAL && !siding_is_dropped ( kind ) )
			state.kinds [ i ] = top.forced;

		if ( !apart && !inside )
			continue;

		bool right = kind == side_kind::RIGHT_INSIDE || kind == side_kind::RIGHT_FORCED || kind == side_kind::RIGHT_APART;

		if ( kind == side_kind::FIRST_APART )
			right = siding_first_strong ( state, i + 1, state.partner [ i ] < 0 ? state.count : state.partner [ i ] ) == 1;

		int32_t level = right ? ( top.level + 1 ) | 1 : ( top.level + 2 ) & ~1;

		if ( level > SIDING_DEEPEST || lost_apart > 0 || lost_inside > 0 ) {

			if ( apart )
				lost_apart++;
			else if ( lost_apart == 0 )
				lost_inside++;

			continue;

		}

		siding_entry made;

		made.level = static_cast < uint8_t > ( level );
		made.apart = apart;

		if ( kind == side_kind::LEFT_FORCED )
			made.forced = side_kind::LEFT;
		else if ( kind == side_kind::RIGHT_FORCED )
			made.forced = side_kind::RIGHT;

		open += apart ? 1 : 0;
		nest.push ( made );

	}

}

void stock::siding_weigh ( siding_state& state, side_kind before ) {

	const list < int32_t >& run = state.sequence;
	side_kind last = before;
	side_kind strong = before;

	for ( int32_t at : run ) {

		side_kind& kind = state.kinds [ at ];

		if ( kind == side_kind::MARK )
			kind = siding_starts_apart ( last ) || last == side_kind::APART_END ? side_kind::NEUTRAL : last;

		last = kind;

		if ( kind == side_kind::LEFT || kind == side_kind::RIGHT || kind == side_kind::ARABIC )
			strong = kind;
		else if ( kind == side_kind::NUMBER && strong == side_kind::ARABIC )
			kind = side_kind::ARABIC_NUMBER;

	}

	for ( int32_t at : run )
		if ( state.kinds [ at ] == side_kind::ARABIC )
			state.kinds [ at ] = side_kind::RIGHT;

	for ( int32_t i = 1; i + 1 < run.count ( ); i++ ) {

		side_kind& kind = state.kinds [ run [ i ] ];
		side_kind left = state.kinds [ run [ i - 1 ] ];
		bool same = left == state.kinds [ run [ i + 1 ] ];

		if ( same && left == side_kind::NUMBER && ( kind == side_kind::NUMBER_SIGN || kind == side_kind::NUMBER_COMMA ) )
			kind = side_kind::NUMBER;
		else if ( same && left == side_kind::ARABIC_NUMBER && kind == side_kind::NUMBER_COMMA )
			kind = side_kind::ARABIC_NUMBER;

	}

	for ( int32_t i = 0; i < run.count ( ); i++ ) {

		if ( state.kinds [ run [ i ] ] != side_kind::NUMBER_END )
			continue;

		int32_t end = i;

		while ( end < run.count ( ) && state.kinds [ run [ end ] ] == side_kind::NUMBER_END )
			end++;

		bool beside = ( i > 0 && state.kinds [ run [ i - 1 ] ] == side_kind::NUMBER ) || ( end < run.count ( ) && state.kinds [ run [ end ] ] == side_kind::NUMBER );

		for ( int32_t j = i; j < end; j++ )
			state.kinds [ run [ j ] ] = beside ? side_kind::NUMBER : side_kind::NEUTRAL;

		i = end - 1;

	}

	strong = before;

	for ( int32_t at : run ) {

		side_kind& kind = state.kinds [ at ];

		if ( kind == side_kind::NUMBER_SIGN || kind == side_kind::NUMBER_COMMA )
			kind = side_kind::NEUTRAL;

		if ( kind == side_kind::LEFT || kind == side_kind::RIGHT )
			strong = kind;
		else if ( kind == side_kind::NUMBER && strong == side_kind::LEFT )
			kind = side_kind::LEFT;

	}

}

void stock::siding_bracket_pairs ( const siding_state& state, list < siding_bracket >& out ) {

	uint32_t wanted [ SIDING_BRACKETS ] = { };
	int32_t places [ SIDING_BRACKETS ] = { };
	int32_t depth = 0;

	for ( int32_t i = 0; i < state.sequence.count ( ); i++ ) {

		int32_t at = state.sequence [ i ];
		uint32_t code = state.codes [ at ];

		if ( state.kinds [ at ] != side_kind::NEUTRAL )
			continue;

		if ( code == SIDING_ANGLE_OPEN )
			code = SIDING_CORNER_OPEN;
		else if ( code == SIDING_ANGLE_CLOSE )
			code = SIDING_CORNER_CLOSE;

		const mirror_pair* one = siding_mirror ( code );

		if ( !one || one->bracket == 0 )
			continue;

		if ( one->bracket == MIRRORS_OPENS ) {

			if ( depth == SIDING_BRACKETS )
				break;

			wanted [ depth ] = one->twin;
			places [ depth++ ] = i;

			continue;

		}

		int32_t found = depth - 1;

		while ( found >= 0 && wanted [ found ] != code )
			found--;

		if ( found < 0 )
			continue;

		siding_bracket made;

		made.open = places [ found ];
		made.close = i;
		depth = found;
		out.push ( made );

		for ( int32_t j = out.count ( ) - 1; j > 0 && out [ j - 1 ].open > made.open; j-- ) {

			out [ j ] = out [ j - 1 ];
			out [ j - 1 ] = made;

		}

	}

}

void stock::siding_bracket_set ( siding_state& state, int32_t at, side_kind to ) {

	state.kinds [ state.sequence [ at ] ] = to;

	for ( int32_t i = at + 1; i < state.sequence.count ( ) && state.first [ state.sequence [ i ] ] == side_kind::MARK; i++ )
		state.kinds [ state.sequence [ i ] ] = to;

}

void stock::siding_settle_brackets ( siding_state& state, side_kind before, side_kind inside ) {

	list < siding_bracket > pairs;

	siding_bracket_pairs ( state, pairs );

	for ( const siding_bracket& one : pairs ) {

		side_kind found = side_kind::NEUTRAL;
		side_kind context = before;

		for ( int32_t i = one.open + 1; i < one.close && found != inside; i++ ) {

			side_kind kind = state.kinds [ state.sequence [ i ] ];

			if ( kind == side_kind::NUMBER || kind == side_kind::ARABIC_NUMBER )
				kind = side_kind::RIGHT;

			if ( kind == side_kind::LEFT || kind == side_kind::RIGHT )
				found = kind;

		}

		if ( found == side_kind::NEUTRAL )
			continue;

		for ( int32_t i = one.open - 1; i >= 0 && found != inside; i-- ) {

			side_kind kind = state.kinds [ state.sequence [ i ] ];

			if ( kind == side_kind::NUMBER || kind == side_kind::ARABIC_NUMBER )
				kind = side_kind::RIGHT;

			if ( kind == side_kind::LEFT || kind == side_kind::RIGHT ) {

				context = kind;

				break;

			}

		}

		if ( found != inside && context != found )
			found = inside;

		siding_bracket_set ( state, one.open, found );
		siding_bracket_set ( state, one.close, found );

	}

}

void stock::siding_settle ( siding_state& state, side_kind before, side_kind after, side_kind inside ) {

	const list < int32_t >& run = state.sequence;
	side_kind last = before;

	for ( int32_t i = 0; i < run.count ( ); i++ ) {

		side_kind kind = state.kinds [ run [ i ] ];

		if ( !siding_is_neutral ( kind ) ) {

			last = kind == side_kind::LEFT ? side_kind::LEFT : side_kind::RIGHT;

			continue;

		}

		int32_t end = i;

		while ( end < run.count ( ) && siding_is_neutral ( state.kinds [ run [ end ] ] ) )
			end++;

		side_kind next = after;

		if ( end < run.count ( ) )
			next = state.kinds [ run [ end ] ] == side_kind::LEFT ? side_kind::LEFT : side_kind::RIGHT;

		for ( int32_t j = i; j < end; j++ )
			state.kinds [ run [ j ] ] = last == next ? last : inside;

		i = end - 1;

	}

	for ( int32_t at : run ) {

		uint8_t& level = state.levels [ at ];
		side_kind kind = state.kinds [ at ];

		if ( level % 2 == 1 )
			level += kind == side_kind::RIGHT ? 0 : 1;
		else if ( kind != side_kind::LEFT )
			level += kind == side_kind::RIGHT ? 1 : 2;

	}

}

void stock::siding_sequences ( siding_state& state ) {

	list < siding_run > runs;
	list < int32_t > run_of;
	list < uint8_t > before;

	run_of.resize ( state.count );

	for ( int32_t i = 0; i < state.count; i++ )
		if ( !siding_is_dropped ( state.first [ i ] ) )
			state.kept.push ( i );

	for ( int32_t i = 0; i < state.kept.count ( ); i++ ) {

		int32_t at = state.kept [ i ];

		before.push ( state.levels [ at ] );

		if ( i == 0 || before [ i ] != before [ i - 1 ] ) {

			siding_run made;

			made.first = i;
			runs.push ( made );

		}

		runs.back ( ).last = i;
		run_of [ at ] = runs.count ( ) - 1;

	}

	for ( const siding_run& one : runs ) {

		int32_t head = state.kept [ one.first ];
		int32_t end = one.last;

		if ( state.first [ head ] == side_kind::APART_END && state.partner [ head ] >= 0 )
			continue;

		state.sequence.clear ( );

		for ( int32_t i = one.first; i <= one.last; i++ )
			state.sequence.push ( state.kept [ i ] );

		while ( siding_starts_apart ( state.first [ state.kept [ end ] ] ) && state.partner [ state.kept [ end ] ] >= 0 ) {

			const siding_run& more = runs [ run_of [ state.partner [ state.kept [ end ] ] ] ];

			for ( int32_t i = more.first; i <= more.last; i++ )
				state.sequence.push ( state.kept [ i ] );

			end = more.last;

		}

		uint8_t level = before [ one.first ];
		uint8_t left = one.first > 0 ? before [ one.first - 1 ] : state.base;
		bool open = siding_starts_apart ( state.first [ state.kept [ end ] ] );
		uint8_t right = !open && end + 1 < state.kept.count ( ) ? before [ end + 1 ] : state.base;
		side_kind start = max ( level, left ) % 2 == 1 ? side_kind::RIGHT : side_kind::LEFT;
		side_kind stop = max ( level, right ) % 2 == 1 ? side_kind::RIGHT : side_kind::LEFT;
		side_kind inside = level % 2 == 1 ? side_kind::RIGHT : side_kind::LEFT;

		siding_weigh ( state, start );
		siding_settle_brackets ( state, start, inside );
		siding_settle ( state, start, stop, inside );

	}

}

int32_t stock::siding_levels ( const uint32_t* codes, int32_t count, int32_t base, list < uint8_t >& out ) {

	siding_state state;

	state.codes = codes;
	state.count = count;
	state.levels.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		state.first.push ( siding_kind ( codes [ i ] ) );
		state.kinds.push ( state.first [ i ] );

	}

	siding_pair ( state );

	if ( base < 0 )
		base = siding_first_strong ( state, 0, count ) == 1 ? 1 : 0;

	state.base = static_cast < uint8_t > ( base );
	siding_nest ( state );
	siding_sequences ( state );

	for ( int32_t i = 0; i < count; i++ )
		if ( siding_is_dropped ( state.first [ i ] ) )
			state.levels [ i ] = i > 0 ? state.levels [ i - 1 ] : state.base;

	out = static_cast < list < uint8_t >&& > ( state.levels );

	return base;

}

void stock::siding_end_line ( const uint32_t* codes, int32_t from, int32_t to, int32_t base, list < uint8_t >& levels ) {

	bool trailing = true;

	for ( int32_t i = to - 1; i >= from; i-- ) {

		side_kind kind = siding_kind ( codes [ i ] );
		bool ends = kind == side_kind::PARAGRAPH || kind == side_kind::SEGMENT;
		bool blank = kind == side_kind::SPACE || kind >= side_kind::LEFT_APART || siding_is_dropped ( kind );

		trailing = ends || ( trailing && blank );

		if ( trailing )
			levels [ i ] = static_cast < uint8_t > ( base );

	}

}

void stock::siding_order ( const list < uint8_t >& levels, int32_t from, int32_t to, list < int32_t >& out ) {

	uint8_t highest = 0;

	out.clear ( );

	for ( int32_t i = from; i < to; i++ ) {

		out.push ( i );
		highest = max ( highest, levels [ i ] );

	}

	for ( int32_t level = highest; level > 0; level-- ) {

		for ( int32_t i = 0; i < out.count ( ); i++ ) {

			if ( levels [ from + i ] < level )
				continue;

			int32_t end = i;

			while ( end < out.count ( ) && levels [ from + end ] >= level )
				end++;

			for ( int32_t a = i, z = end - 1; a < z; a++, z-- ) {

				int32_t held = out [ a ];

				out [ a ] = out [ z ];
				out [ z ] = held;

			}

			i = end;

		}

	}

}