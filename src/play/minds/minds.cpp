#include "play/minds/minds.h"
#include "sdk/lathe/lathe.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* play::minds_kind_name ( mind_kind kind ) {

	const char* names [ static_cast < int32_t > ( mind_kind::COUNT ) ] = { "first", "each", "together", "best", "any", "act", "go", "wait", "set", "mind" };

	return names [ static_cast < int32_t > ( kind ) ];

}

const char* play::minds_check_name ( mind_check check ) {

	const char* names [ static_cast < int32_t > ( mind_check::COUNT ) ] = { "above", "below", "at_least", "at_most", "equal", "not_equal", "set", "unset" };

	return names [ static_cast < int32_t > ( check ) ];

}

const char* play::minds_ends_name ( mind_ends ends ) {

	const char* names [ static_cast < int32_t > ( mind_ends::COUNT ) ] = { "as_is", "opposite", "done", "failed" };

	return names [ static_cast < int32_t > ( ends ) ];

}

bool play::minds_kind_find ( const char* name, mind_kind& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( mind_kind::COUNT ); i++ ) {

		if ( !( stock::text ( minds_kind_name ( static_cast < mind_kind > ( i ) ) ) == name ) )
			continue;

		out = static_cast < mind_kind > ( i );

		return true;

	}

	return false;

}

bool play::minds_check_find ( const char* name, mind_check& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( mind_check::COUNT ); i++ ) {

		if ( !( stock::text ( minds_check_name ( static_cast < mind_check > ( i ) ) ) == name ) )
			continue;

		out = static_cast < mind_check > ( i );

		return true;

	}

	return false;

}

bool play::minds_ends_find ( const char* name, mind_ends& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( mind_ends::COUNT ); i++ ) {

		if ( !( stock::text ( minds_ends_name ( static_cast < mind_ends > ( i ) ) ) == name ) )
			continue;

		out = static_cast < mind_ends > ( i );

		return true;

	}

	return false;

}

bool play::minds_holds ( mind_kind kind ) {

	return kind <= mind_kind::ANY;

}

bool play::minds_read ( const char* letters, int32_t size, mind_tree& out, stock::text& why ) {

	stock::json_document json;

	out = mind_tree ( );

	if ( size > MINDS_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > MINDS_FILE_MOST ? "a mind file is at most 1 MB" : "the mind file is not JSON" );

		return false;

	}

	int32_t facts = stock::json_member ( json, 0, "facts" );
	int32_t top = stock::json_member ( json, 0, "mind" );

	out.stamp = stock::hash_bytes ( letters, size );

	for ( int32_t f = 0; stock::json_item ( json, facts, f ) >= 0; f++ ) {

		int32_t node = stock::json_item ( json, facts, f );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );

		out.facts.push ( { stock::text ( name ? name : "" ), static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "value" ), 0.0 ) ) } );

	}

	if ( top < 0 ) {

		why = stock::text ( "the mind file has no mind" );

		return false;

	}

	if ( !minds_read_node ( json, top, 0, out, why ) )
		return false;

	minds_settle ( out );

	return minds_fine ( out, why );

}

bool play::minds_read_node ( const stock::json_document& json, int32_t node, int32_t depth, mind_tree& into, stock::text& why ) {

	const char* kind = stock::json_text_of ( json, stock::json_member ( json, node, "kind" ) );
	const char* ends = stock::json_text_of ( json, stock::json_member ( json, node, "ends" ) );
	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	mind_node made;

	if ( depth >= MINDS_DEPTH_MOST || into.nodes.count ( ) >= MINDS_NODES_MOST ) {

		why = stock::text ( depth >= MINDS_DEPTH_MOST ? "a mind is at most 32 steps deep" : "a mind has at most 512 steps" );

		return false;

	}

	if ( !minds_kind_find ( kind, made.kind ) || ( ends && !minds_ends_find ( ends, made.ends ) ) ) {

		why = stock::writer ( ).add ( "step " ).number ( into.nodes.count ( ) ).add ( " has " ).add ( minds_kind_find ( kind, made.kind ) ? "an end" : "a kind" ).add ( " that is not known: " ).add ( minds_kind_find ( kind, made.kind ) ? ends : kind ? kind : "none" ).take ( );

		return false;

	}

	const char* word = stock::json_text_of ( json, stock::json_member ( json, node, made.kind == mind_kind::SET ? "fact" : made.kind == mind_kind::MIND ? "file" : "act" ) );
	int32_t score = stock::json_member ( json, node, "score" );
	const char* fact = stock::json_text_of ( json, stock::json_member ( json, score, "fact" ) );
	const char* names [ 7 ] = { "value", "seconds", "spread", "limit", "rest", "keep", "chance" };
	float* values [ 7 ] = { &made.value, &made.seconds, &made.spread, &made.limit, &made.rest, &made.keep, &made.chance };

	for ( int32_t v = 0; v < 7; v++ )
		*values [ v ] = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, names [ v ] ), static_cast < double > ( *values [ v ] ) ) );

	made.name = stock::text ( name ? name : "" );
	made.word = stock::text ( word ? word : "" );
	made.repeat = static_cast < int32_t > ( stock::clamp < int64_t > ( stock::json_integer_of ( json, stock::json_member ( json, node, "repeat" ), 1 ), -1, 60000 ) );
	made.score = stock::text ( fact ? fact : "" );
	made.from = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, score, "from" ), 0.0 ) );
	made.to = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, score, "to" ), 1.0 ) );
	made.depth = depth;

	if ( !minds_read_tests ( json, stock::json_member ( json, node, "when" ), made, why ) )
		return false;

	int32_t under = stock::json_member ( json, node, "steps" );
	bool holds = minds_holds ( made.kind );

	into.nodes.push ( stock::move ( made ) );

	for ( int32_t i = 0; holds && stock::json_item ( json, under, i ) >= 0; i++ )
		if ( !minds_read_node ( json, stock::json_item ( json, under, i ), depth + 1, into, why ) )
			return false;

	return true;

}

bool play::minds_read_tests ( const stock::json_document& json, int32_t from, mind_node& into, stock::text& why ) {

	for ( int32_t i = 0; from >= 0 && stock::json_item ( json, from, i ) >= 0; i++ ) {

		int32_t node = stock::json_item ( json, from, i );
		const char* fact = stock::json_text_of ( json, stock::json_member ( json, node, "fact" ) );
		const char* check = stock::json_text_of ( json, stock::json_member ( json, node, "test" ) );
		mind_test made;

		if ( check && !minds_check_find ( check, made.check ) ) {

			why = stock::writer ( ).add ( "there is no test called " ).add ( check ).add ( "; a test is above, below, at_least, at_most, equal, not_equal, set or unset" ).take ( );

			return false;

		}

		made.fact = stock::text ( fact ? fact : "" );
		made.value = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "value" ), 0.0 ) );
		into.when.push ( stock::move ( made ) );

	}

	return true;

}

void play::minds_settle ( mind_tree& of ) {

	stock::list < int32_t > above;

	for ( int32_t i = 0; i < of.nodes.count ( ); i++ ) {

		mind_node& one = of.nodes [ i ];

		while ( above.count ( ) > one.depth ) {

			of.nodes [ above.back ( ) ].end = i;
			above.pop ( );

		}

		one.parent = above.empty ( ) ? MINDS_NONE : above.back ( );
		one.key = lathe::event_key ( one.word.get ( ) );
		one.score_key = one.score.empty ( ) ? 0 : lathe::event_key ( one.score.get ( ) );

		for ( mind_test& test : one.when )
			test.key = lathe::event_key ( test.fact.get ( ) );

		above.push ( i );

	}

	for ( int32_t i : above )
		of.nodes [ i ].end = of.nodes.count ( );

}

stock::text play::minds_title ( const mind_tree& of, int32_t node ) {

	const mind_node& one = of.nodes [ node ];

	if ( !one.name.empty ( ) )
		return one.name;

	if ( one.kind == mind_kind::ACT || one.kind == mind_kind::MIND )
		return one.word;

	if ( one.kind == mind_kind::SET )
		return stock::writer ( ).add ( "set " ).add ( one.word ).add ( " " ).real ( one.value ).take ( );

	if ( one.kind == mind_kind::WAIT )
		return stock::writer ( ).add ( "wait " ).real ( one.seconds ).add ( " s" ).take ( );

	return stock::text ( minds_kind_name ( one.kind ) );

}

bool play::minds_fine ( const mind_tree& of, stock::text& why ) {

	if ( of.nodes.empty ( ) || of.nodes.count ( ) > MINDS_NODES_MOST || of.facts.count ( ) > MINDS_FACTS_MOST ) {

		why = stock::text ( of.nodes.empty ( ) ? "the mind has no steps" : of.facts.count ( ) > MINDS_FACTS_MOST ? "a mind has at most 16 facts" : "a mind has at most 512 steps" );

		return false;

	}

	for ( int32_t f = 0; f < of.facts.count ( ); f++ ) {

		bool twice = false;

		for ( int32_t g = 0; g < f; g++ )
			twice = twice || of.facts [ g ].name == of.facts [ f ].name;

		if ( !of.facts [ f ].name.empty ( ) && !twice && stock::is_finite ( of.facts [ f ].value ) )
			continue;

		why = stock::writer ( ).add ( "fact " ).number ( f ).add ( of.facts [ f ].name.empty ( ) ? " needs a name" : twice ? " has the name of another" : " starts at a value that is not a number" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < of.nodes.count ( ); i++ )
		if ( !minds_fine_node ( of, i, why ) )
			return false;

	if ( minds_acts ( of, 0 ) > MINDS_ACTS_MOST ) {

		why = stock::text ( "at most 4 acts can go on together" );

		return false;

	}

	return true;

}

bool play::minds_fine_node ( const mind_tree& of, int32_t node, stock::text& why ) {

	const mind_node& one = of.nodes [ node ];
	const float times [ 4 ] = { one.seconds, one.spread, one.limit, one.rest };
	const char* wrong = nullptr;
	int32_t under = 0;

	auto known = [ & ] ( const stock::text& fact ) {

		for ( const mind_fact& each : of.facts )
			if ( each.name == fact )
				return true;

		return false;

	};

	for ( int32_t i = node + 1; i < one.end; i = of.nodes [ i ].end )
		under++;

	for ( float time : times )
		if ( !( time >= 0.0f && time <= MINDS_SECONDS_MOST ) )
			wrong = "has a time that is not between 0 and 86400 seconds";

	if ( minds_holds ( one.kind ) && under > MINDS_UNDER_MOST )
		wrong = "holds more than 32 steps";
	else if ( !minds_holds ( one.kind ) && under > 0 )
		wrong = "cannot hold other steps";
	else if ( one.kind == mind_kind::ACT && one.word.empty ( ) )
		wrong = "needs the name of an act";
	else if ( one.kind == mind_kind::MIND && !one.word.ends ( MINDS_EXTENSION ) )
		wrong = "needs a file that ends in .mind";
	else if ( one.kind == mind_kind::SET && !known ( one.word ) )
		wrong = "sets a fact the mind does not have";
	else if ( !one.score.empty ( ) && !known ( one.score ) )
		wrong = "is scored by a fact the mind does not have";
	else if ( one.when.count ( ) > MINDS_WHEN_MOST )
		wrong = "has more than 8 tests";
	else if ( one.repeat == 0 )
		wrong = "repeats 0 times; use 1 for once or -1 for ever";
	else if ( !stock::is_finite ( one.value ) || !stock::is_finite ( one.from ) || !stock::is_finite ( one.to ) || !( one.keep >= 0.0f && one.keep <= 1.0f ) || !( one.chance >= 0.0f && one.chance <= 1000000.0f ) )
		wrong = "has a value that is out of range";

	for ( const mind_test& test : one.when )
		if ( !known ( test.fact ) || !stock::is_finite ( test.value ) )
			wrong = "tests a fact the mind does not have";

	if ( !wrong )
		return true;

	why = stock::writer ( ).add ( "step " ).number ( node ).add ( ", " ).add ( minds_title ( of, node ) ).add ( ", " ).add ( wrong ).take ( );

	return false;

}

int32_t play::minds_acts ( const mind_tree& of, int32_t node ) {

	const mind_node& one = of.nodes [ node ];
	int32_t made = one.kind == mind_kind::ACT || one.kind == mind_kind::GO ? 1 : 0;

	for ( int32_t i = node + 1; i < one.end; i = of.nodes [ i ].end )
		made = one.kind == mind_kind::TOGETHER ? made + minds_acts ( of, i ) : stock::max ( made, minds_acts ( of, i ) );

	return made;

}

void play::minds_write ( const mind_tree& from, stock::text& out ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "facts" );
	stock::json_begin_list ( to );

	for ( const mind_fact& one : from.facts ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "value" );
		stock::json_write_number ( to, one.value );
		stock::json_end ( to );

	}

	stock::json_end ( to );

	if ( !from.nodes.empty ( ) ) {

		stock::json_key ( to, "mind" );
		minds_write_node ( from, 0, to );

	}

	stock::json_end ( to );
	out = to.out.take ( );

}

void play::minds_write_node ( const mind_tree& from, int32_t node, stock::json_writer& to ) {

	const mind_node& one = from.nodes [ node ];
	const mind_node plain;
	const char* names [ 7 ] = { "value", "seconds", "spread", "limit", "rest", "keep", "chance" };
	const float values [ 7 ] = { one.value, one.seconds, one.spread, one.limit, one.rest, one.keep, one.chance };
	const float usual [ 7 ] = { plain.value, plain.seconds, plain.spread, plain.limit, plain.rest, plain.keep, plain.chance };

	stock::json_begin_object ( to );
	stock::json_key ( to, "kind" );
	stock::json_write_text ( to, minds_kind_name ( one.kind ) );

	if ( !one.name.empty ( ) ) {

		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );

	}

	if ( !one.word.empty ( ) ) {

		stock::json_key ( to, one.kind == mind_kind::SET ? "fact" : one.kind == mind_kind::MIND ? "file" : "act" );
		stock::json_write_text ( to, one.word.get ( ) );

	}

	for ( int32_t v = 0; v < 7; v++ ) {

		if ( values [ v ] == usual [ v ] )
			continue;

		stock::json_key ( to, names [ v ] );
		stock::json_write_number ( to, values [ v ] );

	}

	if ( one.repeat != 1 ) {

		stock::json_key ( to, "repeat" );
		stock::json_write_integer ( to, one.repeat );

	}

	if ( one.ends != mind_ends::AS_IS ) {

		stock::json_key ( to, "ends" );
		stock::json_write_text ( to, minds_ends_name ( one.ends ) );

	}

	if ( !one.score.empty ( ) ) {

		stock::json_key ( to, "score" );
		stock::json_begin_object ( to );
		stock::json_key ( to, "fact" );
		stock::json_write_text ( to, one.score.get ( ) );
		stock::json_key ( to, "from" );
		stock::json_write_number ( to, one.from );
		stock::json_key ( to, "to" );
		stock::json_write_number ( to, one.to );
		stock::json_end ( to );

	}

	if ( !one.when.empty ( ) ) {

		stock::json_key ( to, "when" );
		stock::json_begin_list ( to );

		for ( const mind_test& test : one.when ) {

			stock::json_begin_object ( to );
			stock::json_key ( to, "fact" );
			stock::json_write_text ( to, test.fact.get ( ) );
			stock::json_key ( to, "test" );
			stock::json_write_text ( to, minds_check_name ( test.check ) );

			if ( test.check != mind_check::SET && test.check != mind_check::UNSET ) {

				stock::json_key ( to, "value" );
				stock::json_write_number ( to, test.value );

			}

			stock::json_end ( to );

		}

		stock::json_end ( to );

	}

	if ( minds_holds ( one.kind ) ) {

		stock::json_key ( to, "steps" );
		stock::json_begin_list ( to );

		for ( int32_t i = node + 1; i < one.end; i = from.nodes [ i ].end )
			minds_write_node ( from, i, to );

		stock::json_end ( to );

	}

	stock::json_end ( to );

}

void play::minds_put ( mind_tree& into, int32_t at, const mind_tree& what, int32_t from, int32_t depth ) {

	stock::list < mind_node > joined;
	int32_t end = what.nodes [ from ].end;
	int32_t shift = depth - what.nodes [ from ].depth;

	for ( int32_t i = 0; i < at; i++ )
		joined.push ( into.nodes [ i ] );

	for ( int32_t i = from; i < end; i++ ) {

		joined.push ( what.nodes [ i ] );
		joined.back ( ).depth += shift;

	}

	for ( int32_t i = at; i < into.nodes.count ( ); i++ )
		joined.push ( into.nodes [ i ] );

	into.nodes = stock::move ( joined );
	minds_settle ( into );

}

bool play::minds_fact ( const mind_run& of, uint32_t key, float& out ) {

	for ( int32_t i = 0; i < MINDS_FACTS_MOST; i++ ) {

		if ( of.keys [ i ] != key )
			continue;

		out = of.values [ i ];

		return true;

	}

	out = 0.0f;

	return false;

}

bool play::minds_fact_set ( mind_run& of, uint32_t key, float value ) {

	int32_t at = MINDS_NONE;

	for ( int32_t i = 0; i < MINDS_FACTS_MOST; i++ ) {

		if ( of.keys [ i ] == key ) {

			of.values [ i ] = value;

			return true;

		}

		if ( at < 0 && of.keys [ i ] == 0 )
			at = i;

	}

	if ( at < 0 || key == 0 )
		return false;

	of.keys [ at ] = key;
	of.values [ at ] = value;

	return true;

}

bool play::minds_holding ( const mind_run& of, const mind_node& node ) {

	for ( const mind_test& test : node.when ) {

		float now = 0.0f;
		bool holds = false;

		minds_fact ( of, test.key, now );

		if ( test.check == mind_check::ABOVE )
			holds = now > test.value;
		else if ( test.check == mind_check::BELOW )
			holds = now < test.value;
		else if ( test.check == mind_check::AT_LEAST )
			holds = now >= test.value;
		else if ( test.check == mind_check::AT_MOST )
			holds = now <= test.value;
		else if ( test.check == mind_check::EQUAL )
			holds = now == test.value;
		else if ( test.check == mind_check::NOT_EQUAL )
			holds = now != test.value;
		else if ( test.check == mind_check::SET )
			holds = now != 0.0f;
		else
			holds = now == 0.0f;

		if ( !holds )
			return false;

	}

	return true;

}

void play::minds_start ( const mind_tree& tree, uint64_t seed, mind_state& out ) {

	out = mind_state ( );
	out.stamp = tree.stamp;
	out.seed = stock::random_seeded ( seed );
	out.nodes.resize ( tree.nodes.count ( ) );

}

void play::minds_leave ( mind_run& of, int32_t node ) {

	for ( int32_t i = node; i < of.tree->nodes [ node ].end; i++ ) {

		mind_memory& one = of.state->nodes [ i ];

		if ( one.active )
			one.rest = of.tree->nodes [ i ].rest;

		one.active = 0;

		for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ )
			if ( of.state->acts [ a ] == i )
				of.state->acts [ a ] = MINDS_NONE;

	}

}

void play::minds_think ( mind_run& of ) {

	for ( mind_memory& one : of.state->nodes )
		one.rest = one.active ? 0.0f : stock::max ( 0.0f, one.rest - of.step );

	minds_step ( of, 0 );

}

bool play::minds_ready ( const mind_run& of, int32_t node ) {

	const mind_memory& one = of.state->nodes [ node ];

	return ( one.active || one.rest <= 0.0f ) && minds_holding ( of, of.tree->nodes [ node ] );

}

play::mind_answer play::minds_step ( mind_run& of, int32_t node ) {

	const mind_node& one = of.tree->nodes [ node ];
	mind_memory& kept = of.state->nodes [ node ];

	if ( !minds_ready ( of, node ) ) {

		if ( kept.active )
			minds_leave ( of, node );

		return mind_answer::FAILED;

	}

	if ( kept.active ) {

		kept.time += of.step;

	} else {

		kept = mind_memory ( );
		kept.active = 1;
		kept.at = minds_holds ( one.kind ) && one.kind >= mind_kind::BEST ? -1 : 0;
		kept.span = one.spread > 0.0f ? stock::random_between ( of.state->seed, one.seconds, one.seconds + one.spread ) : one.seconds;

	}

	bool late = one.limit > 0.0f && kept.time >= one.limit;
	mind_answer said = late ? mind_answer::FAILED : minds_work ( of, node );

	if ( said == mind_answer::RUNNING )
		return said;

	if ( said == mind_answer::DONE && ( one.repeat < 0 || kept.count + 1 < one.repeat ) ) {

		float time = kept.time;
		uint16_t count = static_cast < uint16_t > ( stock::min ( kept.count + 1, 60000 ) );

		minds_leave ( of, node );
		kept = mind_memory ( );
		kept.active = 1;
		kept.at = minds_holds ( one.kind ) && one.kind >= mind_kind::BEST ? -1 : 0;
		kept.span = one.spread > 0.0f ? stock::random_between ( of.state->seed, one.seconds, one.seconds + one.spread ) : one.seconds;
		kept.span += one.kind == mind_kind::WAIT ? time : 0.0f;
		kept.time = time;
		kept.count = count;

		return mind_answer::RUNNING;

	}

	minds_leave ( of, node );

	if ( one.ends == mind_ends::OPPOSITE )
		return said == mind_answer::DONE ? mind_answer::FAILED : mind_answer::DONE;

	return one.ends == mind_ends::DONE ? mind_answer::DONE : one.ends == mind_ends::FAILED ? mind_answer::FAILED : said;

}

play::mind_answer play::minds_work ( mind_run& of, int32_t node ) {

	const mind_node& one = of.tree->nodes [ node ];

	switch ( one.kind ) {

		case mind_kind::FIRST: return minds_first ( of, node );
		case mind_kind::EACH: return minds_each ( of, node );
		case mind_kind::TOGETHER: return minds_together ( of, node );
		case mind_kind::BEST: return minds_chosen ( of, node );
		case mind_kind::ANY: return minds_chosen ( of, node );
		case mind_kind::ACT: return minds_act ( of, node );
		case mind_kind::GO: return minds_act ( of, node );
		case mind_kind::WAIT: return of.state->nodes [ node ].time >= of.state->nodes [ node ].span ? mind_answer::DONE : mind_answer::RUNNING;
		case mind_kind::SET: return minds_fact_set ( of, one.key, one.value ) ? mind_answer::DONE : mind_answer::FAILED;
		default: return mind_answer::FAILED;

	}

}

play::mind_answer play::minds_first ( mind_run& of, int32_t node ) {

	int32_t end = of.tree->nodes [ node ].end;

	for ( int32_t i = node + 1; i < end; i = of.tree->nodes [ i ].end ) {

		mind_answer said = minds_step ( of, i );

		if ( said == mind_answer::FAILED )
			continue;

		for ( int32_t later = of.tree->nodes [ i ].end; later < end; later = of.tree->nodes [ later ].end )
			if ( of.state->nodes [ later ].active )
				minds_leave ( of, later );

		return said;

	}

	return mind_answer::FAILED;

}

play::mind_answer play::minds_each ( mind_run& of, int32_t node ) {

	int32_t end = of.tree->nodes [ node ].end;
	int32_t index = 0;

	for ( int32_t i = node + 1; i < end; i = of.tree->nodes [ i ].end, index++ ) {

		if ( index < of.state->nodes [ node ].at )
			continue;

		mind_answer said = minds_step ( of, i );

		if ( said != mind_answer::DONE )
			return said;

		of.state->nodes [ node ].at++;

	}

	return mind_answer::DONE;

}

play::mind_answer play::minds_together ( mind_run& of, int32_t node ) {

	int32_t end = of.tree->nodes [ node ].end;
	int32_t index = 0;
	bool running = false;

	for ( int32_t i = node + 1; i < end; i = of.tree->nodes [ i ].end, index++ ) {

		uint32_t bit = 1u << static_cast < uint32_t > ( index );

		if ( of.state->nodes [ node ].ended & bit )
			continue;

		mind_answer said = minds_step ( of, i );

		if ( said == mind_answer::FAILED )
			return said;

		if ( said == mind_answer::DONE )
			of.state->nodes [ node ].ended |= bit;
		else
			running = true;

	}

	return running ? mind_answer::RUNNING : mind_answer::DONE;

}

float play::minds_score ( const mind_run& of, int32_t node ) {

	const mind_node& one = of.tree->nodes [ node ];
	float now = 0.0f;

	if ( one.score_key == 0 )
		return 0.0f;

	minds_fact ( of, one.score_key, now );

	if ( one.from == one.to )
		return now >= one.to ? 1.0f : 0.0f;

	return stock::clamp ( ( now - one.from ) / ( one.to - one.from ), 0.0f, 1.0f );

}

play::mind_answer play::minds_chosen ( mind_run& of, int32_t node ) {

	const mind_node& one = of.tree->nodes [ node ];
	int32_t children [ MINDS_UNDER_MOST ];
	int32_t count = 0;
	uint32_t tried = 0;

	for ( int32_t i = node + 1; i < one.end && count < MINDS_UNDER_MOST; i = of.tree->nodes [ i ].end )
		children [ count++ ] = i;

	for ( int32_t round = 0; round <= count; round++ ) {

		int32_t now = of.state->nodes [ node ].at;
		int32_t picked = now;

		if ( one.kind == mind_kind::BEST ) {

			float most = -1.0f;

			for ( int32_t c = 0; c < count; c++ ) {

				if ( ( tried & ( 1u << static_cast < uint32_t > ( c ) ) ) || !minds_ready ( of, children [ c ] ) )
					continue;

				float score = minds_score ( of, children [ c ] ) + ( c == now ? one.keep : 0.0f );

				if ( score <= most )
					continue;

				most = score;
				picked = c;

			}

			picked = most < 0.0f ? MINDS_NONE : picked;

		} else if ( now < 0 ) {

			float whole = 0.0f;

			for ( int32_t c = 0; c < count; c++ )
				if ( !( tried & ( 1u << static_cast < uint32_t > ( c ) ) ) && minds_ready ( of, children [ c ] ) )
					whole += of.tree->nodes [ children [ c ] ].chance;

			float left = stock::random_between ( of.state->seed, 0.0f, whole );

			for ( int32_t c = 0; c < count && whole > 0.0f; c++ ) {

				float chance = of.tree->nodes [ children [ c ] ].chance;

				if ( ( tried & ( 1u << static_cast < uint32_t > ( c ) ) ) || chance <= 0.0f || !minds_ready ( of, children [ c ] ) )
					continue;

				picked = c;
				left -= chance;

				if ( left < 0.0f )
					break;

			}

		}

		if ( picked != now && now >= 0 )
			minds_leave ( of, children [ now ] );

		of.state->nodes [ node ].at = static_cast < int8_t > ( picked );

		if ( picked < 0 )
			return mind_answer::FAILED;

		mind_answer said = minds_step ( of, children [ picked ] );

		if ( said != mind_answer::FAILED )
			return said;

		tried |= 1u << static_cast < uint32_t > ( picked );
		of.state->nodes [ node ].at = MINDS_NONE;

	}

	return mind_answer::FAILED;

}

play::mind_answer play::minds_act ( mind_run& of, int32_t node ) {

	for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ )
		if ( of.state->acts [ a ] == node && of.answers [ a ] != 0 )
			return of.answers [ a ] == static_cast < uint32_t > ( mind_answer::DONE ) ? mind_answer::DONE : mind_answer::FAILED;

	return mind_answer::RUNNING;

}

void play::minds_gather ( const mind_run& of, int32_t ( &out ) [ MINDS_ACTS_MOST ] ) {

	int32_t count = 0;

	for ( int32_t& one : out )
		one = MINDS_NONE;

	for ( int32_t i = 0; i < of.state->nodes.count ( ) && count < MINDS_ACTS_MOST; i++ )
		if ( of.state->nodes [ i ].active && ( of.tree->nodes [ i ].kind == mind_kind::ACT || of.tree->nodes [ i ].kind == mind_kind::GO ) )
			out [ count++ ] = i;

}