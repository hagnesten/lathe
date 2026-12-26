#include "ship/bundle/bundle.h"
#include "code/build/bringing/bringing.h"
#include "play/stocking/stocking.h"
#include "films/files/reading/reading.h"
#include "ship/inlaying/inlaying.h"
#include "ship/player/player.h"
#include "match/levels/levels.h"
#include "code/build/driver/driver.h"
#include "models/lands/plans/plans.h"
#include "models/loading/loading.h"
#include "models/outfits/wearing/wearing.h"
#include "models/splats/opening/opening.h"
#include "models/trees/recipes/recipes.h"
#include "animation/skeletal/carrying/carrying.h"
#include "graphics/boards/boards.h"
#include "graphics/inking/inking.h"
#include "graphics/packing/packing.h"
#include "graphics/pages/pages.h"
#include "graphics/pictures/pictures.h"
#include "jobs/loops/loops.h"
#include "models/stored/stored.h"
#include "maps/loading/loading.h"
#include "content/cooking/serving/serving.h"
#include "content/kinds/kinds.h"
#include "content/sidecars/sidecars.h"
#include "gui/game/sheet/sheet.h"
#include "gui/languages/strings/strings.h"
#include "image/atlas/atlas.h"
#include "image/decoding/decoding.h"
#include "sound/songs/bank/bank.h"
#include "sound/sources/captions/captions.h"
#include "sound/sources/score/score.h"
#include "sound/sources/sets/sets.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/control/control.h"
#include "os/process/subsystem/subsystem.h"
#include "os/process/machine/machine.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/formats/lines/lines.h"
#include "stock/formats/json/json.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool ship::ship_make ( const ship_request& asked, const code::toolset& tools, ship_result& result ) {

	result = ship_result ( );
	result.step_began = os::clock_now ( );

	content::serving_hold served;

	served.open ( asked.content, asked.cache );
	content::serving_speak ( asked.content, asked.strings );

	if ( !manifest_file_name ( asked.name ) )
		return ship_fail ( result, "a game's name must be a plain file name: ", asked.name );

	if ( asked.scene_text.empty ( ) && ( !os::file_exists ( asked.scene ) || os::file_is_folder ( asked.scene ) ) )
		return ship_fail ( result, "there is no scene file ", asked.scene );

	if ( !os::file_is_folder ( asked.module ) )
		return ship_fail ( result, "there is no module folder ", asked.module );

	if ( !asked.actions.empty ( ) && !os::file_exists ( asked.actions ) )
		return ship_fail ( result, "there is no action file ", asked.actions );

	if ( !asked.mixer.empty ( ) && !os::file_exists ( asked.mixer ) )
		return ship_fail ( result, "there is no mixer file ", asked.mixer );

	if ( !os::file_exists ( asked.program ) )
		return ship_fail ( result, "there is no player program ", asked.program );

	code::build_request wanted;
	code::build_result made;

	wanted.name = stock::text ( "game" );
	wanted.folder = asked.build;
	wanted.sdk = asked.sdk;
	wanted.optimize = true;
	wanted.debug_info = false;
	wanted.tests = false;
	wanted.compiler = asked.compiler;

	if ( !code::build_gather_folder ( asked.module, wanted ) || wanted.sources.empty ( ) )
		return ship_fail ( result, "the module folder has no game code: ", asked.module );

	if ( !code::build_module ( tools, wanted, made ) ) {

		result.report = made.report;

		return ship_fail ( result, "the module did not build in ", asked.module );

	}

	ship_step ( result, "Build the code" );

	code::loaded_module importers;

	if ( !ship_importers ( made, importers, result ) || !ship_check ( asked, result ) )
		return false;

	if ( !os::folder_ready ( asked.out ) )
		return ship_fail ( result, "cannot make the folder ", asked.out );

	game_manifest game;
	stock::writer program_name;

	program_name.add ( asked.name ).add ( os::program_suffix ( ) );
	game.name = asked.name;
	game.scene = stock::path_name ( asked.scene );

	if ( asked.content.empty ( ) || !stock::path_within ( asked.scene, asked.content, game.scene_path ) )
		game.scene_path = game.scene;

	game.actions = asked.actions.empty ( ) ? stock::text ( ) : stock::path_name ( asked.actions );
	game.mixer = asked.mixer.empty ( ) || asked.server ? stock::text ( ) : stock::path_name ( asked.mixer );
	game.width = asked.width;
	game.height = asked.height;
	game.windowed = asked.windowed;
	game.console = asked.console;
	game.sketches = asked.server ? play::sketch_shipped::OUT : asked.sketches;
	game.time = asked.time;
	game.rules = asked.rules;
	game.server = asked.server;
	game.layers = asked.layers;
	game.tags = asked.tags;

	if ( !asked.server ) {

		game.parts = asked.parts;
		game.intros = asked.intros;

	}

	if ( !manifest_file_name ( game.scene ) || ( !asked.actions.empty ( ) && !manifest_file_name ( game.actions ) ) || ( !game.mixer.empty ( ) && !manifest_file_name ( game.mixer ) ) )
		return ship_fail ( result, "the scene, action and mixer files need plain names: ", asked.scene );

	stock::text program ( program_name.get ( ), program_name.size ( ) );
	stock::text marked;

	if ( !ship_copy ( asked.program, asked.out, program, result ) )
		return false;

	if ( !code::bringing_drop ( stock::path_join ( asked.out, program ) ) )
		return ship_fail ( result, "cannot take the SDK out of ", program );

	if ( os::system_now ( ) == os::system_kind::WINDOWS && !os::subsystem_set ( stock::path_join ( asked.out, program ), !asked.server, marked ) )
		return ship_fail ( result, "cannot mark the program as one with a window or a console: ", marked );

	if ( !ship_code ( asked, made.library, program, game, result ) )
		return false;

	for ( const stock::text& one : made.ships )
		if ( !ship_copy ( one, asked.out, stock::path_name ( one ), result ) )
			return false;

	if ( asked.scene_text.empty ( ) ) {

		if ( !ship_copy ( asked.scene, asked.out, game.scene, result ) )
			return false;

	} else {

		stock::text written = stock::path_join ( asked.out, game.scene );
		stock::text plain = ship_unnoted ( asked.scene_text );

		if ( os::file_replace ( written, plain.get ( ), plain.size ( ) ) != os::file_error::NONE )
			return ship_fail ( result, "cannot write ", written );

		result.files.push ( written );

	}

	if ( !asked.actions.empty ( ) && !ship_copy ( asked.actions, asked.out, game.actions, result ) )
		return false;

	if ( !asked.server && !asked.style.empty ( ) && !ship_style ( asked, game, result ) )
		return false;

	game.language = asked.language;

	if ( !asked.server && !asked.strings.empty ( ) && !ship_strings ( asked, game, result ) )
		return false;

	if ( !game.mixer.empty ( ) && !ship_copy ( asked.mixer, asked.out, game.mixer, result ) )
		return false;

	stock::text scene_text = asked.scene_text;

	if ( scene_text.empty ( ) ) {

		stock::list < uint8_t > bytes;

		if ( os::file_load ( asked.scene, bytes ) == os::file_error::NONE )
			scene_text = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	}

	ship_step ( result, "Copy the parts" );

	if ( !ship_files ( asked, scene_text, result ) || !ship_intro_files ( asked, result ) || !ship_levels ( asked, result ) )
		return false;

	ship_step ( result, "Find the files" );

	if ( !ship_pack ( asked, result ) || !ship_pack_sums ( asked, game, result ) )
		return false;

	ship_step ( result, "Write the pack" );

	stock::lines_writer written;
	stock::writer manifest_name;

	manifest_write ( game, written );
	manifest_name.add ( asked.name ).add ( MANIFEST_EXTENSION );
	result.game = stock::path_join ( asked.out, stock::text ( manifest_name.get ( ), manifest_name.size ( ) ) );

	if ( os::file_replace ( result.game, written.out.get ( ), written.out.size ( ) ) != os::file_error::NONE )
		return ship_fail ( result, "cannot write ", result.game );

	result.files.push ( result.game );

	player_state trial;
	stock::text why;

	trial.fetches = false;

	if ( !player_open ( trial, result.game, why ) || !player_ticks ( trial, BUNDLE_CHECK_TICKS, nullptr ) )
		return ship_fail ( result, "the shipped game does not run: ", why.empty ( ) ? trial.play.problem : why );

	result.hash = player_hash ( trial );
	result.fine = true;
	ship_step ( result, "Check that it runs" );

	history_ship record;

	ship_record ( asked, result, record );

	if ( !asked.content.empty ( ) )
		history_keep ( asked.content, record, result.record_problem );

	return true;

}

bool ship::ship_code ( const ship_request& asked, const stock::text& library, const stock::text& program, game_manifest& game, ship_result& result ) {

	stock::text beside = stock::writer ( ).add ( BUNDLE_MODULE ).add ( os::library_suffix ( ) ).take ( );
	stock::text older = stock::path_join ( asked.out, stock::writer ( ).add ( asked.name ).add ( MANIFEST_EXTENSION ).take ( ) );
	stock::list < uint8_t > bytes;
	game_manifest before;
	stock::text why;

	result.apart = stock::text ( );
	game.module = program;

	if ( !inlay_file ( stock::path_join ( asked.out, program ), library, result.apart ) ) {

		game.module = beside;

		return ship_copy ( library, asked.out, beside, result );

	}

	bool known = os::file_load ( older, bytes ) == os::file_error::NONE && manifest_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), before, why );

	if ( known && before.module == beside )
		os::file_remove ( stock::path_join ( asked.out, beside ) );

	return true;

}

void ship::ship_step ( ship_result& result, const char* name ) {

	int64_t now = os::clock_now ( );

	result.steps.push ( history_step { stock::text ( name ), static_cast < double > ( now - result.step_began ) / 1.0e9 } );
	result.step_began = now;

}

bool ship::ship_importers ( const code::build_result& made, code::loaded_module& held, ship_result& result ) {

	world::world in;
	world::schedule plan;
	code::module_host host;
	stock::text why;

	if ( made.reflected.importers.empty ( ) && made.reflected.checks.empty ( ) )
		return true;

	world::world_start ( in );
	code::module_host_start ( host, in, plan );

	bool fine = code::load_module ( made.library, 1, held, why ) && code::module_register ( host, held.entry, why );

	code::module_host_stop ( host );

	return fine || ship_fail ( result, "the game's importers and checks cannot be used: ", why );

}

bool ship::ship_check ( const ship_request& asked, ship_result& result ) {

	content::check_levels stops;
	content::asset_links links;
	content::check_memory memory;
	stock::list < content::check_finding > found;
	stock::writer said;
	int32_t count = 0;
	bool any = false;

	for ( int32_t i = 0; i < CHECKING_RULES; i++ ) {

		bool stop = asked.checks.of [ i ] == content::check_level::STOP;

		stops.of [ i ] = stop ? content::check_level::STOP : content::check_level::OFF;
		any = any || stop;

	}

	if ( !any )
		return true;

	if ( !content::links_scan ( links, asked.content ) )
		return ship_fail ( result, "cannot walk ", asked.content );

	content::checking_run ( links, stops, memory, found );

	if ( stops.on ( content::check_rule::APART ) )
		content::checking_apart ( links, asked.parts, found );

	for ( const content::check_finding& one : found ) {

		int32_t at = content::links_find ( links, one.path );

		if ( at < 0 || !links.files [ at ].reached || ++count > BUNDLE_FINDINGS_MOST )
			continue;

		said.add ( count > 1 ? "\n" : "" ).add ( content::checking_line ( one, one.path.part ( links.root.size ( ) + 1, one.path.size ( ) - links.root.size ( ) - 1 ) ) );

	}

	ship_step ( result, "Check the files" );

	if ( count > BUNDLE_FINDINGS_MOST )
		said.add ( "\nand " ).number ( count - BUNDLE_FINDINGS_MOST ).add ( " more" );

	return count == 0 || ship_fail ( result, "the project's checks stop this ship:\n", said.take ( ) );

}

void ship::ship_record ( const ship_request& asked, const ship_result& result, history_ship& out ) {

	out = history_ship ( );
	out.name = asked.name;
	out.server = asked.server;
	out.made = os::calendar_now ( );
	out.steps = result.steps;

	for ( const history_step& one : result.steps )
		out.seconds += one.seconds;

	stock::group < stock::text > there;

	for ( const stock::text& file : result.files ) {

		int64_t size = 0;
		stock::text relative;

		if ( os::file_size ( file, size ) != os::file_error::NONE || !stock::path_relative_to ( stock::path_normalize ( file ), stock::path_normalize ( asked.out ), relative ) || !there.add ( relative ) )
			continue;

		out.files.push ( history_file { relative, size, 0, false } );
		out.total += size;

	}

	for ( const content::billet_size& one : result.pack.sizes )
		out.files.push ( history_file { one.path, one.raw, one.packed, true } );

}

bool ship::ship_fail ( ship_result& result, const char* what, const stock::text& detail ) {

	result.fine = false;
	result.problem = stock::writer ( ).add ( what ).add ( detail ).take ( );

	return false;

}

void ship::ship_scene_files ( const stock::text& scene, stock::list < stock::text >& out ) {

	stock::lines_document read;

	out.clear ( );

	if ( !stock::lines_read ( scene.get ( ), scene.size ( ), read ) )
		return;

	for ( int32_t line = 0; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* value = stock::lines_token_at ( read, line, 2 );

		if ( !value || value->kind != stock::lines_kind::TEXT || value->text_size <= 0 )
			continue;

		stock::text named ( stock::lines_letters ( read, value ), value->text_size );
		stock::text path;
		stock::text part;
		bool model = stock::lines_word_is ( read, line, 1, BUNDLE_MODEL_FIELD );

		image::decoding_split ( models::outfits_bare ( named ), path, part );

		if ( !model && stock::path_extension ( path ).empty ( ) )
			continue;

		if ( out.find ( path ) < 0 )
			out.push ( path );

		stock::text side = image::decoding_side ( path, part );

		if ( !side.empty ( ) && out.find ( side ) < 0 )
			out.push ( side );

	}

}

bool ship::ship_levels ( const ship_request& asked, ship_result& result ) {

	stock::list < os::folder_entry > entries;
	stock::text levels = stock::path_join ( asked.content, stock::text ( BUNDLE_LEVELS ) );

	if ( asked.content.empty ( ) || !os::file_is_folder ( levels ) )
		return true;

	if ( os::folder_list ( levels, entries ) != os::file_error::NONE )
		return ship_fail ( result, "cannot read the folder ", levels );

	for ( const os::folder_entry& one : entries ) {

		net::level_pack level;
		stock::text why;

		if ( !one.folder )
			continue;

		if ( !match::level_make ( asked.content, one.name, level, why ) )
			return ship_fail ( result, "a level cannot be shipped: ", why );

		for ( const net::level_file& file : level.files )
			if ( !os::folder_ready ( stock::path_parent ( stock::path_join ( asked.out, file.path ) ) ) || !ship_copy ( stock::path_join ( asked.content, file.path ), asked.out, file.path, result ) )
				return ship_fail ( result, "cannot ship the level's file ", file.path );

	}

	return true;

}

bool ship::ship_style ( const ship_request& asked, game_manifest& game, ship_result& result ) {

	stock::list < uint8_t > bytes;
	gui::sheet read;
	stock::text why;

	game.style = stock::path_name ( asked.style );

	if ( !manifest_file_name ( game.style ) )
		return ship_fail ( result, "the style sheet needs a plain name: ", asked.style );

	if ( os::file_load ( asked.style, bytes ) != os::file_error::NONE )
		return ship_fail ( result, "there is no style sheet ", asked.style );

	if ( !gui::sheet_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read, why ) )
		return ship_fail ( result, "the style sheet does not read: ", why );

	if ( !ship_copy ( asked.style, asked.out, game.style, result ) )
		return false;

	for ( const gui::sheet_font& font : read.fonts ) {

		stock::text from = stock::path_join ( asked.content, font.path );

		if ( font.path.find ( ".." ) >= 0 || font.path.find ( ":" ) >= 0 || font.path.starts ( "/" ) || asked.content.empty ( ) )
			return ship_fail ( result, "a font the style sheet names must be inside the game's folder: ", font.path );

		if ( !os::file_exists ( from ) )
			return ship_fail ( result, "the style sheet names a font that is not there: ", from );

		ship_pack_file ( asked, font.path, result );

	}

	return true;

}

bool ship::ship_model ( const ship_request& asked, const stock::text& relative, ship_result& result ) {

	models::model shape;
	stock::list < uint8_t > bytes;
	stock::text why;
	stock::text key = content::billet_key ( stock::path_normalize ( relative ) );
	stock::text folder = stock::path_join ( asked.build, BUNDLE_MODELS );

	if ( asked.build.empty ( ) || models::splats_is ( stock::path_join ( asked.content, relative ) ) || !models::model_load ( stock::path_join ( asked.content, relative ), shape, why ) || !models::stored_write ( shape, bytes ) )
		return false;

	stock::text made = stock::path_join ( folder, stock::writer ( ).hex ( stock::hash_bytes ( key.get ( ), key.size ( ) ), 16 ).add ( ".stored" ).take ( ) );

	if ( !os::folder_ready ( folder ) || os::file_replace ( made, bytes ) != os::file_error::NONE )
		return false;

	result.stored_keys.add ( key );
	ship_pack_file ( asked, relative, result, made );

	return true;

}

void ship::ship_pack_file ( const ship_request& asked, const stock::text& relative, ship_result& result, const stock::text& made ) {

	content::billet_source source;
	content::sidecar side;
	stock::text why;

	source.path = stock::path_normalize ( relative );
	source.file = stock::path_join ( asked.content, relative );

	if ( !result.packed_keys.add ( content::billet_key ( source.path ) ) )
		return;

	if ( content::sidecars_load ( source.file, side, why ) )
		source.id = side.id;

	if ( !made.empty ( ) )
		source.file = made;

	result.packed.push ( stock::move ( source ) );

}

bool ship::ship_pack ( const ship_request& asked, ship_result& result ) {

	stock::list < stock::list < content::billet_source > > split;
	stock::list < content::billet* > opened;
	const content::billet* whole = nullptr;
	stock::list < content::game_part > parts;

	if ( !asked.server )
		parts = asked.parts;

	split.resize ( parts.count ( ) + 1 );

	for ( const content::billet_source& one : result.packed )
		split [ content::parts_of ( parts, one.path ) + 1 ].push ( one );

	ship_pack_lend ( split );

	bool fine = ship_pack_part ( asked, stock::text ( ), split [ 0 ], whole, opened, result );

	for ( int32_t i = 0; fine && i < parts.count ( ); i++ ) {

		const content::billet* below = whole;

		fine = ship_pack_part ( asked, parts [ i ].name, split [ i + 1 ], below, opened, result );

	}

	for ( content::billet* one : opened )
		stock::destroy ( one );

	return fine;

}

int32_t ship::ship_twins_end ( const stock::list < ship_twin >& all, int32_t first, bool hashed, bool& apart ) {

	int32_t end = first;

	apart = false;

	while ( end < all.count ( ) && all [ end ].size == all [ first ].size && ( !hashed || all [ end ].hash == all [ first ].hash ) )
		apart = all [ end++ ].part != all [ first ].part || apart;

	return end;

}

void ship::ship_pack_lend ( stock::list < stock::list < content::billet_source > >& split ) {

	stock::list < ship_twin > sized;
	stock::list < ship_twin > hashed;
	bool apart = false;

	for ( int32_t part = 1; part < split.count ( ); part++ ) {

		for ( int32_t i = 0; i < split [ part ].count ( ); i++ ) {

			ship_twin one;

			one.part = part;
			one.at = i;

			if ( os::file_size ( split [ part ] [ i ].file, one.size ) == os::file_error::NONE && one.size > 0 )
				sized.push ( one );

		}

	}

	stock::sort_stable ( sized, [ ] ( const ship_twin& a, const ship_twin& b ) { return a.size < b.size; } );

	for ( int32_t first = 0; first < sized.count ( ); ) {

		int32_t end = ship_twins_end ( sized, first, false, apart );

		for ( int32_t i = first; apart && i < end; i++ ) {

			ship_twin one = sized [ i ];
			stock::list < uint8_t > bytes;

			if ( content::serving_load ( split [ one.part ] [ one.at ].file, bytes ) != os::file_error::NONE )
				continue;

			one.hash = stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );
			hashed.push ( one );

		}

		first = end;

	}

	stock::sort_stable ( hashed, [ ] ( const ship_twin& a, const ship_twin& b ) { return a.size != b.size ? a.size < b.size : a.hash < b.hash; } );

	for ( int32_t first = 0; first < hashed.count ( ); ) {

		int32_t end = ship_twins_end ( hashed, first, true, apart );

		if ( apart ) {

			content::billet_source lent = split [ hashed [ first ].part ] [ hashed [ first ].at ];

			lent.lent = true;
			split [ 0 ].push ( stock::move ( lent ) );

		}

		first = end;

	}

}

bool ship::ship_pack_sums ( const ship_request& asked, game_manifest& game, ship_result& result ) {

	net::place place;

	if ( asked.host.empty ( ) || asked.server || asked.parts.empty ( ) )
		return true;

	if ( !content::web_read ( asked.host, place, result.problem ) )
		return false;

	game.host = asked.host;

	for ( const content::game_part& part : asked.parts ) {

		for ( int32_t number = 0; ; number++ ) {

			manifest_pack one;
			stock::text file = player_pack ( stock::path_join ( asked.out, PARTS_FOLDER ), part.name, number );

			if ( !os::file_exists ( file ) )
				break;

			one.part = part.name;
			one.number = number;

			if ( !content::download_sum ( file, one.sum, one.size ) )
				return ship_fail ( result, "cannot read ", file );

			game.packs.push ( one );

		}

	}

	return true;

}

bool ship::ship_pack_part ( const ship_request& asked, const stock::text& part, stock::list < content::billet_source >& files, const content::billet*& below, stock::list < content::billet* >& opened, ship_result& result ) {

	bool whole = part.empty ( );
	bool patching = !asked.since.empty ( );
	bool apart = !( stock::path_normalize ( asked.since ) == stock::path_normalize ( asked.out ) );
	bool fine = true;
	int32_t number = 0;
	stock::text name = whole ? asked.name : part;
	stock::text from = whole ? asked.since : stock::path_join ( asked.since, PARTS_FOLDER );
	stock::text to = whole ? asked.out : stock::path_join ( asked.out, PARTS_FOLDER );

	if ( !os::folder_ready ( to ) )
		return ship_fail ( result, "cannot make the folder ", to );

	auto open = [ & ] ( const stock::text& file ) {

		content::billet* one = stock::create < content::billet > ( stock::memory_tag::ASSETS );

		opened.push ( one );
		one->part = part;

		if ( !content::billet_open ( file, below, *one, result.problem ) )
			return false;

		below = one;

		return true;

	};

	for ( ; patching && fine && os::file_exists ( player_pack ( from, name, number ) ); number++ ) {

		stock::text file = player_pack ( from, name, number );

		fine = open ( file ) && ( !apart || ship_copy ( file, to, stock::path_name ( file ), result ) );

	}

	if ( patching && whole && number == 0 )
		return ship_fail ( result, "there is no pack to patch in ", asked.since );

	if ( !whole && number == 0 && files.empty ( ) )
		return ship_fail ( result, "there is nothing to ship in the folder of the part ", part );

	if ( fine && ( number > 0 || !files.empty ( ) || ( whole && !asked.server && !asked.parts.empty ( ) ) ) ) {

		stock::text made = player_pack ( to, name, number );
		content::billet_report report;

		fine = content::billet_write ( made, files, below, report, result.problem, part );
		content::billet_report_add ( report, result.pack );

		if ( fine && !whole && number > 0 && report.changed + report.gone == 0 ) {

			fine = os::file_remove ( made ) == os::file_error::NONE;

		} else if ( fine ) {

			result.files.push ( made );
			number++;
			fine = !whole || asked.server || asked.parts.empty ( ) || open ( made );

		}

	}

	for ( ; fine && os::file_exists ( player_pack ( to, name, number ) ); number++ )
		if ( os::file_remove ( player_pack ( to, name, number ) ) != os::file_error::NONE )
			fine = ship_fail ( result, "cannot remove the old pack ", player_pack ( to, name, number ) );

	return fine;

}
bool ship::ship_strings ( const ship_request& asked, game_manifest& game, ship_result& result ) {

	stock::list < os::folder_entry > found;
	stock::text folder = stock::path_join ( asked.out, stock::text ( BUNDLE_STRINGS ) );

	game.strings = stock::text ( BUNDLE_STRINGS );

	if ( os::folder_list ( asked.strings, found ) != os::file_error::NONE )
		return ship_fail ( result, "there is no string table folder ", asked.strings );

	if ( !os::folder_ready ( folder ) )
		return ship_fail ( result, "cannot make the folder ", folder );

	for ( const os::folder_entry& entry : found ) {

		stock::list < uint8_t > bytes;
		gui::language_table table;
		stock::text why;
		stock::text from = stock::path_join ( asked.strings, entry.name );

		if ( entry.folder || !entry.name.ends ( ".strings" ) )
			continue;

		if ( os::file_load ( from, bytes ) != os::file_error::NONE || !gui::strings_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), table, why ) )
			return ship_fail ( result, "a string table does not read: ", stock::text ( stock::writer ( ).add ( entry.name ).add ( ", " ).add ( why ).get ( ) ) );

		if ( !ship_copy ( from, folder, entry.name, result ) || !ship_spoken ( asked, table.code, result ) )
			return false;

	}

	return true;

}

bool ship::ship_spoken ( const ship_request& asked, const stock::text& code, ship_result& result ) {

	stock::list < os::folder_entry > found;
	stock::text from = stock::path_join ( asked.strings, code );
	stock::text to = stock::path_join ( stock::path_join ( asked.out, stock::text ( BUNDLE_STRINGS ) ), code );

	if ( !os::file_is_folder ( from ) )
		return true;

	if ( os::folder_walk ( from, found ) != os::file_error::NONE )
		return ship_fail ( result, "cannot read the folder ", from );

	for ( const os::folder_entry& entry : found ) {

		if ( entry.folder )
			continue;

		stock::text folder = stock::path_parent ( stock::path_join ( to, entry.name ) );

		if ( !os::folder_ready ( folder ) )
			return ship_fail ( result, "cannot make the folder ", folder );

		if ( !ship_copy ( stock::path_join ( from, entry.name ), folder, stock::path_name ( entry.name ), result ) )
			return false;

	}

	return true;

}

bool ship::ship_files ( const ship_request& asked, const stock::text& scene, ship_result& result ) {

	return ship_scene_assets ( asked, scene, result ) && ship_part_files ( asked, result ) && ship_code_files ( asked, result ) && ship_packs ( asked, result ) && ship_boards ( asked, result );

}

bool ship::ship_scene_assets ( const ship_request& asked, const stock::text& scene, ship_result& result ) {

	stock::list < stock::text > named;

	ship_scene_files ( scene, named );
	ship_stock ( asked, named, result );

	if ( !asked.server )
		ship_sound_files ( asked, named );

	for ( int32_t n = 0; n < named.count ( ); n++ ) {

		stock::text relative = named [ n ];
		stock::text from = stock::path_join ( asked.content, relative );
		bool asset = content::kinds_of ( relative ) != content::asset_kind::NONE;

		if ( !asset && ( !ship_inside ( relative ) || content::links_role ( relative ) == content::link_role::CODE || asked.content.empty ( ) || !os::file_exists ( from ) ) )
			continue;

		if ( !ship_named_file ( asked, relative, content::kinds_of ( relative ) == content::asset_kind::MODEL, result ) )
			return false;

		animation::carrying_files ( asked.content, relative, named );
		ship_sheet_files ( asked.content, relative, named );

		if ( !asked.server && sound::sets_known ( relative ) && os::file_exists ( from ) && !ship_set_files ( from, named, result ) )
			return false;

	}

	return true;

}

void ship::ship_sheet_files ( const stock::text& content, const stock::text& relative, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	image::atlas cuts;
	stock::text why;

	if ( !image::atlas_ending ( relative ) || os::file_load ( stock::path_join ( content, relative ), bytes ) != os::file_error::NONE )
		return;

	if ( !image::atlas_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), cuts, why ) )
		return;

	for ( const stock::text& one : cuts.more )
		cuts.pages.push ( one );

	for ( const stock::text& one : cuts.pages ) {

		stock::text path = stock::path_normalize ( stock::path_join ( stock::path_parent ( relative ), one ) );

		if ( !one.empty ( ) && ship_inside ( path ) && out.find ( path ) < 0 && os::file_exists ( stock::path_join ( content, path ) ) )
			out.push ( path );

	}

}

bool ship::ship_inside ( const stock::text& relative ) {

	return relative.find ( ".." ) < 0 && relative.find ( ":" ) < 0 && !relative.starts ( "/" );

}

bool ship::ship_used ( const content::link_file& one ) {

	if ( image::atlas_ending ( one.path ) )
		return true;

	return one.role == content::link_role::ASSET || one.role == content::link_role::PART || one.role == content::link_role::OTHER;

}

bool ship::ship_posed ( const content::link_file& one ) {

	stock::text ending = stock::path_extension ( one.path );

	return stock::equal_folded ( ending.get ( ), "body" ) || stock::equal_folded ( ending.get ( ), "motions" ) || stock::equal_folded ( ending.get ( ), "flesh" );

}

bool ship::ship_intro_files ( const ship_request& asked, ship_result& result ) {

	for ( int32_t i = 0; i < asked.intros.count ( ) && !asked.server; i++ ) {

		stock::text from = stock::path_join ( asked.content, asked.intros [ i ].path );
		films::reader film;
		stock::text why;

		if ( asked.content.empty ( ) || !films::reader_open ( film, from, 0.0, why ) )
			return ship_fail ( result, "an intro film cannot be shipped: ", asked.content.empty ( ) ? from : why );

		if ( !ship_named_file ( asked, asked.intros [ i ].path, false, result ) )
			return false;

	}

	return true;

}

bool ship::ship_part_files ( const ship_request& asked, ship_result& result ) {

	for ( const content::game_part& part : asked.parts ) {

		stock::list < os::folder_entry > found;
		stock::text folder = stock::path_join ( asked.content, part.folder );

		if ( asked.content.empty ( ) || !os::file_is_folder ( folder ) )
			return ship_fail ( result, "there is no folder for the part ", stock::writer ( ).add ( part.name ).add ( ": " ).add ( folder ).take ( ) );

		os::folder_walk ( folder, found );

		for ( const os::folder_entry& one : found ) {

			content::link_role role = content::links_role ( one.name );

			if ( one.folder || one.name.starts ( "." ) || one.name.find ( "/." ) >= 0 || role == content::link_role::NONE || role == content::link_role::CODE )
				continue;

			if ( !ship_named_file ( asked, stock::path_join ( part.folder, one.name ), false, result ) )
				return false;

		}

	}

	return true;

}

bool ship::ship_surface ( const content::link_file& one ) {

	stock::text ending = stock::path_extension ( one.path );

	return one.kind == content::asset_kind::MATERIAL || one.kind == content::asset_kind::MODEL || stock::equal_folded ( ending.get ( ), "mtl" ) || stock::equal_folded ( ending.get ( ), "shade" ) || stock::equal_folded ( ending.get ( ), "wires" );

}

void ship::ship_surface_pictures ( const content::asset_links& links, ship_result& result ) {

	for ( const content::link_file& one : links.files ) {

		stock::text relative;
		bool only = one.kind == content::asset_kind::PICTURE && !one.users.empty ( );

		for ( int32_t i = 0; only && i < one.users.count ( ); i++ )
			only = ship_surface ( links.files [ one.users [ i ] ] );

		if ( only && stock::path_relative_to ( one.path, links.root, relative ) )
			result.surface_keys.add ( content::billet_key ( relative ) );

	}

}

bool ship::ship_code_files ( const ship_request& asked, ship_result& result ) {

	content::asset_links links;
	stock::list < int32_t > waiting;
	stock::list < uint8_t > seen;
	stock::text module = stock::path_normalize ( asked.module );

	if ( asked.content.empty ( ) || !content::links_scan ( links, asked.content ) )
		return true;

	ship_surface_pictures ( links, result );
	seen.fill ( links.files.count ( ), 0 );

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		const content::link_file& one = links.files [ i ];
		stock::text relative;
		bool packed = stock::path_relative_to ( one.path, links.root, relative ) && result.packed_keys.has ( content::billet_key ( relative ) );
		bool code = one.role == content::link_role::CODE && !module.empty ( ) && stock::path_holds ( module, one.path );

		if ( !packed && !code )
			continue;

		seen [ i ] = 1;
		waiting.push ( i );

	}

	for ( int32_t next = 0; next < waiting.count ( ); next++ ) {

		const content::link_file& one = links.files [ waiting [ next ] ];
		stock::text own;
		bool stored = stock::path_relative_to ( one.path, links.root, own ) && result.stored_keys.has ( content::billet_key ( own ) );

		for ( int32_t at : one.uses ) {

			stock::text relative;

			if ( at < 0 || seen [ at ] || !ship_used ( links.files [ at ] ) || !stock::path_relative_to ( links.files [ at ].path, links.root, relative ) )
				continue;

			if ( stored && !ship_posed ( links.files [ at ] ) )
				continue;

			seen [ at ] = 1;
			waiting.push ( at );

			if ( !ship_named_file ( asked, relative, false, result ) )
				return false;

		}

	}

	return true;

}

bool ship::ship_named_file ( const ship_request& asked, const stock::text& relative, bool required, ship_result& result ) {

	if ( asked.server && ship_shown ( relative ) )
		return true;

	if ( !ship_inside ( relative ) || asked.content.empty ( ) )
		return ship_fail ( result, required ? "a model must be a file inside the game's folder: " : "a file the scene names must be inside the game's folder: ", relative );

	stock::text from = stock::path_join ( asked.content, relative );

	if ( !os::file_exists ( from ) )
		return !required || ship_fail ( result, "the scene needs a model that is not there: ", from );

	if ( models::outfits_is ( relative ) || models::trees_is ( relative ) ) {

		ship_pack_file ( asked, relative, result );

		return true;

	}

	if ( content::kinds_of ( relative ) == content::asset_kind::MODEL && !models::lands_is ( relative ) && ship_model ( asked, relative, result ) )
		return true;

	ship_pack_file ( asked, relative, result );

	stock::list < stock::text > beside;

	if ( content::kinds_of ( relative ) == content::asset_kind::MAP )
		maps::loading_side_files ( from, beside );
	else
		models::loading_side_files ( from, beside );

	for ( const stock::text& one : beside ) {

		stock::text near = stock::path_join ( stock::path_parent ( relative ), one );

		if ( ( asked.server && ship_shown ( one ) ) || !ship_inside ( one ) || !os::file_exists ( stock::path_join ( asked.content, near ) ) )
			continue;

		ship_pack_file ( asked, near, result );

	}

	if ( relative.ends ( ".gltf" ) ) {

		stock::list < uint8_t > bytes;
		stock::json_document json;

		if ( os::file_load ( from, bytes ) != os::file_error::NONE || !stock::json_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), json ) )
			return ship_fail ( result, "cannot read the model ", from );

		int32_t buffers = stock::json_member ( json, 0, "buffers" );

		for ( int32_t i = 0; stock::json_item ( json, buffers, i ) >= 0; i++ ) {

			const char* uri = stock::json_text_of ( json, stock::json_member ( json, stock::json_item ( json, buffers, i ), "uri" ) );

			if ( !uri || stock::text ( uri ).starts ( "data:" ) )
				continue;

			stock::text beside = stock::path_join ( stock::path_parent ( relative ), content::links_unescape ( stock::text ( uri ) ) );

			if ( !ship_inside ( beside ) || !os::file_exists ( stock::path_join ( asked.content, beside ) ) )
				return ship_fail ( result, "cannot ship the model's buffer ", beside );

			ship_pack_file ( asked, beside, result );

		}

	}

	return true;

}

bool ship::ship_packs ( const ship_request& asked, ship_result& result ) {

	graphics::pack_crew crew;
	stock::list < stock::text > keys;

	if ( asked.server || asked.content.empty ( ) || asked.pictures == graphics::pack_care::PLAIN )
		return true;

	if ( !graphics::packs_start ( crew, stock::path_join ( asked.content, PACKS_FOLDER ), asked.pictures, os::processor_count ( ) ) )
		return ship_fail ( result, "cannot start packing the pictures of ", asked.content );

	for ( const content::billet_source& one : result.packed ) {

		content::asset_kind kind = content::kinds_of ( one.path );

		if ( kind == content::asset_kind::MATERIAL )
			graphics::packing_material ( crew, asked.content, one.path, keys );
		else if ( kind == content::asset_kind::MODEL )
			graphics::packing_model ( crew, asked.content, one.path, keys );

	}

	graphics::packs_wait ( crew );
	graphics::packs_stop ( crew );

	for ( const stock::text& key : keys ) {

		content::billet_source source;

		source.path = graphics::packs_path ( stock::text ( PACKS_SHIPPED ), key );
		source.file = graphics::packs_path ( crew.folder, key );

		if ( os::file_exists ( source.file ) )
			result.packed.push ( stock::move ( source ) );

	}

	return true;

}

bool ship::ship_boards ( const ship_request& asked, ship_result& result ) {

	stock::list < graphics::board_picture > pictures;
	stock::list < stock::text > names;
	stock::text folder = stock::path_join ( stock::path_join ( asked.content, PACKS_FOLDER ), PACKS_BOARDS );
	jobs::pool on;

	if ( asked.server || asked.content.empty ( ) || !asked.time.picture_pages )
		return true;

	for ( const content::billet_source& one : result.packed ) {

		graphics::board_picture made;

		if ( content::kinds_of ( one.path ) != content::asset_kind::PICTURE || graphics::inking_fits ( one.path ) || content::parts_of ( asked.parts, one.path ) >= 0 || result.surface_keys.has ( content::billet_key ( one.path ) ) )
			continue;

		made.path = one.file;
		pictures.push ( stock::move ( made ) );

	}

	on.start ( );
	jobs::parallel_for ( on, pictures.count ( ), 1, [ & ] ( const jobs::piece& some ) {

		for ( int64_t i = some.begin; i < some.end; i++ ) {

			graphics::board_picture& one = pictures [ static_cast < int32_t > ( i ) ];
			stock::list < uint8_t > bytes;

			if ( content::serving_load ( one.path, bytes ) != os::file_error::NONE )
				continue;

			one.spot.hash = stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );
			one.spot.size = bytes.count ( );

			if ( graphics::pictures_load ( one.path, PICTURES_FULL_SIDE, one.spot.width, one.spot.height, one.pixels ) && graphics::pages_fit ( one.spot.width, one.spot.height ) )
				continue;

			one.spot = graphics::board_spot ( );
			one.pixels = stock::list < uint8_t > ( );

		}

	} );
	on.stop ( );

	if ( !graphics::boards_make ( folder, pictures, names ) )
		return ship_fail ( result, "cannot write the shared pages of small pictures to ", folder );

	for ( const stock::text& name : names ) {

		content::billet_source source;

		source.path = stock::path_join ( stock::text ( PACKS_SHIPPED ), name );
		source.file = stock::path_join ( folder, name );
		result.packed.push ( stock::move ( source ) );

	}

	return true;

}

bool ship::ship_shown ( const stock::text& path ) {

	content::asset_kind kind = content::kinds_of ( path );

	return kind == content::asset_kind::PICTURE || kind == content::asset_kind::SOUND || kind == content::asset_kind::FONT || kind == content::asset_kind::PROFILE;

}

void ship::ship_stock ( const ship_request& asked, stock::list < stock::text >& out, ship_result& result ) {

	stock::list < os::folder_entry > found;
	stock::text shipped = stock::writer ( ).add ( stock::path_normalize ( asked.out ) ).letter ( '/' ).take ( );

	if ( asked.content.empty ( ) )
		return;

	os::folder_walk ( asked.content, found );

	for ( const os::folder_entry& one : found ) {

		stock::list < uint8_t > bytes;
		stock::list < stock::text > named;
		stock::text from = stock::path_join ( asked.content, one.name );

		if ( one.folder || one.name.starts ( "." ) || one.name.find ( "/." ) >= 0 || !play::stocking_takes ( one.name ) || stock::path_normalize ( from ).starts ( shipped.get ( ) ) || os::file_load ( from, bytes ) != os::file_error::NONE )
			continue;

		stock::text letters ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		ship_pack_file ( asked, one.name, result, ship_fresh ( asked, stock::path_normalize ( one.name ), letters ) );
		ship_scene_files ( letters, named );

		for ( const stock::text& file : named )
			if ( out.find ( file ) < 0 )
				out.push ( file );

	}

}

stock::text ship::ship_unnoted ( const stock::text& scene ) {

	stock::writer kept;
	int32_t from = 0;

	if ( scene.find ( BUNDLE_NOTE ) < 0 )
		return scene;

	while ( from < scene.size ( ) ) {

		int32_t end = scene.find ( "\n", from );
		int32_t next = end < 0 ? scene.size ( ) : end + 1;
		stock::text line ( scene.get ( ) + from, next - from );
		int32_t space = line.find ( " " );
		int32_t past = space + 1 + stock::length ( BUNDLE_NOTE );
		char after = past < line.size ( ) ? line.get ( ) [ past ] : '\n';

		if ( !line.starts ( "@" ) || space < 0 || line.find ( BUNDLE_NOTE ) != space + 1 || ( after != '.' && after != ' ' && after != '\n' && after != '\r' ) )
			kept.add ( line );

		from = next;

	}

	return kept.take ( );

}

stock::text ship::ship_fresh ( const ship_request& asked, const stock::text& name, stock::text& letters ) {

	stock::text folder = stock::path_join ( asked.build, BUNDLE_FRESH );
	stock::text made = stock::path_join ( folder, stock::writer ( ).hex ( stock::hash_of ( name ), 16 ).add ( stock::path_name ( name ) ).take ( ) );
	stock::text now = letters;

	for ( const world::pattern_file& file : asked.fresh )
		if ( file.name == name )
			now = file.letters;

	now = ship_unnoted ( now );

	if ( now == letters )
		return stock::text ( );

	letters = now;

	return os::folder_ready ( folder ) && os::file_replace ( made, letters.get ( ), letters.size ( ) ) == os::file_error::NONE ? made : stock::text ( );

}

void ship::ship_sound_files ( const ship_request& asked, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > found;

	if ( asked.content.empty ( ) )
		return;

	os::folder_walk ( asked.content, found );

	for ( const os::folder_entry& one : found ) {

		bool sound = content::kinds_of ( one.name ) == content::asset_kind::SOUND || one.name.ends ( SCORE_EXTENSION ) || one.name.ends ( BANK_EXTENSION ) || sound::captions_known ( one.name );

		if ( one.folder || !sound || one.name.starts ( "." ) || one.name.find ( "/." ) >= 0 )
			continue;

		bool shipped = !asked.out.empty ( ) && stock::path_holds ( asked.out, stock::path_join ( asked.content, one.name ) );

		if ( !shipped && out.find ( one.name ) < 0 )
			out.push ( one.name );

	}

}

bool ship::ship_set_files ( const stock::text& set, stock::list < stock::text >& out, ship_result& result ) {

	stock::list < uint8_t > bytes;
	sound::sound_set read;
	stock::text why;

	if ( os::file_load ( set, bytes ) != os::file_error::NONE || !sound::sets_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read, why ) )
		return ship_fail ( result, "a sound set does not read: ", stock::writer ( ).add ( set ).add ( ", " ).add ( why ).take ( ) );

	for ( const sound::set_entry& one : read.entries )
		if ( out.find ( one.path ) < 0 )
			out.push ( one.path );

	return true;

}

bool ship::ship_copy ( const stock::text& from, const stock::text& folder, const stock::text& name, ship_result& result ) {

	stock::text to = stock::path_join ( folder, name );

	if ( os::file_copy ( from, to, true ) != os::file_error::NONE )
		return ship_fail ( result, "cannot copy into ", to );

	result.files.push ( to );

	return true;

}