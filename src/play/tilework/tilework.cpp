#include "play/tilework/tilework.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

constinit play::tilework_hold play::tilework_now;

const play::tilework_file* play::tilework_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::text full = animation::shelf_full ( path );
	stock::spin_hold held ( tilework_now.guard );

	if ( !tilework_now.open )
		tilework_now.open = stock::create < tilework_shelf > ( stock::memory_tag::ASSETS );

	for ( const tilework_file* one : tilework_now.open->files )
		if ( one->full == full )
			return one;

	tilework_file* made = stock::create < tilework_file > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;

	made->full = full;

	if ( content::mounting_load ( full, bytes ) != os::file_error::NONE )
		made->problem = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );
	else if ( !tilework_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made->rules, made->problem ) )
		made->rules = tilework_rules ( );

	made->hash = stock::hash_bytes ( bytes.data ( ), bytes.count ( ), 1 );
	tilework_now.open->files.push ( made );

	return made;

}

uint32_t play::tilework_version ( ) {

	return tilework_now.version.load ( );

}

void play::tilework_forget ( const stock::text& full ) {

	stock::spin_hold held ( tilework_now.guard );

	for ( int32_t i = 0; tilework_now.open && i < tilework_now.open->files.count ( ); i++ ) {

		if ( tilework_now.open->files [ i ]->full != full )
			continue;

		stock::destroy ( tilework_now.open->files [ i ] );
		tilework_now.open->files.remove_fast ( i );
		tilework_now.version.add ( 1 );

		return;

	}

}

void play::tilework_close ( ) {

	stock::spin_hold held ( tilework_now.guard );

	if ( !tilework_now.open )
		return;

	for ( tilework_file* one : tilework_now.open->files )
		stock::destroy ( one );

	stock::destroy ( tilework_now.open );
	tilework_now.open = nullptr;

}

bool play::tilework_parse ( const char* letters, int32_t size, tilework_rules& out, stock::text& why ) {

	stock::lines_document read;
	int64_t version = 0;

	out = tilework_rules ( );

	if ( size <= 0 || !stock::lines_read ( letters, size, read ) ) {

		why = size > 0 ? read.problem : stock::text ( "it is empty" );

		return false;

	}

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "tiles" ) || !stock::lines_whole ( read, 0, 2, 1, 1, version ) ) {

		why = stock::text ( "it does not start with lathe tiles 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const char* wrong = tilework_line ( read, line, out );

		if ( !wrong )
			continue;

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( ": " ).add ( wrong ).get ( ) );

		return false;

	}

	return true;

}

const char* play::tilework_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	if ( stock::lines_word_is ( read, line, 0, "tile" ) )
		return tilework_tile_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "run" ) )
		return tilework_run_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "turn" ) )
		return tilework_turn_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "blend" ) )
		return tilework_blend_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "fit" ) )
		return tilework_fit_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "join" ) )
		return tilework_join_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "stamp" ) )
		return tilework_stamp_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "place" ) )
		return tilework_place_line ( read, line, out );

	return "a line starts with tile, run, turn, blend, fit, join, stamp or place";

}

const char* play::tilework_place_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	int64_t tile = 0;
	stock::text pattern;

	if ( stock::lines_tokens ( read, line ) != 3 || !stock::lines_whole ( read, line, 1, 1, TILEWORK_TILE_MOST, tile ) || !stock::lines_words ( read, line, 2, pattern ) || !pattern.ends ( ".pattern" ) )
		return "a place is a tile and the pattern put where it is painted, as place 7 \"patterns/chest.pattern\"";

	tilework_tile& one = tilework_at ( out, static_cast < uint32_t > ( tile ) );

	if ( one.object != TILEWORK_NONE )
		return "a tile places one pattern";

	one.open = true;
	one.object = out.objects.count ( );
	out.objects.push ( pattern );

	return nullptr;

}

const stock::text* play::tilework_object ( const tilework_rules& rules, uint32_t tile ) {

	int32_t object = tilework_of ( rules, tile ).object;

	return object == TILEWORK_NONE ? nullptr : &rules.objects [ object ];

}

const char* play::tilework_tile_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	int64_t tile = 0;

	if ( !stock::lines_whole ( read, line, 1, 1, TILEWORK_TILE_MOST, tile ) )
		return "a tile is a whole number from 1";

	tilework_tile& one = tilework_at ( out, static_cast < uint32_t > ( tile ) );

	if ( count == 3 && stock::lines_word_is ( read, line, 2, "open" ) ) {

		one.open = true;

		return nullptr;

	}

	tilework_form form;

	form.count = ( count - 3 ) / 2;

	if ( !stock::lines_word_is ( read, line, 2, "shape" ) || count % 2 == 0 || form.count < 3 || form.count > TILEWORK_CORNERS_MOST )
		return "a tile is open, or has a shape of 3 to 8 corners, each an x and a y from 0 to 1";

	for ( int32_t i = 0; i < form.count * 2; i++ ) {

		const stock::lines_token* token = stock::lines_token_at ( read, line, 3 + i );
		stock::vector2& corner = form.corners [ i / 2 ];

		if ( token->kind != stock::lines_kind::NUMBER || !( token->number >= 0.0 && token->number <= 1.0 ) )
			return "a corner is an x and a y from 0 to 1";

		( i % 2 == 0 ? corner.x : corner.y ) = static_cast < float > ( token->number );

	}

	if ( !tilework_convex ( form ) )
		return "a shape's corners go around it once, bending the same way at each";

	one.form = out.forms.count ( );
	out.forms.push ( form );

	return nullptr;

}

const char* play::tilework_run_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	int64_t first = 0;
	int64_t last = 0;
	const stock::lines_token* rate = stock::lines_token_at ( read, line, 4 );

	if ( stock::lines_tokens ( read, line ) != 5 || !stock::lines_whole ( read, line, 1, 1, TILEWORK_TILE_MOST, first ) || !stock::lines_whole ( read, line, 2, first, TILEWORK_TILE_MOST, last ) || !stock::lines_word_is ( read, line, 3, "rate" ) || rate->kind != stock::lines_kind::NUMBER || !( rate->number > 0.0 && rate->number <= TILEWORK_RATE_MOST ) )
		return "a run is its first and last tile and a rate above 0 and up to 1000, as run 5 8 rate 6";

	tilework_at ( out, static_cast < uint32_t > ( first ) ).run = out.runs.count ( );
	out.runs.push ( { static_cast < uint32_t > ( first ), static_cast < uint32_t > ( last ), static_cast < float > ( rate->number ) } );

	return nullptr;

}

const char* play::tilework_turn_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	const char* form = "a turn is a tile, a rate above 0 and up to 1000 and the tiles it shows one after another, as turn 5 rate 6 8 9 10 9";
	int32_t count = stock::lines_tokens ( read, line ) - 4;
	int64_t tile = 0;
	const stock::lines_token* rate = stock::lines_token_at ( read, line, 3 );
	tilework_run made;

	if ( count < 1 || count > TILEWORK_STEPS_MOST || !stock::lines_whole ( read, line, 1, 1, TILEWORK_TILE_MOST, tile ) || !stock::lines_word_is ( read, line, 2, "rate" ) || rate->kind != stock::lines_kind::NUMBER || !( rate->number > 0.0 && rate->number <= TILEWORK_RATE_MOST ) )
		return form;

	made.first = made.last = static_cast < uint32_t > ( tile );
	made.rate = static_cast < float > ( rate->number );

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t step = 0;

		if ( !stock::lines_whole ( read, line, 4 + i, 1, TILEWORK_TILE_MOST, step ) )
			return form;

		made.steps.push ( static_cast < uint32_t > ( step ) );

	}

	tilework_at ( out, made.first ).run = out.runs.count ( );
	out.runs.push ( stock::move ( made ) );

	return nullptr;

}

const char* play::tilework_blend_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	tilework_blend made;

	made.edge = count == 3 && stock::lines_word_is ( read, line, 2, "edge" );

	if ( !stock::lines_words ( read, line, 1, made.name ) || ( count != 2 && !made.edge ) )
		return "a blend has a name, then edge if the map's outside counts as part of it";

	out.blends.push ( made );

	return nullptr;

}

const char* play::tilework_fit_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	int64_t tile = 0;
	int64_t weight = 1;
	tilework_fit made;

	if ( out.blends.empty ( ) )
		return "a fit belongs to the blend above it";

	if ( !stock::lines_whole ( read, line, 1, 1, TILEWORK_TILE_MOST, tile ) || ( count != 5 && !( count == 7 && stock::lines_word_is ( read, line, 5, "weight" ) && stock::lines_whole ( read, line, 6, 1, 1000, weight ) ) ) )
		return "a fit is a tile, the cells above, beside and below it, and maybe a weight from 1";

	for ( int32_t i = 0; i < TILEWORK_ROWS; i++ ) {

		if ( !stock::lines_words ( read, line, 2 + i, made.rows [ i ] ) || made.rows [ i ].size ( ) > TILEWORK_ACROSS_MOST )
			return "the cells around a fit are three texts of up to 3 letters";

		for ( int32_t c = 0; c < made.rows [ i ].size ( ); c++ )
			if ( made.rows [ i ] [ c ] != '0' && made.rows [ i ] [ c ] != '1' && made.rows [ i ] [ c ] != '.' )
				return "around a fit, 1 is the same blend, 0 is anything else and . is either";

	}

	tilework_tile& one = tilework_at ( out, static_cast < uint32_t > ( tile ) );

	made.tile = static_cast < uint32_t > ( tile );
	made.blend = out.blends.count ( ) - 1;
	made.weight = static_cast < int32_t > ( weight );

	if ( one.stays || ( one.blend != TILEWORK_NONE && one.blend != made.blend ) )
		return "a tile belongs to one blend, by its fits or by a join";

	one.blend = made.blend;
	out.fits.push ( made );

	return nullptr;

}

const char* play::tilework_join_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	int32_t count = stock::lines_tokens ( read, line );

	if ( out.blends.empty ( ) )
		return "a join belongs to the blend above it";

	if ( count < 2 )
		return "a join lists the tiles that count as the blend but stay as painted";

	for ( int32_t i = 1; i < count; i++ ) {

		int64_t tile = 0;

		if ( !stock::lines_whole ( read, line, i, 1, TILEWORK_TILE_MOST, tile ) )
			return "a join lists the tiles that count as the blend but stay as painted";

		tilework_tile& one = tilework_at ( out, static_cast < uint32_t > ( tile ) );

		if ( one.blend != TILEWORK_NONE )
			return "a tile belongs to one blend, by its fits or by a join";

		one.blend = out.blends.count ( ) - 1;
		one.stays = true;

	}

	return nullptr;

}

const char* play::tilework_stamp_line ( const stock::lines_document& read, int32_t line, tilework_rules& out ) {

	const char* form = "a stamp is its name, how many cells across and down, maybe odd, then its tiles row by row from the top, 0 for none";
	int64_t width = 0;
	int64_t height = 0;
	tilework_stamp made;

	if ( !stock::lines_words ( read, line, 1, made.name ) || made.name.empty ( ) || !stock::lines_whole ( read, line, 2, 1, TILEWORK_STAMP_SIDE, width ) || !stock::lines_whole ( read, line, 3, 1, TILEWORK_STAMP_SIDE, height ) )
		return form;

	if ( tilework_stamp_find ( out, made.name.get ( ) ) )
		return "two stamps have the same name";

	made.width = static_cast < int32_t > ( width );
	made.height = static_cast < int32_t > ( height );
	made.odd = stock::lines_word_is ( read, line, 4, "odd" );
	made.cells.fill ( made.width * made.height, 0u );

	int32_t first = made.odd ? 5 : 4;

	if ( stock::lines_tokens ( read, line ) != first + made.cells.count ( ) )
		return form;

	for ( int32_t i = 0; i < made.cells.count ( ); i++ ) {

		int64_t tile = 0;

		if ( !stock::lines_whole ( read, line, first + i, 0, TILEWORK_TILE_MOST, tile ) )
			return form;

		made.cells [ ( made.height - 1 - i / made.width ) * made.width + i % made.width ] = static_cast < uint32_t > ( tile );

	}

	out.stamps.push ( stock::move ( made ) );

	return nullptr;

}

const play::tilework_stamp* play::tilework_stamp_find ( const tilework_rules& rules, const char* name ) {

	for ( const tilework_stamp& one : rules.stamps )
		if ( one.name == name )
			return &one;

	return nullptr;

}

void play::tilework_stamp_write ( const tilework_stamp& stamp, stock::lines_writer& out ) {

	stock::lines_word ( out, "stamp" );
	stock::lines_text ( out, stamp.name.get ( ) );
	stock::lines_integer ( out, stamp.width );
	stock::lines_integer ( out, stamp.height );

	if ( stamp.odd )
		stock::lines_word ( out, "odd" );

	for ( int32_t row = stamp.height - 1; row >= 0; row-- )
		for ( int32_t column = 0; column < stamp.width; column++ )
			stock::lines_integer ( out, stamp.cells [ row * stamp.width + column ] );

	stock::lines_end ( out );

}

bool play::tilework_convex ( tilework_form& form ) {

	float area = 0.0f;

	for ( int32_t i = 0; i < form.count; i++ ) {

		stock::vector2 a = form.corners [ i ];
		stock::vector2 b = form.corners [ ( i + 1 ) % form.count ];

		area += a.x * b.y - a.y * b.x;

	}

	if ( area < 0.0f )
		for ( int32_t i = 0; i < form.count / 2; i++ )
			stock::swap ( form.corners [ i ], form.corners [ form.count - 1 - i ] );

	for ( int32_t i = 0; i < form.count; i++ ) {

		stock::vector2 along = form.corners [ ( i + 1 ) % form.count ] - form.corners [ i ];

		for ( int32_t k = 2; k < form.count; k++ ) {

			stock::vector2 away = form.corners [ ( i + k ) % form.count ] - form.corners [ i ];

			if ( !( along.x * away.y - along.y * away.x > 0.0f ) )
				return false;

		}

	}

	return true;

}

void play::tilework_write ( const tilework_rules& rules, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "tiles" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( int32_t i = 0; i < rules.tiles.count ( ); i++ ) {

		const tilework_tile& one = rules.tiles [ i ];

		if ( one.object != TILEWORK_NONE ) {

			stock::lines_word ( out, "place" );
			stock::lines_integer ( out, i );
			stock::lines_text ( out, rules.objects [ one.object ].get ( ) );
			stock::lines_end ( out );

		} else if ( one.open ) {

			stock::lines_word ( out, "tile" );
			stock::lines_integer ( out, i );
			stock::lines_word ( out, "open" );
			stock::lines_end ( out );

		}

		if ( one.form == TILEWORK_NONE )
			continue;

		const tilework_form& form = rules.forms [ one.form ];

		stock::lines_word ( out, "tile" );
		stock::lines_integer ( out, i );
		stock::lines_word ( out, "shape" );

		for ( int32_t c = 0; c < form.count; c++ ) {

			stock::lines_number ( out, form.corners [ c ].x );
			stock::lines_number ( out, form.corners [ c ].y );

		}

		stock::lines_end ( out );

	}

	for ( const tilework_run& run : rules.runs ) {

		stock::lines_word ( out, run.steps.empty ( ) ? "run" : "turn" );
		stock::lines_integer ( out, run.first );

		if ( run.steps.empty ( ) )
			stock::lines_integer ( out, run.last );

		stock::lines_word ( out, "rate" );
		stock::lines_number ( out, run.rate );

		for ( uint32_t step : run.steps )
			stock::lines_integer ( out, step );

		stock::lines_end ( out );

	}

	for ( int32_t b = 0; b < rules.blends.count ( ); b++ ) {

		stock::lines_word ( out, "blend" );
		stock::lines_text ( out, rules.blends [ b ].name.get ( ) );

		if ( rules.blends [ b ].edge )
			stock::lines_word ( out, "edge" );

		stock::lines_end ( out );

		for ( const tilework_fit& fit : rules.fits ) {

			if ( fit.blend != b )
				continue;

			stock::lines_word ( out, "fit" );
			stock::lines_integer ( out, fit.tile );

			for ( const stock::text& row : fit.rows )
				stock::lines_text ( out, row.get ( ) );

			if ( fit.weight != 1 ) {

				stock::lines_word ( out, "weight" );
				stock::lines_integer ( out, fit.weight );

			}

			stock::lines_end ( out );

		}

		bool joined = false;

		for ( int32_t i = 0; i < rules.tiles.count ( ); i++ ) {

			if ( rules.tiles [ i ].blend != b || !rules.tiles [ i ].stays )
				continue;

			if ( !joined )
				stock::lines_word ( out, "join" );

			joined = true;
			stock::lines_integer ( out, i );

		}

		if ( joined )
			stock::lines_end ( out );

	}

	for ( const tilework_stamp& stamp : rules.stamps )
		tilework_stamp_write ( stamp, out );

}

play::tilework_tile& play::tilework_at ( tilework_rules& rules, uint32_t tile ) {

	int32_t index = static_cast < int32_t > ( tile );

	if ( index >= rules.tiles.count ( ) )
		rules.tiles.resize ( index + 1 );

	return rules.tiles [ index ];

}

play::tilework_tile play::tilework_of ( const tilework_rules& rules, uint32_t tile ) {

	int32_t index = static_cast < int32_t > ( tile );

	return index < rules.tiles.count ( ) ? rules.tiles [ index ] : tilework_tile ( );

}

uint32_t play::tilework_shown ( const tilework_rules& rules, uint32_t tile, double seconds ) {

	int32_t index = tilework_of ( rules, tile ).run;

	if ( index == TILEWORK_NONE )
		return tile;

	const tilework_run& run = rules.runs [ index ];
	int64_t step = static_cast < int64_t > ( stock::floor ( seconds * static_cast < double > ( run.rate ) ) );

	if ( !run.steps.empty ( ) )
		return run.steps [ static_cast < int32_t > ( step % run.steps.count ( ) ) ];

	return run.first + static_cast < uint32_t > ( step % ( run.last - run.first + 1 ) );

}

bool play::tilework_fits ( const tilework_fit& fit, const tilework_around& around ) {

	for ( int32_t r = 0; r < TILEWORK_ROWS; r++ ) {

		const stock::text& row = fit.rows [ r ];

		if ( row.size ( ) != stock::length ( around.rows [ r ] ) )
			return false;

		for ( int32_t c = 0; c < row.size ( ); c++ )
			if ( row [ c ] != '.' && row [ c ] != around.rows [ r ] [ c ] )
				return false;

	}

	return true;

}

bool play::tilework_alike ( const tilework_fit& a, const tilework_fit& b ) {

	return a.blend == b.blend && a.rows [ 0 ] == b.rows [ 0 ] && a.rows [ 1 ] == b.rows [ 1 ] && a.rows [ 2 ] == b.rows [ 2 ];

}

uint32_t play::tilework_choose ( const tilework_rules& rules, int32_t blend, const tilework_around& around, int32_t x, int32_t y ) {

	const tilework_fit* first = nullptr;
	int32_t total = 0;

	for ( const tilework_fit& fit : rules.fits ) {

		if ( fit.blend != blend || !( first ? tilework_alike ( fit, *first ) : tilework_fits ( fit, around ) ) )
			continue;

		first = first ? first : &fit;
		total += fit.weight;

	}

	if ( !first )
		return 0;

	uint64_t place = static_cast < uint64_t > ( static_cast < uint32_t > ( y ) ) << 32 | static_cast < uint32_t > ( x );
	int32_t left = static_cast < int32_t > ( stock::hash_of ( place ) % static_cast < uint64_t > ( total ) );

	for ( const tilework_fit* fit = first; fit != rules.fits.end ( ); fit++ ) {

		if ( !tilework_alike ( *fit, *first ) )
			continue;

		left -= fit->weight;

		if ( left < 0 )
			return fit->tile;

	}

	return first->tile;

}