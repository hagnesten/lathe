#include "play/presenting/presenting.h"
#include "play/characters/characters.h"
#include "play/pinpointing/pinpointing.h"
#include "gui/game/prompting/prompting.h"
#include "world/assets/assets.h"
#include "world/binary/binary.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "world/rosters/rosters.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"

void play::presenting_show ( code::module_output& output, world::world& in, const lathe::ui_page_ask& ask, lathe::ui_page_told& out ) {

	page_run run;

	out = lathe::ui_page_told ( );
	run.in = &in;
	run.stage = static_cast < gui::stage* > ( output.stage );
	run.output = &output;
	run.file = pages_find ( ask.file );
	run.about = world::cells_link ( in, ask.about );
	run.index = ask.index;

	if ( !run.stage || !run.file )
		return;

	run.sheet = &run.file->made;
	presenting_given ( run, stock::text ( ask.given ? ask.given : "" ), nullptr );
	presenting_sheet ( run );

	if ( run.clicked.empty ( ) )
		return;

	run.stage->said.push ( run.clicked );
	out.clicked = run.stage->said.back ( ).get ( );
	out.index = run.clicked_index;

}

void play::presenting_all ( code::module_output& output, world::world& in ) {

	stock::list < world::entity > all;

	if ( !output.stage || in.types.interface_page < 0 )
		return;

	characters_gather ( in, in.types.interface_page, all );

	for ( int32_t i = 1; i < all.count ( ); i++ ) {

		world::entity one = all [ i ];
		lathe::interface_page mine;
		int32_t at = i;

		world::cells_read ( in, one, in.types.interface_page, mine );

		for ( ; at > 0; at-- ) {

			lathe::interface_page theirs;

			world::cells_read ( in, all [ at - 1 ], in.types.interface_page, theirs );

			if ( theirs.order <= mine.order )
				break;

			all [ at ] = all [ at - 1 ];

		}

		all [ at ] = one;

	}

	for ( world::entity one : all ) {

		lathe::interface_page made;
		lathe::ui_page_ask ask;
		lathe::ui_page_told told;

		if ( !world::cells_read ( in, one, in.types.interface_page, made ) || !made.on || world::world_has ( in, one, in.types.interface_panel ) )
			continue;

		ask.file = world::cells_text ( in, made.file );
		ask.about = made.about.valid ( ) ? made.about : world::cells_entity ( one );
		presenting_show ( output, in, ask, told );

	}

}

void play::presenting_check ( telling_state& telling, const world::world& in ) {

	stock::list < stock::text > lines;

	if ( !pages_waiting ( lines ) )
		return;

	for ( const stock::text& line : lines )
		telling_warn ( telling, in, line );

}

void play::presenting_given ( page_run& run, const stock::text& from, const page_run* above ) {

	int32_t at = 0;

	while ( at < from.size ( ) ) {

		int32_t end = from.find ( ";", at );

		end = end < 0 ? from.size ( ) : end;

		stock::text part = from.part ( at, end - at );
		int32_t mark = part.find ( "=" );
		int32_t first = 0;
		page_given made;

		at = end + 1;

		while ( first < mark && part [ first ] == ' ' )
			first++;

		if ( mark <= first )
			continue;

		made.name = part.part ( first, mark - first );
		made.words = part.part ( mark + 1, part.size ( ) - mark - 1 );

		if ( above ) {

			page_run asker = *above;

			made.words = presenting_fill ( asker, made.words );

		}

		for ( page_given& one : run.given ) {

			if ( !( one.name == made.name ) )
				continue;

			one = made;
			made.name = stock::text ( );

			break;

		}

		if ( !made.name.empty ( ) )
			run.given.push ( made );

	}

}

void play::presenting_sheet ( page_run& run ) {

	stock::list < page_given > stronger = stock::move ( run.given );

	run.given.clear ( );
	presenting_given ( run, run.sheet->given, nullptr );

	for ( const page_given& one : stronger ) {

		bool known = false;

		for ( page_given& held : run.given ) {

			if ( !( held.name == one.name ) )
				continue;

			held.words = one.words;
			known = true;

		}

		if ( !known )
			run.given.push ( one );

	}

	for ( int32_t i = 0; i < run.sheet->nodes.count ( ); i = run.sheet->nodes [ i ].end )
		presenting_node ( run, i );

}

void play::presenting_node ( page_run& run, int32_t node ) {

	const page_node& of = run.sheet->nodes [ node ];
	bool wide = run.stage->ui.width >= run.stage->ui.height * PRESENTING_WIDE;

	if ( ( of.view == 1 && !wide ) || ( of.view == 2 && wide ) )
		return;

	if ( of.repeat.empty ( ) || of.kind == page_kind::LIST ) {

		presenting_each ( run, node, run.index );

		return;

	}

	world::entity about = run.about;
	int32_t index = run.index;

	if ( of.repeat.starts ( "every " ) ) {

		stock::list < world::entity > all;
		int32_t type = world::types_find ( run.in->types, of.repeat.get ( ) + 6 );

		if ( type >= 0 )
			characters_gather ( *run.in, type, all );
		else if ( !run.drafts )
			pages_say ( *run.file, stock::writer ( ).add ( "there is no component " ).add ( of.repeat.get ( ) + 6 ).take ( ) );

		for ( int32_t i = 0; i < all.count ( ) && i < PRESENTING_REPEATS_MOST; i++ ) {

			run.about = all [ i ];
			run.index = i;
			presenting_each ( run, node, i );

		}

		if ( run.drafts && all.empty ( ) )
			presenting_each ( run, node, 0 );

	} else {

		int32_t count = static_cast < int32_t > ( stock::clamp ( presenting_number ( run, of.repeat, run.drafts ? 3.0 : 0.0 ), 0.0, static_cast < double > ( PRESENTING_REPEATS_MOST ) ) );

		for ( int32_t i = 0; i < count; i++ ) {

			run.index = i;
			presenting_each ( run, node, i );

		}

	}

	run.about = about;
	run.index = index;

}

void play::presenting_each ( page_run& run, int32_t node, int32_t index ) {

	const page_node& of = run.sheet->nodes [ node ];
	world::entity about = run.about;

	if ( !of.about.empty ( ) ) {

		page_value found = presenting_value ( run, of.about );

		if ( !run.drafts && ( !found.linked || !found.link.valid ( ) ) )
			return;

		run.about = found.linked && found.link.valid ( ) ? found.link : run.about;

	}

	if ( run.drafts || presenting_holds ( run, of.shown ) ) {

		bool off = !run.drafts && !run.stage->disabled && !presenting_holds ( run, of.enabled );

		run.stage->disabled = run.stage->disabled || off;
		presenting_one ( run, node, index );

		if ( off )
			run.stage->disabled = false;

	}

	run.about = about;

}

void play::presenting_one ( page_run& run, int32_t node, int32_t index ) {

	const page_node& of = run.sheet->nodes [ node ];
	gui::stage& stage = *run.stage;
	lathe::ui_result got;

	if ( of.kind == page_kind::PART )
		return presenting_part ( run, node, index );

	if ( !presenting_item ( run, node, index, got ) )
		return;

	if ( run.places )
		run.places->push ( { node, stage.last } );

	presenting_shape ( run, of );

	if ( of.kind == page_kind::LIST ) {

		int32_t before = run.index;

		for ( int32_t i = got.first; i < got.last; i++ ) {

			run.index = i;

			for ( int32_t child = node + 1; child < of.end; child = run.sheet->nodes [ child ].end )
				presenting_node ( run, child );

		}

		run.index = before;

	} else {

		for ( int32_t child = node + 1; child < of.end; child = run.sheet->nodes [ child ].end )
			presenting_node ( run, child );

	}

	if ( pages_holds ( of.kind ) ) {

		lathe::ui_item close;
		lathe::ui_result closed;

		close.kind = lathe::ui_kind::END;
		gui::stage_add ( stage, close, closed );

	}

	presenting_after ( run, of, index, got );

}

bool play::presenting_item ( page_run& run, int32_t node, int32_t index, lathe::ui_result& got ) {

	const lathe::ui_kind kinds [ static_cast < int32_t > ( page_kind::COUNT ) ] = { lathe::ui_kind::COLUMN, lathe::ui_kind::ROW, lathe::ui_kind::PANEL, lathe::ui_kind::GRID, lathe::ui_kind::SCROLLER, lathe::ui_kind::LIST, lathe::ui_kind::SCREEN, lathe::ui_kind::MARKER, lathe::ui_kind::TIP, lathe::ui_kind::LABEL, lathe::ui_kind::BUTTON, lathe::ui_kind::CHECK, lathe::ui_kind::SLIDER, lathe::ui_kind::PICTURE, lathe::ui_kind::PROGRESS, lathe::ui_kind::PROMPT, lathe::ui_kind::SPACE, lathe::ui_kind::SPACE, lathe::ui_kind::RICH, lathe::ui_kind::FLOW, lathe::ui_kind::MENU };
	const page_node& of = run.sheet->nodes [ node ];
	stock::text key = of.name.empty ( ) ? stock::writer ( ).add ( pages_kind_name ( of.kind ) ).letter ( ' ' ).number ( node ).take ( ) : of.name;
	stock::text words;
	lathe::ui_item made;

	if ( run.drafts && ( of.kind == page_kind::TIP || of.kind == page_kind::MENU ) && ( run.open < node || run.open >= of.end ) )
		return false;

	made.kind = run.drafts && ( of.kind == page_kind::TIP || of.kind == page_kind::MENU ) ? lathe::ui_kind::PANEL : kinds [ static_cast < int32_t > ( of.kind ) ];
	made.key = key.get ( );
	made.index = index;

	if ( of.kind == page_kind::PICTURE )
		words = presenting_fill ( run, of.file );
	else if ( of.kind == page_kind::LABEL || of.kind == page_kind::BUTTON || of.kind == page_kind::CHECK )
		words = presenting_fill ( run, of.words );

	if ( of.kind == page_kind::RICH ) {

		run.marked = true;
		words = presenting_fill ( run, of.words );
		run.marked = false;

	}

	made.words = words.get ( );
	made.width = of.width;
	made.height = of.height;

	if ( of.kind == page_kind::GRID )
		made.value = of.columns;

	if ( of.kind == page_kind::LIST ) {

		made.value = of.columns;
		made.height = of.height > 0.0f ? of.height : 32.0f;
		made.edit_size = static_cast < int32_t > ( stock::clamp ( presenting_number ( run, of.repeat, run.drafts ? 8.0 : 0.0 ), 0.0, 100000000.0 ) );

	}

	if ( of.kind == page_kind::PROMPT )
		made.key = of.words.get ( );

	if ( of.kind == page_kind::CHECK || of.kind == page_kind::SLIDER || of.kind == page_kind::PROGRESS ) {

		double least = presenting_number ( run, of.least, 0.0 );
		double most = presenting_number ( run, of.most, 1.0 );
		double value = presenting_number ( run, of.value, run.drafts ? ( least + most ) * 0.5 : 0.0 );

		made.value = static_cast < float > ( value );
		made.least = static_cast < float > ( least );
		made.most = static_cast < float > ( most );

		if ( of.kind == page_kind::PROGRESS )
			made.value = most > least ? static_cast < float > ( stock::clamp ( ( value - least ) / ( most - least ), 0.0, 1.0 ) ) : 0.0f;

	}

	if ( of.kind == page_kind::SPACE )
		made.value = of.grow;

	if ( of.kind == page_kind::MARKER ) {

		lathe::ui_spot_ask ask;
		lathe::ui_spot spot;

		if ( run.drafts ) {

			spot.at = { 0.5f, 0.5f };
			spot.seen = true;

		} else {

			ask.of = world::cells_entity ( run.about );
			ask.place.y = static_cast < double > ( of.lift );

			if ( !run.about.valid ( ) || !pinpointing_spot ( *run.in, ask, spot ) || ( !of.edge && !spot.seen ) )
				return false;

		}

		made.width = spot.at.x;
		made.height = spot.at.y;
		made.value = of.edge ? 1.0f : 0.0f;

	}

	if ( gui::stage_add ( *run.stage, made, got ) )
		return true;

	if ( !run.drafts || of.kind != page_kind::PROMPT )
		return false;

	words = stock::writer ( ).letter ( '[' ).add ( of.words ).letter ( ']' ).take ( );
	made.kind = lathe::ui_kind::LABEL;
	made.key = key.get ( );
	made.words = words.get ( );

	return gui::stage_add ( *run.stage, made, got );

}

void play::presenting_shape ( page_run& run, const page_node& of ) {

	gui::stage& stage = *run.stage;
	bool floats = of.kind == page_kind::MARKER || of.kind == page_kind::TIP || of.kind == page_kind::MENU || of.kind == page_kind::SCREEN;
	bool holds = pages_holds ( of.kind );

	auto set = [ & ] ( lathe::ui_property what, float a, float b = 0.0f, float c = 0.0f, float d = 0.0f ) {

		const float values [ 4 ] = { a, b, c, d };

		gui::stage_set ( stage, what, values, 4 );

	};

	if ( !of.style.empty ( ) )
		gui::stage_style ( stage, presenting_fill ( run, of.style ).get ( ) );

	if ( !floats && of.kind != page_kind::GRID && of.kind != page_kind::LIST && of.kind != page_kind::SPACE && ( of.width > 0.0f || of.height > 0.0f ) ) {

		const gui::node& now = stage.ui.nodes [ stage.last ];
		float scale = stage.scale > 0.0f ? stage.scale : 1.0f;

		set ( lathe::ui_property::SIZE, of.width > 0.0f ? of.width : now.want_width / scale, of.height > 0.0f ? of.height : now.want_height / scale );

	}

	if ( of.grow > 0.0f && of.kind != page_kind::SPACE )
		set ( lathe::ui_property::GROW, of.grow );

	if ( holds && of.gap >= 0.0f && of.kind != page_kind::LIST )
		set ( lathe::ui_property::GAP, of.gap );

	if ( holds && of.padding >= 0.0f )
		set ( lathe::ui_property::PADDING, of.padding );

	if ( holds && of.align > 0 )
		set ( lathe::ui_property::ALIGN, static_cast < float > ( of.align - 1 ) );

	if ( !floats && of.pinned )
		set ( lathe::ui_property::ANCHOR, of.at_x, of.at_y, of.move_x, of.move_y );

	if ( !floats && ( of.fill_x || of.fill_y ) )
		set ( lathe::ui_property::STRETCH, of.fill_x ? 1.0f : 0.0f, of.fill_y ? 1.0f : 0.0f );

	if ( !floats && of.bleed )
		set ( lathe::ui_property::BLEED, 1.0f );

}

void play::presenting_after ( page_run& run, const page_node& of, int32_t index, const lathe::ui_result& got ) {

	gui::stage& stage = *run.stage;

	if ( !of.tip.empty ( ) && of.kind != page_kind::SPACE ) {

		int32_t last = stage.last;
		stock::text words = presenting_fill ( run, of.tip );
		lathe::ui_item made;
		lathe::ui_result shown;

		made.kind = lathe::ui_kind::TIP;
		made.key = "tip";

		if ( gui::stage_add ( stage, made, shown ) ) {

			made.kind = lathe::ui_kind::LABEL;
			made.key = "words";
			made.words = words.get ( );
			gui::stage_add ( stage, made, shown );
			made.kind = lathe::ui_kind::END;
			gui::stage_add ( stage, made, shown );
			stage.last = last;

		}

	}

	if ( run.drafts || ( !got.clicked && !got.changed ) )
		return;

	run.clicked = of.name;
	run.clicked_index = index;

	if ( got.changed )
		presenting_change ( run, of, got );

	if ( !of.press.empty ( ) )
		gui::stage_press ( stage, of.press.get ( ) );

	if ( of.kind == page_kind::RICH && got.clicked && got.link ) {

		stock::text link ( got.link );

		if ( link.starts ( "screen " ) )
			gui::stage_stack ( stage, lathe::ui_verb::PUSH, link.get ( ) + 7 );
		else if ( of.press.empty ( ) )
			gui::stage_press ( stage, link.get ( ) );

	}

	if ( of.kind == page_kind::BUTTON && of.closes )
		gui::stage_stack ( stage, lathe::ui_verb::POP, "" );

	if ( of.kind == page_kind::BUTTON && !of.opens.empty ( ) )
		gui::stage_stack ( stage, lathe::ui_verb::PUSH, of.opens.get ( ) );

}

void play::presenting_change ( page_run& run, const page_node& of, const lathe::ui_result& got ) {

	double value = static_cast < double > ( got.value );

	if ( !of.value.starts ( "choice." ) || !run.output->choice_ask )
		return;

	run.output->choice_ask ( run.output->desk, of.kind == page_kind::CHECK ? lathe::choice_act::SET_SWITCH : lathe::choice_act::SET_NUMBER, of.value.get ( ) + 7, &value, nullptr );

}

void play::presenting_part ( page_run& run, int32_t node, int32_t index ) {

	const page_node& of = run.sheet->nodes [ node ];
	page_run inner;

	if ( run.depth >= PRESENTING_DEPTH_MOST ) {

		pages_say ( *run.file, stock::text ( "pages lie in each other more than 8 deep; does one hold itself?" ) );

		return;

	}

	inner.file = pages_find ( presenting_fill ( run, of.file ).get ( ) );

	if ( !inner.file )
		return;

	stock::text key = stock::writer ( ).add ( "part " ).number ( node ).take ( );
	lathe::ui_item made;
	lathe::ui_result got;

	inner.in = run.in;
	inner.stage = run.stage;
	inner.output = run.output;
	inner.sheet = &inner.file->made;
	inner.about = run.about;
	inner.index = run.index;
	inner.depth = run.depth + 1;
	inner.drafts = run.drafts;
	presenting_given ( inner, of.given, &run );
	made.kind = lathe::ui_kind::COLUMN;
	made.key = key.get ( );
	made.index = index;

	if ( !gui::stage_add ( *run.stage, made, got ) )
		return;

	if ( run.places )
		run.places->push ( { node, run.stage->last } );

	presenting_shape ( run, of );
	presenting_sheet ( inner );
	made.kind = lathe::ui_kind::END;
	gui::stage_add ( *run.stage, made, got );

	if ( inner.clicked.empty ( ) )
		return;

	run.clicked = of.name.empty ( ) ? inner.clicked : stock::writer ( ).add ( of.name ).letter ( '/' ).add ( inner.clicked ).take ( );
	run.clicked_index = of.repeat.empty ( ) ? inner.clicked_index : index;

}

stock::text play::presenting_fill ( page_run& run, const stock::text& from ) {

	stock::text source = from;
	stock::writer out;

	if ( from.starts ( "#" ) )
		source = stock::text ( gui::stage_say ( *run.stage, from.get ( ) + 1, nullptr, 0, false, 0 ) );

	for ( int32_t i = 0; i < source.size ( ); i++ ) {

		int32_t end = source [ i ] == '{' ? source.find ( "}", i ) : -1;

		if ( end < 0 ) {

			out.letter ( source [ i ] );

			continue;

		}

		stock::text inside = source.part ( i + 1, end - i - 1 );
		int32_t mark = inside.find ( ":" );
		int32_t digits = -1;

		i = end;

		if ( inside.starts ( "@" ) ) {

			if ( run.marked ) {

				out.add ( "[prompt " ).add ( inside.get ( ) + 1 ).letter ( ']' );

				continue;

			}

			stock::text prompt ( gui::prompting_words ( *run.stage, inside.get ( ) + 1 ) );

			if ( prompt.empty ( ) && run.drafts )
				out.letter ( '[' ).add ( inside.get ( ) + 1 ).letter ( ']' );
			else
				out.add ( prompt );

			continue;

		}

		if ( mark >= 0 && mark + 1 < inside.size ( ) && inside [ mark + 1 ] >= '0' && inside [ mark + 1 ] <= '9' )
			digits = inside [ mark + 1 ] - '0';

		page_value found = presenting_value ( run, mark >= 0 ? inside.part ( 0, mark ) : inside );

		if ( found.found && run.marked ) {

			stock::writer said;

			presenting_say ( found, digits, said );

			stock::text safe = said.take ( );

			for ( int32_t k = 0; k < safe.size ( ); k++ ) {

				if ( safe [ k ] == '[' )
					out.letter ( '[' );

				out.letter ( safe [ k ] );

			}

			continue;

		}

		if ( found.found )
			presenting_say ( found, digits, out );
		else if ( run.drafts )
			out.letter ( '{' ).add ( inside ).letter ( '}' );

	}

	return out.take ( );

}

void play::presenting_say ( const page_value& from, int32_t digits, stock::writer& out ) {

	if ( from.wordy ) {

		out.add ( from.words );

		return;

	}

	int32_t places = digits < 0 ? 2 : stock::min ( digits, PRESENTING_DIGITS_MOST );
	int64_t scale = 1;

	for ( int32_t i = 0; i < places; i++ )
		scale *= 10;

	if ( !stock::is_finite ( from.number ) || stock::abs ( from.number ) > 1.0e12 ) {

		out.real ( from.number );

		return;

	}

	int64_t whole = static_cast < int64_t > ( stock::floor ( stock::abs ( from.number ) * static_cast < double > ( scale ) + 0.5 ) );
	int64_t part = whole % scale;

	out.add ( from.number < 0.0 && whole > 0 ? "-" : "" ).number ( whole / scale );

	if ( places == 0 || ( digits < 0 && part == 0 ) )
		return;

	out.letter ( '.' );

	for ( int64_t unit = scale / 10; unit > 0; unit /= 10 ) {

		out.letter ( static_cast < char > ( '0' + part / unit % 10 ) );

		if ( digits < 0 && part % unit == 0 )
			break;

	}

}

double play::presenting_number ( page_run& run, const stock::text& from, double fallback ) {

	if ( from.empty ( ) )
		return fallback;

	page_value found = presenting_value ( run, from );

	return found.found && stock::is_finite ( found.number ) ? found.number : fallback;

}

bool play::presenting_holds ( page_run& run, const stock::text& from ) {

	if ( from.empty ( ) )
		return true;

	page_value found = presenting_value ( run, from );

	return found.found && ( found.linked ? found.link.valid ( ) : found.wordy ? !found.words.empty ( ) : found.number != 0.0 );

}

int32_t play::presenting_split ( const stock::text& from, const char* mark, bool last ) {

	int32_t size = stock::length ( mark );
	int32_t depth = 0;
	int32_t found = -1;
	bool quoted = false;

	for ( int32_t i = 0; i < from.size ( ); i++ ) {

		char letter = from [ i ];

		if ( letter == '\'' )
			quoted = !quoted;

		if ( quoted )
			continue;

		depth += letter == '[' || letter == '(' ? 1 : letter == ']' || letter == ')' ? -1 : 0;

		if ( depth != 0 || i == 0 || i + size >= from.size ( ) || !stock::starts ( from.get ( ) + i, mark ) )
			continue;

		found = i;

		if ( !last )
			return found;

	}

	return found;

}

play::page_value play::presenting_value ( page_run& run, const stock::text& from ) {

	const char* sides [ 8 ] = { " or ", " and ", " >= ", " <= ", " != ", " == ", " > ", " < " };
	int32_t first = 0;
	int32_t end = from.size ( );
	page_value out;

	while ( first < end && from [ first ] == ' ' )
		first++;

	while ( end > first && from [ end - 1 ] == ' ' )
		end--;

	stock::text word = from.part ( first, end - first );

	if ( word.empty ( ) )
		return out;

	for ( int32_t i = 0; i < 8; i++ ) {

		int32_t at = presenting_split ( word, sides [ i ], false );
		int32_t size = stock::length ( sides [ i ] );

		if ( at < 0 )
			continue;

		stock::text left = word.part ( 0, at );
		stock::text right = word.part ( at + size, word.size ( ) - at - size );

		out.found = true;

		if ( i < 2 ) {

			bool holds = presenting_holds ( run, left );

			out.number = ( i == 0 ? holds || presenting_holds ( run, right ) : holds && presenting_holds ( run, right ) ) ? 1.0 : 0.0;

			return out;

		}

		page_value a = presenting_value ( run, left );
		page_value b = presenting_value ( run, right );

		out.found = a.found && b.found;
		out.number = out.found && presenting_compare ( a, b, i - 2 ) ? 1.0 : 0.0;

		return out;

	}

	for ( int32_t level = 0; level < 2; level++ ) {

		int32_t a = presenting_split ( word, level ? " * " : " + ", true );
		int32_t b = presenting_split ( word, level ? " / " : " - ", true );
		int32_t at = stock::max ( a, b );

		if ( at < 0 )
			continue;

		page_value left = presenting_value ( run, word.part ( 0, at ) );
		page_value right = presenting_value ( run, word.part ( at + 3, word.size ( ) - at - 3 ) );

		out.found = left.found && right.found;

		if ( level == 0 )
			out.number = b > a ? left.number - right.number : left.number + right.number;
		else
			out.number = a > b ? left.number * right.number : right.number != 0.0 ? left.number / right.number : 0.0;

		return out;

	}

	if ( word [ 0 ] == '!' ) {

		out.found = true;
		out.number = presenting_holds ( run, word.part ( 1, word.size ( ) - 1 ) ) ? 0.0 : 1.0;

		return out;

	}

	if ( word [ 0 ] == '(' && word [ word.size ( ) - 1 ] == ')' )
		return presenting_value ( run, word.part ( 1, word.size ( ) - 2 ) );

	if ( word [ 0 ] == '\'' && word.size ( ) > 1 && word [ word.size ( ) - 1 ] == '\'' ) {

		out.found = true;
		out.wordy = true;
		out.words = word.part ( 1, word.size ( ) - 2 );

		return out;

	}

	if ( word == "true" || word == "false" ) {

		out.found = true;
		out.number = word == "true" ? 1.0 : 0.0;

		return out;

	}

	stock::scanned number = stock::scan_real ( word.get ( ), word.size ( ), out.number );

	if ( number.fine && number.used == word.size ( ) ) {

		out.found = true;

		return out;

	}

	out = presenting_path ( run, run.about, word, 0 );

	if ( !out.found && !run.drafts && run.about.valid ( ) )
		pages_say ( *run.file, stock::writer ( ).add ( "nothing to read at " ).add ( word ).take ( ) );

	return out;

}

bool play::presenting_compare ( const page_value& a, const page_value& b, int32_t how ) {

	if ( a.linked && b.linked )
		return ( a.link == b.link ) == ( how == 3 ) && how >= 2 && how <= 3;

	if ( !b.words.empty ( ) || ( a.wordy && b.wordy ) ) {

		if ( how == 2 )
			return !( a.words == b.words );

		if ( how == 3 )
			return a.words == b.words;

	}

	const bool results [ 6 ] = { a.number >= b.number, a.number <= b.number, a.number != b.number, a.number == b.number, a.number > b.number, a.number < b.number };

	return results [ how ];

}

play::page_value play::presenting_path ( page_run& run, world::entity about, const stock::text& path, int32_t depth ) {

	world::world& in = *run.in;
	page_value out;
	int32_t end = 0;

	if ( path.starts ( "$" ) )
		return presenting_word ( run, path );

	while ( end < path.size ( ) && path [ end ] != '.' && path [ end ] != '[' )
		end++;

	stock::text head = path.part ( 0, end );
	stock::text rest = path.part ( end, path.size ( ) - end );

	if ( head == "about" ) {

		out.found = true;
		out.linked = true;
		out.link = about;

		return rest.size ( ) > 1 && depth < PRESENTING_LINKS_MOST ? presenting_path ( run, about, rest.part ( 1, rest.size ( ) - 1 ), depth + 1 ) : out;

	}

	if ( head == "choice" && rest.size ( ) > 1 )
		return presenting_choice ( run, rest.part ( 1, rest.size ( ) - 1 ) );

	int32_t type = world::types_find ( in.types, head.get ( ) );
	const world::type_record* record = world::types_at ( in.types, type );

	if ( !record )
		return out;

	if ( record->role == world::type_role::ROW )
		return presenting_row ( run, type, rest );

	const uint8_t* cell = record->role == world::type_role::RESOURCE ? world::resource_read ( in, type ) : about.valid ( ) ? world::world_read ( in, about, type ) : nullptr;

	if ( rest.empty ( ) || !cell ) {

		out.found = rest.empty ( );
		out.number = cell || ( record->role != world::type_role::RESOURCE && about.valid ( ) && world::world_has ( in, about, type ) ) ? 1.0 : 0.0;

		return out;

	}

	return presenting_field ( run, *record, cell, rest, depth );

}

play::page_value play::presenting_word ( const page_run& run, const stock::text& name ) {

	page_value out;

	if ( name.size ( ) == 1 ) {

		out.found = true;
		out.number = static_cast < double > ( run.index );

		return out;

	}

	for ( const page_given& one : run.given ) {

		if ( !( one.name == name.get ( ) + 1 ) )
			continue;

		stock::scanned number = stock::scan_real ( one.words.get ( ), one.words.size ( ), out.number );

		out.found = true;
		out.words = one.words;
		out.wordy = !number.fine || number.used != one.words.size ( );
		out.number = out.wordy ? 0.0 : out.number;

		if ( !out.wordy )
			out.words = stock::text ( );

	}

	return out;

}

play::page_value play::presenting_choice ( const page_run& run, const stock::text& name ) {

	page_value out;
	const char* words = nullptr;
	auto ask = run.output ? run.output->choice_ask : nullptr;

	if ( !ask )
		return out;

	void* desk = run.output->desk;

	out.found = true;

	if ( ask ( desk, lathe::choice_act::NUMBER, name.get ( ), &out.number, &words ) || ask ( desk, lathe::choice_act::SWITCH, name.get ( ), &out.number, &words ) )
		return out;

	out.number = 0.0;
	out.wordy = ask ( desk, lathe::choice_act::WORDS, name.get ( ), &out.number, &words );
	out.words = stock::text ( out.wordy && words ? words : "" );
	out.found = out.wordy;

	return out;

}

bool play::presenting_index ( page_run& run, stock::text& rest, page_value& out ) {

	int32_t depth = 0;

	for ( int32_t i = 0; i < rest.size ( ); i++ ) {

		depth += rest [ i ] == '[' ? 1 : rest [ i ] == ']' ? -1 : 0;

		if ( depth > 0 )
			continue;

		out = presenting_value ( run, rest.part ( 1, i - 1 ) );
		rest = rest.part ( i + 1, rest.size ( ) - i - 1 );

		return out.found;

	}

	return false;

}

play::page_value play::presenting_row ( page_run& run, int32_t type, const stock::text& from ) {

	const world::world& in = *run.in;
	const world::roster* rows = world::rosters_at ( in, type );
	stock::text rest = from;
	page_value key;
	page_value out;
	lathe::row_value read;
	int32_t table = type;
	int32_t index = -1;

	if ( !rows )
		return out;

	if ( rest == ".count" ) {

		out.found = true;
		out.number = static_cast < double > ( rows->count );

		return out;

	}

	if ( rest.empty ( ) || rest [ 0 ] != '[' || !presenting_index ( run, rest, key ) || !( key.number >= 0.0 && key.number <= 4294967295.0 ) )
		return out;

	if ( key.wordy ) {

		index = world::rosters_find ( *rows, key.words.get ( ) );

	} else {

		index = world::rosters_marked ( in, static_cast < uint32_t > ( key.number ), table );
		index = index >= 0 && table == type ? index : key.number < static_cast < double > ( rows->count ) ? static_cast < int32_t > ( key.number ) : -1;

	}

	if ( index < 0 || index >= rows->count ) {

		out.found = true;
		out.wordy = true;

		return out;

	}

	if ( rest.empty ( ) || rest == ".key" ) {

		out.found = true;
		out.wordy = true;
		out.words = rows->keys [ index ];

		return out;

	}

	out.found = world::rosters_read ( in, type, index, rest.part ( 1, rest.size ( ) - 1 ), read );
	out.number = read.number;

	const char* path = read.file.key != 0 ? world::assets_path ( in, read.file.key ) : nullptr;

	out.words = stock::text ( path ? path : read.words ? read.words : "" );

	const world::field_record* field = world::types_field ( in.types.types [ type ], rest.get ( ) + 1 );

	out.wordy = !out.words.empty ( ) || ( field && ( field->kind == world::field_kind::LABEL || field->kind == world::field_kind::ASSET ) );

	return out;

}

play::page_value play::presenting_field ( page_run& run, const world::type_record& of, const uint8_t* cell, const stock::text& from, int32_t depth ) {

	const world::world& in = *run.in;
	const world::type_record* record = &of;
	stock::text rest = from;
	page_value out;

	while ( record && rest.size ( ) > 1 && rest [ 0 ] == '.' ) {

		int32_t end = 1;

		while ( end < rest.size ( ) && rest [ end ] != '.' && rest [ end ] != '[' )
			end++;

		const world::field_record* field = world::types_field ( *record, rest.part ( 1, end - 1 ).get ( ) );

		if ( !field )
			return out;

		const uint8_t* at = cell + field->offset;
		world::field_kind kind = field->kind;
		int32_t inner = field->record;
		int32_t count = field->count;
		int32_t each = count > 0 ? world::field_bytes ( in.types, *field ) / count : 0;

		rest = rest.part ( end, rest.size ( ) - end );

		if ( kind == world::field_kind::BUFFER ) {

			world::store_handle handle;

			stock::bytes_copy ( &handle, at, sizeof ( handle ) );

			const world::type_record* item = field->item_record >= 0 ? world::types_at ( in.types, field->item_record ) : nullptr;

			kind = field->item;
			inner = field->item_record;
			at = world::store_bytes ( in.data, handle );
			each = item ? item->size : world::field_size ( kind );
			count = at && each > 0 ? world::store_size ( in.data, handle ) / each : 0;

		}

		if ( rest == ".count" && ( count != 1 || field->kind == world::field_kind::BUFFER ) ) {

			out.found = true;
			out.number = static_cast < double > ( count );

			return out;

		}

		if ( !rest.empty ( ) && rest [ 0 ] == '[' ) {

			page_value index;

			if ( !presenting_index ( run, rest, index ) || !( index.number >= 0.0 ) || index.number >= static_cast < double > ( count ) )
				return out;

			at += static_cast < int64_t > ( index.number ) * each;

		} else if ( field->kind == world::field_kind::BUFFER ) {

			return out;

		}

		if ( kind == world::field_kind::RECORD ) {

			record = world::types_at ( in.types, inner );
			cell = at;

			continue;

		}

		out = presenting_leaf ( in, kind, *field, at );

		if ( rest.empty ( ) )
			return out;

		if ( !out.linked || rest [ 0 ] != '.' || depth >= PRESENTING_LINKS_MOST )
			return page_value ( );

		return presenting_path ( run, out.link, rest.part ( 1, rest.size ( ) - 1 ), depth + 1 );

	}

	return out;

}

play::page_value play::presenting_leaf ( const world::world& in, world::field_kind kind, const world::field_record& field, const uint8_t* at ) {

	page_value out;

	if ( kind == world::field_kind::TEXT ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, at, sizeof ( handle ) );

		const char* words = world::store_text ( in.data, handle );

		out.found = true;
		out.wordy = true;
		out.words = stock::text ( words ? words : "" );

	} else if ( kind == world::field_kind::ENTITY ) {

		lathe::entity link;

		stock::bytes_copy ( &link, at, sizeof ( link ) );
		out.found = true;
		out.linked = true;
		out.link = world::cells_link ( in, link );
		out.number = out.link.valid ( ) ? 1.0 : 0.0;

	} else if ( kind == world::field_kind::ASSET ) {

		uint64_t key = 0;

		stock::bytes_copy ( &key, at, 8 );

		const char* path = key != 0 ? world::assets_path ( in, key ) : nullptr;

		out.found = true;
		out.wordy = true;
		out.words = stock::text ( path ? path : "" );

	} else if ( world::binary_numeric ( kind ) ) {

		out.found = true;
		out.number = world::binary_number ( at, kind );

		if ( out.number >= 0.0 && out.number < static_cast < double > ( field.names.count ( ) ) )
			out.words = field.names [ static_cast < int32_t > ( out.number ) ];

		out.wordy = !out.words.empty ( );

	}

	return out;

}