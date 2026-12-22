#include "workshop/turning/turning.h"
#include "workshop/browsing/browsing.h"
#include "workshop/playing/playing.h"
#include "image/palette/palette.h"
#include "image/png/png.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/scenes/scenes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::turning_root ( const action_context& at ) {

	return at.game && !at.game->file.empty ( ) ? browsing_root ( *at.game ) : stock::text ( );

}

stock::text workshop::turning_full ( const stock::text& root, const stock::text& path ) {

	return stock::path_is_absolute ( path ) || root.empty ( ) ? path : stock::path_join ( root, path );

}

bool workshop::turning_device ( bool processor, gpu::device& out, stock::text& why ) {

	gpu::device_options options;

	options.backend = processor ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;
	out = gpu::device_open ( options, why );

	if ( !gpu::device_valid ( out ) && !processor ) {

		options.backend = gpu::backend_kind::REFERENCE;
		out = gpu::device_open ( options, why );

	}

	return gpu::device_valid ( out );

}

void workshop::turning_words ( const char* letters, bool spaces, stock::list < stock::text >& out ) {

	stock::writer word;

	out.clear ( );

	for ( int32_t i = 0; letters; i++ ) {

		char one = letters [ i ];
		bool split = one == 0 || one == ',' || ( spaces && ( one == ' ' || one == '\t' ) );

		if ( !split ) {

			if ( !( word.empty ( ) && ( one == ' ' || one == '\t' ) ) )
				word.letter ( one );

			continue;

		}

		stock::text made ( word.get ( ) );

		while ( made.size ( ) > 0 && ( made [ made.size ( ) - 1 ] == ' ' || made [ made.size ( ) - 1 ] == '\t' ) )
			made = made.part ( 0, made.size ( ) - 1 );

		if ( !made.empty ( ) )
			out.push ( made );

		word.clear ( );

		if ( one == 0 )
			break;

	}

}

stock::text workshop::turning_joined ( const stock::list < stock::text >& words, const char* between ) {

	stock::writer out;

	for ( int32_t i = 0; i < words.count ( ); i++ ) {

		if ( i > 0 )
			out.add ( between );

		out.add ( words [ i ] );

	}

	return stock::text ( out.get ( ) );

}

bool workshop::turning_palette ( const stock::text& root, const content::turned_sheet& sheet, stock::list < uint32_t >& out, stock::text& why ) {

	out.clear ( );

	if ( sheet.palette.empty ( ) )
		return true;

	if ( !content::turned_palette_file ( sheet ) ) {

		if ( image::palette_parse ( sheet.palette.get ( ), out ) )
			return true;

		why = stock::text ( stock::writer ( ).add ( "the palette is not a list of up to " ).number ( PALETTE_COLORS_MOST ).add ( " colors like #1a1c2c" ).get ( ) );

		return false;

	}

	stock::list < uint8_t > bytes;
	image::picture made;
	stock::text file = turning_full ( root, sheet.palette );

	if ( os::file_load ( file, bytes ) != os::file_error::NONE || !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, made, why ) ) {

		why = stock::text ( stock::writer ( ).add ( "the palette picture " ).add ( sheet.palette ).add ( " cannot be read" ).get ( ) );

		return false;

	}

	if ( !image::palette_gather ( made, out ) ) {

		why = stock::text ( stock::writer ( ).add ( "the palette picture has no opaque pixels or more than " ).number ( PALETTE_COLORS_MOST ).add ( " colors" ).get ( ) );

		return false;

	}

	return true;

}

bool workshop::turning_outline ( const stock::text& value, uint32_t& out ) {

	stock::list < uint32_t > one;

	if ( value.empty ( ) || !image::palette_parse ( value.get ( ), one ) || one.count ( ) != 1 )
		return false;

	out = one [ 0 ];

	return true;

}

void workshop::turning_finish ( const content::turned_sheet& sheet, const graphics::turning_sheet& drawn, const stock::list < uint32_t >& palette, image::picture& color, image::picture& normals, image::picture& depth ) {

	int32_t width = drawn.width;
	int32_t height = drawn.height;
	uint32_t ink = 0;
	bool outlined = turning_outline ( sheet.outline, ink );
	auto level = [ ] ( float value ) { return static_cast < uint8_t > ( stock::clamp ( value, 0.0f, 1.0f ) * 255.0f + 0.5f ); };

	color.create ( width, height, image::layout::RGBA8 );
	normals.create ( width, height, image::layout::RGBA8 );
	depth.create ( width, height, image::layout::RGBA8 );

	for ( int32_t i = 0; i < width * height; i++ ) {

		const float* shown = drawn.color.data ( ) + i * 4;
		const float* facing = drawn.normal.data ( ) + i * 4;
		const float* far = drawn.depth.data ( ) + i * 4;
		uint8_t* c = color.pixels + i * 4;
		uint8_t* n = normals.pixels + i * 4;
		uint8_t* d = depth.pixels + i * 4;
		bool covered = shown [ 3 ] >= TURNING_SPLIT;

		for ( int32_t k = 0; k < 3; k++ ) {

			c [ k ] = covered ? level ( shown [ k ] ) : 0;
			n [ k ] = covered ? level ( facing [ k ] * 0.5f + 0.5f ) : static_cast < uint8_t > ( k == 2 ? 255 : TURNING_FLAT_NORMAL );
			d [ k ] = covered ? level ( far [ 0 ] ) : 255;

		}

		c [ 3 ] = covered ? 255 : 0;
		n [ 3 ] = c [ 3 ];
		d [ 3 ] = c [ 3 ];

	}

	if ( outlined && sheet.cell > 0 ) {

		stock::list < int32_t > rim;
		const int32_t steps [ 4 ] [ 2 ] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

		for ( int32_t y = 0; y < height; y++ ) {

			for ( int32_t x = 0; x < width; x++ ) {

				if ( color.pixels [ ( y * width + x ) * 4 + 3 ] != 0 )
					continue;

				for ( const int32_t* step : steps ) {

					int32_t nx = x + step [ 0 ];
					int32_t ny = y + step [ 1 ];

					if ( nx < 0 || ny < 0 || nx >= width || ny >= height || nx / sheet.cell != x / sheet.cell || ny / sheet.cell != y / sheet.cell || color.pixels [ ( ny * width + nx ) * 4 + 3 ] == 0 )
						continue;

					rim.push ( y * width + x );

					break;

				}

			}

		}

		for ( int32_t at : rim ) {

			uint8_t* c = color.pixels + at * 4;
			uint8_t* n = normals.pixels + at * 4;
			uint8_t* d = depth.pixels + at * 4;
			int32_t x = at % width;
			int32_t y = at / width;
			uint8_t nearest = 255;

			for ( const int32_t* step : steps ) {

				int32_t nx = x + step [ 0 ];
				int32_t ny = y + step [ 1 ];

				if ( nx >= 0 && ny >= 0 && nx < width && ny < height && nx / sheet.cell == x / sheet.cell && ny / sheet.cell == y / sheet.cell && drawn.color [ ( ny * width + nx ) * 4 + 3 ] >= TURNING_SPLIT )
					nearest = stock::min ( nearest, depth.pixels [ ( ny * width + nx ) * 4 ] );

			}

			c [ 0 ] = static_cast < uint8_t > ( ink >> 16 );
			c [ 1 ] = static_cast < uint8_t > ( ink >> 8 );
			c [ 2 ] = static_cast < uint8_t > ( ink );
			c [ 3 ] = 255;
			n [ 0 ] = TURNING_FLAT_NORMAL;
			n [ 1 ] = TURNING_FLAT_NORMAL;
			n [ 2 ] = 255;
			n [ 3 ] = 255;
			d [ 0 ] = nearest;
			d [ 1 ] = nearest;
			d [ 2 ] = nearest;
			d [ 3 ] = 255;

		}

	}

	image::palette_apply ( palette, color.pixels, static_cast < int64_t > ( width ) * height );

}

bool workshop::turning_write ( const stock::text& file, const image::picture& made, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !image::png_write ( made, bytes ) || os::file_replace ( file, bytes.data ( ), bytes.count ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

		return false;

	}

	return true;

}

bool workshop::turning_run ( gpu::device on, const stock::text& root, const stock::text& path, content::turned_sheet& sheet, stock::text& why ) {

	graphics::turning_request asked;
	graphics::turning_frame frame;
	graphics::turning_sheet drawn;
	models::model data;
	stock::list < uint32_t > palette;
	uint32_t ink = 0;

	asked.root = root;
	asked.model = sheet.model;
	asked.clips = sheet.clips;
	asked.yaws = sheet.yaws;
	asked.pitch = sheet.pitch;
	asked.rate = sheet.rate;
	asked.cell = sheet.cell;
	asked.lit = sheet.lit;

	if ( !sheet.outline.empty ( ) && !turning_outline ( sheet.outline, ink ) ) {

		why = stock::text ( "the outline is not one color like #000000" );

		return false;

	}

	if ( !turning_palette ( root, sheet, palette, why ) || !graphics::turning_load ( asked, data, why ) || !graphics::turning_fit ( data, asked, frame, why ) || !graphics::turning_draw ( on, asked, frame, drawn, why ) )
		return false;

	image::picture color;
	image::picture normals;
	image::picture depth;
	stock::text full = turning_full ( root, path );

	turning_finish ( sheet, drawn, palette, color, normals, depth );

	if ( !turning_write ( content::turned_output ( full, TURNED_COLOR ), color, why ) || !turning_write ( content::turned_output ( full, TURNED_NORMALS ), normals, why ) || !turning_write ( content::turned_output ( full, TURNED_DEPTH ), depth, why ) )
		return false;

	float side = static_cast < float > ( sheet.cell );

	sheet.columns = frame.columns;
	sheet.rows = frame.rows.count ( );
	sheet.pixels = frame.scale;
	sheet.pivot [ 0 ] = frame.origin [ 0 ] / side;
	sheet.pivot [ 1 ] = 1.0f - frame.origin [ 1 ] / side;
	sheet.near = frame.near;
	sheet.far = frame.far;
	sheet.made.clear ( );

	for ( const graphics::turning_row& row : frame.rows ) {

		content::turned_row kept;

		kept.clip = row.clip;
		kept.yaw = row.yaw;
		kept.frames = row.frames;
		sheet.made.push ( kept );

	}

	sheet.settings = content::turned_settings_hash ( sheet );
	sheet.source = content::turned_source_hash ( root, sheet );

	return content::turned_save ( full, sheet, why );

}

bool workshop::turning_turn ( bool processor, const stock::text& root, const stock::text& path, content::turned_sheet& sheet, stock::text& why ) {

	gpu::device on;

	if ( !turning_device ( processor, on, why ) )
		return false;

	bool fine = turning_run ( on, root, path, sheet, why );

	gpu::device_close ( on );

	return fine;

}

void workshop::turning_list ( const stock::text& root, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( root.empty ( ) || os::folder_walk ( root, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : found )
		if ( !one.folder && content::turned_is ( one.name ) && out.count ( ) < TURNING_SHEETS_MOST )
			out.push ( one.name );

}

bool workshop::turning_settings ( const action_values& given, content::turned_sheet& sheet, stock::text& why ) {

	stock::list < stock::text > angles;
	const char* light = given.get ( "light" );

	sheet.model = stock::text ( given.get ( "model" ) ? given.get ( "model" ) : "" );
	turning_words ( given.get ( "clips" ), false, sheet.clips );
	turning_words ( given.get ( "angles" ), true, angles );
	sheet.yaws.clear ( );

	for ( const stock::text& one : angles )
		sheet.yaws.push ( playing_real ( one.get ( ) ) );

	if ( sheet.yaws.empty ( ) )
		sheet.yaws.push ( 0.0f );

	sheet.pitch = playing_real ( given.get ( "pitch" ) );
	sheet.rate = playing_real ( given.get ( "rate" ) );
	sheet.cell = static_cast < int32_t > ( playing_whole ( given.get ( "cell" ) ) );
	sheet.lit = !( light && stock::text ( light ) == "flat" );
	sheet.palette = stock::text ( given.get ( "palette" ) ? given.get ( "palette" ) : "" );
	sheet.outline = stock::text ( given.get ( "outline" ) ? given.get ( "outline" ) : "" );

	if ( sheet.model.empty ( ) ) {

		why = stock::text ( "name the model to turn" );

		return false;

	}

	if ( sheet.yaws.count ( ) > TURNING_ANGLES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "at most " ).number ( TURNING_ANGLES_MOST ).add ( " angles" ).get ( ) );

		return false;

	}

	return true;

}

void workshop::turning_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument light = actions_argument ( "light", argument_kind::CHOICE, "lit: lit by a sun from the upper left; flat: the model's own colors, for 2D lights to light by the normals", false, "lit" );

	light.choices.push ( stock::text ( "lit" ) );
	light.choices.push ( stock::text ( "flat" ) );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "The sheet's file in the game's folder, ending .turned; the pictures are written beside it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "model", argument_kind::TEXT, "The model to turn, a .gltf, .glb, .obj or .fbx file in the game's folder", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clips", argument_kind::TEXT, "The model's clips to turn, separated by commas; none for every clip, or the model at rest if it has none", false, "" ) );
	made.arguments.push ( actions_argument ( "angles", argument_kind::TEXT, "The view angles about the up axis in degrees, separated by spaces: 0 looks at the model's front, 90 at its right side", false, "0" ) );
	made.arguments.push ( actions_argument ( "pitch", argument_kind::NUMBER, "How far the view looks down at the model, in degrees", false, "0" ) );
	made.arguments.push ( actions_argument ( "rate", argument_kind::NUMBER, "Frames a second taken from each clip", false, "12" ) );
	made.arguments.push ( actions_argument ( "cell", argument_kind::WHOLE, "The width and height of one frame in pixels", false, "32" ) );
	made.arguments.push ( light );
	made.arguments.push ( actions_argument ( "palette", argument_kind::TEXT, "Colors every pixel is held to: a picture whose opaque pixels are the colors, or a list like #1a1c2c #5d275d; none keeps every color", false, "" ) );
	made.arguments.push ( actions_argument ( "outline", argument_kind::TEXT, "A color like #000000 drawn one pixel round the model; none for no outline", false, "" ) );
	made.arguments.push ( actions_argument ( "processor", argument_kind::TRUTH, "Draw on the processor's reference renderer, the same bits on every machine, instead of the graphics card", false, "false" ) );
	made.arguments [ 4 ].least = -89.0;
	made.arguments [ 4 ].most = 89.0;
	made.arguments [ 5 ].least = 0.1;
	made.arguments [ 5 ].most = TURNING_RATE_MOST;
	made.arguments [ 6 ].least = TURNING_CELL_LEAST;
	made.arguments [ 6 ].most = TURNING_CELL_MOST;
	made.name = stock::text ( "turned_make" );
	made.title = stock::text ( "Turn a model into sprites" );
	made.description = stock::text ( "Draws a model and its clips into a sprite sheet from the chosen angles, one row per clip and angle and one frame a cell, at a pixel size, frame rate and palette, and writes its color, normals and depth as pictures beside a .turned file that keeps the settings and stays linked to the model." );
	made.menu = stock::text ( "Game/Turn a model into sprites" );
	made.keywords = stock::text ( "turned sprites sheet render model 3d to 2d pixel art bake animation clips normals depth palette" );
	made.needs = ACTION_NEEDS_PROJECT;
	made.journaled = false;
	made.run = turning_make;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "The .turned sheet to turn again; none for every sheet in the game that is out of date", false, "" ) );
	made.arguments.push ( actions_argument ( "processor", argument_kind::TRUTH, "Draw on the processor's reference renderer instead of the graphics card", false, "false" ) );
	made.name = stock::text ( "turned_update" );
	made.title = stock::text ( "Turn sprites again" );
	made.description = stock::text ( "Turns a sheet again from its model and settings, so a changed model or clip shows in its pictures; with no path, turns every sheet in the game whose model, palette or settings changed since it was turned." );
	made.menu = stock::text ( "Game/Turn sprites again" );
	made.keywords = stock::text ( "turned sprites update refresh rerender stale model changed" );
	made.run = turning_update;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "The .turned sheet to check; none for every sheet in the game", false, "" ) );
	made.name = stock::text ( "turned_check" );
	made.title = stock::text ( "Check turned sprites" );
	made.description = stock::text ( "Says whether a turned sheet matches its model, or what changed since it was turned: the model, a clip, the palette, its settings or a missing picture." );
	made.menu = stock::text ( "Game/Check turned sprites" );
	made.keywords = stock::text ( "turned sprites stale fresh check model changed" );
	made.run = turning_check;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to show the sheet, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "The .turned sheet", true, nullptr ) );
	made.arguments.push ( actions_argument ( "row", argument_kind::WHOLE, "The sheet's row to play: one per clip and angle, counted from 0", false, "0" ) );
	made.arguments [ 2 ].least = 0.0;
	made.arguments [ 2 ].most = 4096.0;
	made.name = stock::text ( "turned_use" );
	made.title = stock::text ( "Use turned sprites" );
	made.description = stock::text ( "Shows a turned sheet on an entity: its sprite_2d takes the color picture, the normals, the cells, a size in meters as the model was and the pivot on the model's origin, and a flipbook plays the row's frames at the sheet's rate; with a flat_3d it also takes the depth picture as a depth_3d. It is one step." );
	made.menu = stock::text ( "Entity/Use turned sprites" );
	made.keywords = stock::text ( "turned sprites sheet flipbook sprite apply use animation" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	made.journaled = true;
	made.run = turning_use;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "The .turned sheet to show", true, nullptr ) );
	made.name = stock::text ( "turned_open" );
	made.title = stock::text ( "Open turned sprites" );
	made.description = stock::text ( "Shows a turned sheet in the Turned Sprites view, its settings in the fields and its pictures below, ready to change and turn again." );
	made.menu = stock::text ( "Game/Open turned sprites" );
	made.keywords = stock::text ( "turned sprites open sheet view show" );
	made.needs = ACTION_NEEDS_PROJECT;
	made.journaled = false;
	made.run = turning_open;
	actions_register ( registry, made, why );

}

bool workshop::turning_open ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) ? given.get ( "path" ) : "" );

	if ( !at.turning ) {

		out.message = stock::text ( "there is no Turned Sprites view here" );

		return false;

	}

	if ( !content::turned_is ( path ) ) {

		out.message = stock::text ( "the sheet's path ends in .turned" );

		return false;

	}

	at.turning->path = path;
	at.turning->loaded_for = stock::text ( );
	at.turning->checked = false;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TURNED ) );

	out.value = path;
	out.message = stock::text ( stock::writer ( ).add ( "showing " ).add ( path ).get ( ) );

	return true;

}

bool workshop::turning_make ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = turning_root ( at );
	stock::text path ( given.get ( "path" ) ? given.get ( "path" ) : "" );
	content::turned_sheet sheet;
	stock::text why;

	if ( !content::turned_is ( path ) ) {

		out.message = stock::text ( "the sheet's path ends in .turned" );

		return false;

	}

	if ( !turning_settings ( given, sheet, why ) || !turning_turn ( stock::text ( given.get ( "processor" ) ) == "true", root, path, sheet, why ) ) {

		out.message = why;

		return false;

	}

	out.value = path;
	out.message = stock::text ( stock::writer ( ).add ( "turned " ).number ( sheet.rows ).add ( sheet.rows == 1 ? " row of " : " rows of " ).number ( sheet.columns ).add ( " frames at " ).number ( sheet.cell ).add ( " pixels into " ).add ( content::turned_output ( path, TURNED_COLOR ) ).add ( ", its normals and its depth" ).get ( ) );

	return true;

}

bool workshop::turning_update ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = turning_root ( at );
	stock::text asked ( given.get ( "path" ) ? given.get ( "path" ) : "" );
	bool processor = stock::text ( given.get ( "processor" ) ) == "true";
	stock::list < stock::text > paths;
	int32_t turned = 0;
	stock::text why;

	if ( asked.empty ( ) )
		turning_list ( root, paths );
	else
		paths.push ( asked );

	for ( const stock::text& path : paths ) {

		content::turned_sheet sheet;
		stock::text reason;

		if ( !content::turned_load ( turning_full ( root, path ), sheet, why ) ) {

			out.message = why;

			return false;

		}

		if ( asked.empty ( ) && !content::turned_stale ( root, path, sheet, reason ) )
			continue;

		if ( !turning_turn ( processor, root, path, sheet, why ) ) {

			out.message = stock::text ( stock::writer ( ).add ( path ).add ( ": " ).add ( why ).get ( ) );

			return false;

		}

		turned++;

	}

	out.value = stock::text ( stock::writer ( ).number ( turned ).get ( ) );
	out.message = stock::text ( asked.empty ( ) ? stock::writer ( ).add ( "turned " ).number ( turned ).add ( turned == 1 ? " sheet" : " sheets" ).add ( " again" ).get ( ) : stock::writer ( ).add ( "turned " ).add ( asked ).add ( " again" ).get ( ) );

	return true;

}

bool workshop::turning_check ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = turning_root ( at );
	stock::text asked ( given.get ( "path" ) ? given.get ( "path" ) : "" );
	stock::list < stock::text > paths;
	stock::writer said;
	int32_t stale = 0;

	if ( asked.empty ( ) )
		turning_list ( root, paths );
	else
		paths.push ( asked );

	if ( paths.empty ( ) ) {

		out.value = stock::text ( "0" );
		out.message = stock::text ( "the game has no turned sprites" );

		return true;

	}

	for ( const stock::text& path : paths ) {

		content::turned_sheet sheet;
		stock::text why;
		bool old = !content::turned_load ( turning_full ( root, path ), sheet, why ) || content::turned_stale ( root, path, sheet, why );

		stale += old ? 1 : 0;

		if ( !said.empty ( ) )
			said.add ( "; " );

		said.add ( path ).add ( old ? " is out of date: " : " is up to date: " ).add ( why );

	}

	out.value = asked.empty ( ) ? stock::text ( stock::writer ( ).number ( stale ).get ( ) ) : stock::text ( stale > 0 ? "stale" : "fresh" );
	out.message = stock::text ( said.get ( ) );

	return true;

}

bool workshop::turning_use ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = turning_root ( at );
	stock::text path ( given.get ( "path" ) ? given.get ( "path" ) : "" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	int32_t row = static_cast < int32_t > ( playing_whole ( given.get ( "row" ) ) );
	content::turned_sheet sheet;
	stock::text why;
	stock::text relative;

	if ( !content::turned_load ( turning_full ( root, path ), sheet, why ) ) {

		out.message = why;

		return false;

	}

	if ( sheet.columns <= 0 || row < 0 || row >= sheet.made.count ( ) || !( sheet.pixels > 0.0f ) ) {

		out.message = stock::text ( sheet.columns <= 0 ? "the sheet has not been turned yet" : "the sheet has no such row" );

		return false;

	}

	if ( stock::path_is_absolute ( path ) && stock::path_relative_to ( stock::path_normalize ( path ), stock::path_normalize ( root ), relative ) )
		path = relative;

	float meters = static_cast < float > ( sheet.cell ) / sheet.pixels;
	stock::writer size;
	stock::writer pivot;
	stock::writer columns;
	stock::writer rows;
	stock::writer first;
	stock::writer count;
	stock::writer rate;

	size.real ( meters ).letter ( ' ' ).real ( meters );
	pivot.real ( sheet.pivot [ 0 ] ).letter ( ' ' ).real ( sheet.pivot [ 1 ] );
	columns.number ( sheet.columns );
	rows.number ( sheet.rows );
	first.number ( row * sheet.columns );
	count.number ( sheet.made [ row ].frames );
	rate.real ( sheet.rate );

	bool fine = journal_set ( *at.doc, id, "sprite_2d.picture", actions_quoted ( content::turned_output ( path, TURNED_COLOR ) ).get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.normals", actions_quoted ( content::turned_output ( path, TURNED_NORMALS ) ).get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.columns", columns.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.rows", rows.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.size", size.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.pivot", pivot.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.frame", first.get ( ) );

	fine = fine && journal_set ( *at.doc, id, "flipbook.first", first.get ( ) ) && journal_set ( *at.doc, id, "flipbook.count", count.get ( ) ) && journal_set ( *at.doc, id, "flipbook.rate", rate.get ( ) );

	if ( fine && world::world_has ( *at.doc->in, journal_entity ( *at.doc, id ), at.doc->in->types.flat_3d ) )
		fine = journal_set ( *at.doc, id, "depth_3d.picture", actions_quoted ( content::turned_output ( path, TURNED_DEPTH ) ).get ( ) ) && journal_set ( *at.doc, id, "depth_3d.near", stock::writer ( ).real ( sheet.near ).get ( ) ) && journal_set ( *at.doc, id, "depth_3d.far", stock::writer ( ).real ( sheet.far ).get ( ) );

	if ( !fine ) {

		out.message = stock::text ( "the entity could not take the sheet" );

		return false;

	}

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "it plays " ).add ( sheet.made [ row ].clip.empty ( ) ? stock::text ( "the model at rest" ) : sheet.made [ row ].clip ).add ( " from " ).real ( sheet.made [ row ].yaw ).add ( " degrees, " ).number ( sheet.made [ row ].frames ).add ( " frames at " ).real ( sheet.rate ).add ( " a second" ).get ( ) );

	return true;

}

void workshop::turning_state_load ( turning_state& kept, const stock::text& root ) {

	content::turned_sheet sheet;
	stock::text why;
	stock::list < stock::text > angles;

	kept.loaded_for = kept.path;
	kept.checked = false;
	kept.exists = content::turned_is ( kept.path ) && content::turned_load ( turning_full ( root, kept.path ), sheet, why );

	if ( !kept.exists )
		return;

	kept.sheet = sheet;
	kept.model = sheet.model;
	kept.clips = turning_joined ( sheet.clips, ", " );

	for ( float yaw : sheet.yaws )
		angles.push ( stock::text ( stock::writer ( ).real ( yaw ).get ( ) ) );

	kept.angles = turning_joined ( angles, " " );
	kept.pitch = stock::text ( stock::writer ( ).real ( sheet.pitch ).get ( ) );
	kept.rate = stock::text ( stock::writer ( ).real ( sheet.rate ).get ( ) );
	kept.cell = stock::text ( stock::writer ( ).number ( sheet.cell ).get ( ) );
	kept.lit = sheet.lit;
	kept.palette = sheet.palette;
	kept.outline = sheet.outline;
	kept.row = stock::clamp ( kept.row, 0, stock::max ( sheet.made.count ( ) - 1, 0 ) );

}

void workshop::turning_state_check ( turning_state& kept, const stock::text& root ) {

	content::turned_sheet sheet;
	stock::text why;

	kept.checked = true;

	if ( !content::turned_is ( kept.path ) ) {

		kept.stale = true;
		kept.status = stock::text ( "Name the sheet's file, ending .turned" );

		return;

	}

	if ( !content::turned_load ( turning_full ( root, kept.path ), sheet, why ) ) {

		kept.exists = false;
		kept.stale = true;
		kept.status = stock::text ( "A new sheet: set it up and turn it" );

		return;

	}

	kept.exists = true;
	kept.sheet = sheet;
	kept.stale = content::turned_stale ( root, kept.path, sheet, why );
	kept.status = stock::text ( stock::writer ( ).add ( kept.stale ? "Out of date: " : "Up to date: " ).add ( why ).get ( ) );

}

stock::text workshop::turning_command ( const turning_state& kept ) {

	stock::writer line;

	line.add ( "turned_make path=" ).add ( actions_quoted ( kept.path ) ).add ( " model=" ).add ( actions_quoted ( kept.model ) );
	line.add ( " clips=" ).add ( actions_quoted ( kept.clips ) ).add ( " angles=" ).add ( actions_quoted ( kept.angles.empty ( ) ? stock::text ( "0" ) : kept.angles ) );
	line.add ( " pitch=" ).add ( actions_quoted ( kept.pitch.empty ( ) ? stock::text ( "0" ) : kept.pitch ) ).add ( " rate=" ).add ( actions_quoted ( kept.rate.empty ( ) ? stock::text ( "12" ) : kept.rate ) );
	line.add ( " cell=" ).add ( actions_quoted ( kept.cell.empty ( ) ? stock::text ( "32" ) : kept.cell ) ).add ( kept.lit ? " light=lit" : " light=flat" );
	line.add ( " palette=" ).add ( actions_quoted ( kept.palette ) ).add ( " outline=" ).add ( actions_quoted ( kept.outline ) );

	if ( kept.processor )
		line.add ( " processor=true" );

	return stock::text ( line.get ( ) );

}