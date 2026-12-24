#include "workshop/toning/toning.h"
#include "workshop/browsing/browsing.h"
#include "workshop/machining/machining.h"
#include "workshop/mixing/mixing.h"
#include "workshop/project/project.h"
#include "workshop/rigging/rigging.h"
#include "play/tones/tones.h"
#include "sound/tones/mending/mending.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::toning_register ( action_registry& registry ) {

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	const argument_row path = { .name = "path", .tip = "The tone's file in the game's folder, such as sounds/thud.tone", .required = true };
	const argument_row node = { .name = "node", .tip = "The node's name", .required = true };
	const argument_row across = { .name = "x", .kind = argument_kind::NUMBER, .tip = "Where the node is drawn, across" };
	const argument_row down = { .name = "y", .kind = argument_kind::NUMBER, .tip = "Where the node is drawn, down" };
	const argument_row file = { .name = "file", .tip = "The sound file that grains are cut from" };
	const argument_row wave = { .name = "wave", .tip = "The wave of this tone that a wave node plays" };
	const char* kinds = "sine triangle saw square wave noise grains steps line envelope lowpass highpass bandpass mix bend";
	const action_row rows [ ] = {
		{
			.name = "tone_make",
			.title = "Make tone",
			.description = "Writes a .tone file with a sine and an envelope, a sound made while it plays, and shows it in the Tone view.",
			.keywords = "sound synthesis synthesizer oscillator procedural",
			.needs = edits,
			.journaled = false,
			.run = toning_make,
			.arguments = { path }
		},
		{
			.name = "tone_show",
			.title = "Show tone",
			.description = "Shows a .tone file in the Tone view.",
			.keywords = "sound synthesis edit graph",
			.needs = edits,
			.journaled = false,
			.run = toning_show,
			.arguments = { path, { .name = "node", .tip = "A node to select" } }
		},
		{
			.name = "tone_set",
			.title = "Change tone",
			.description = "Sets how long a tone is and which nodes are heard. It is one step.",
			.keywords = "sound synthesis length output stereo",
			.needs = edits,
			.run = toning_set,
			.arguments = {
				path,
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "Seconds, from 0 for no end to 600; kept when left out" },
				{ .name = "left", .tip = "The node that is heard, on the left when right names another; kept when left out" },
				{ .name = "right", .tip = "The node heard on the right, or none for the same on both sides; kept when left out" }
			}
		},
		{
			.name = "tone_node_add",
			.title = "Add node",
			.description = "Adds a node to a tone, with its usual settings. It is one step.",
			.keywords = "sound synthesis oscillator filter envelope noise grains",
			.needs = edits,
			.run = toning_node_add,
			.arguments = { path, { .name = "kind", .kind = argument_kind::CHOICE, .tip = "What it does", .required = true, .choices = kinds }, { .name = "name", .tip = "Its name; one is made from its kind when left out" }, across, down, file, wave }
		},
		{
			.name = "tone_node_set",
			.title = "Change node",
			.description = "Renames a node of a tone, moves it, or gives it another sound file or wave. It is one step.",
			.keywords = "sound synthesis rename move",
			.needs = edits,
			.run = toning_node_set,
			.arguments = { path, node, { .name = "name", .tip = "Its new name; kept when left out" }, across, down, file, wave }
		},
		{
			.name = "tone_input_set",
			.title = "Set node input",
			.description = "Sets an input of a node to a number, or connects it to a knob or another node. A node cannot end up hearing itself. It is one step.",
			.keywords = "sound synthesis connect wire link modulate",
			.needs = edits,
			.run = toning_input_set,
			.arguments = {
				path,
				node,
				{ .name = "input", .tip = "The input's name, such as pitch", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "A number for it, which disconnects it" },
				{ .name = "source", .tip = "The knob or node it takes, or none for its usual number" },
				{ .name = "times", .kind = argument_kind::NUMBER, .tip = "What the source is multiplied by; kept when left out" },
				{ .name = "plus", .kind = argument_kind::NUMBER, .tip = "What is added after that; kept when left out" }
			}
		},
		{
			.name = "tone_knob_set",
			.title = "Set tone knob",
			.description = "Adds a knob that the game turns with sounds.tune, or changes one. It is one step.",
			.keywords = "sound synthesis parameter setting",
			.needs = edits,
			.run = toning_knob_set,
			.arguments = {
				path,
				{ .name = "knob", .tip = "The knob's name; a new one is added", .required = true },
				{ .name = "name", .tip = "Its new name; kept when left out" },
				{ .name = "usual", .kind = argument_kind::NUMBER, .tip = "Where it stands until it is turned; kept when left out" },
				{ .name = "least", .kind = argument_kind::NUMBER, .tip = "The least it goes to; kept when left out" },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "The most it goes to; kept when left out" }
			}
		},
		{
			.name = "tone_wave_set",
			.title = "Set tone wave",
			.description = "Adds a wave for wave nodes to play, or changes one. It is one step.",
			.keywords = "sound synthesis wavetable harmonics overtones",
			.needs = edits,
			.run = toning_wave_set,
			.arguments = {
				path,
				{ .name = "wave", .tip = "The wave's name; a new one is added", .required = true },
				{ .name = "name", .tip = "Its new name; kept when left out" },
				{ .name = "parts", .tip = "The level of each overtone with spaces between, up to 64, such as 1 0.5 0 0.25; kept when left out" }
			}
		},
		{
			.name = "tone_remove",
			.title = "Remove from tone",
			.description = "Removes a node, knob or wave from a tone. What it fed gets a number again. It is one step.",
			.keywords = "sound synthesis delete",
			.needs = edits,
			.run = toning_remove,
			.arguments = { path, { .name = "name", .tip = "The node's, knob's or wave's name", .required = true } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::toning_open ( const action_context& at, const action_values& given, toning_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out.path = browsing_place ( *at.game, stock::text ( given.get ( "path" ) ) );

	if ( os::file_load ( out.path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read the tone " ).add ( given.get ( "path" ) ).add ( "; tone_make makes one" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	if ( !sound::tone_read ( out.before.get ( ), out.before.size ( ), out.made, why ) )
		return false;

	sound::mending_place ( out.made );

	return true;

}

bool workshop::toning_store ( action_context& at, toning_edit& edit, const char* title, action_result& out ) {

	sound::mending_order ( edit.made );

	stock::text after = sound::tone_write ( edit.made );
	stock::text why;
	sound::tone checked;

	if ( !sound::tone_read ( after.get ( ), after.size ( ), checked, why ) ) {

		int32_t said = why.find ( ": " );

		out.message = why.starts ( "line " ) && said >= 0 ? why.part ( said + 2, why.size ( ) - said - 2 ) : why;

		return false;

	}

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, mixing_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::toning_named ( const sound::tone& in, const stock::text& name, stock::text& why ) {

	bool fine = !name.empty ( ) && stock::lines_word_letter ( name.get ( ) [ 0 ], true );

	for ( int32_t i = 1; i < name.size ( ); i++ )
		fine = fine && stock::lines_word_letter ( name.get ( ) [ i ], false );

	if ( !fine )
		why = stock::text ( "a name starts with a letter and has letters, digits and _ after it" );
	else if ( sound::tone_taken ( in, name.get ( ) ) )
		why = stock::writer ( ).add ( "the tone already has a " ).add ( name ).take ( );

	return fine && !sound::tone_taken ( in, name.get ( ) );

}

stock::text workshop::toning_free ( const sound::tone& in, const char* stem ) {

	stock::text name = stock::text ( stem );

	for ( int32_t n = 2; sound::tone_taken ( in, name.get ( ) ); n++ )
		name = stock::writer ( ).add ( stem ).number ( n ).take ( );

	return name;

}

int32_t workshop::toning_node ( const toning_edit& edit, const char* name, stock::text& why ) {

	int32_t found = sound::tone_find ( edit.made, name );

	if ( found < 0 )
		why = stock::writer ( ).add ( "the tone has no node " ).add ( name ).take ( );

	return found;

}

bool workshop::toning_make ( action_context& at, const action_values& given, action_result& out ) {

	const char* fresh = "lathe tone 1\nlength 0.5\nnode shape envelope decay 0.4 at 0 0\nnode tone sine level shape times 0.5 at 208 0\nout tone\n";
	stock::text path = stock::text ( given.get ( "path" ) );

	if ( !sound::tone_known ( path ) )
		path = stock::writer ( ).add ( path ).add ( TONE_EXTENSION ).take ( );

	stock::text full = browsing_place ( *at.game, path );

	if ( os::file_exists ( full ) ) {

		out.message = stock::writer ( ).add ( "there is already a file " ).add ( path ).take ( );

		return false;

	}

	os::folder_create ( stock::path_parent ( full ) );

	if ( !mixing_write ( full, stock::text ( fresh ), out.message ) )
		return false;

	if ( at.toning )
		at.toning->path = path;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TONE ) );

	out.value = path;
	out.message = stock::writer ( ).add ( "made " ).add ( path ).take ( );

	return true;

}

bool workshop::toning_show ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !at.toning || !at.layout ) {

		out.message = stock::text ( "there is no Tone view here" );

		return false;

	}

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	if ( machining_given ( given, "node" ) && toning_node ( edit, given.get ( "node" ), out.message ) < 0 )
		return false;

	at.toning->path = stock::text ( given.get ( "path" ) );
	at.toning->node = stock::text ( given.get ( "node" ) );
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TONE ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( at.toning->path ).take ( );

	return true;

}

bool workshop::toning_set ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	edit.made.seconds = static_cast < float > ( rigging_number ( given, "length", static_cast < double > ( edit.made.seconds ) ) );

	if ( machining_given ( given, "left" ) )
		edit.made.out [ 0 ] = stock::text ( given.get ( "left" ) );

	if ( machining_given ( given, "right" ) )
		edit.made.out [ 1 ] = stock::equal ( given.get ( "right" ), "none" ) ? stock::text ( ) : stock::text ( given.get ( "right" ) );

	for ( const stock::text& each : edit.made.out )
		if ( !each.empty ( ) && toning_node ( edit, each.get ( ), out.message ) < 0 )
			return false;

	out.message = stock::writer ( ).add ( "changed " ).add ( given.get ( "path" ) ).take ( );

	return toning_store ( at, edit, "Change tone", out );

}

bool workshop::toning_node_add ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;
	int32_t kind = 0;

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	for ( int32_t k = 0; k < TONE_KINDS; k++ )
		if ( stock::equal ( given.get ( "kind" ), sound::tone_abouts [ k ].name ) )
			kind = k;

	stock::text name = machining_given ( given, "name" ) ? stock::text ( given.get ( "name" ) ) : toning_free ( edit.made, given.get ( "kind" ) );

	if ( !toning_named ( edit.made, name, out.message ) )
		return false;

	sound::tone_node made = sound::tone_fresh ( static_cast < sound::tone_kind > ( kind ), name );

	made.x = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );
	made.y = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );

	if ( made.kind == sound::tone_kind::GRAINS )
		made.from = stock::text ( given.get ( "file" ) );

	if ( made.kind == sound::tone_kind::WAVE ) {

		if ( edit.made.waves.empty ( ) ) {

			sound::tone_wave wave;

			wave.name = toning_free ( edit.made, "overtones" );
			wave.parts.push ( 1.0f );
			wave.parts.push ( 0.5f );
			wave.parts.push ( 0.25f );
			edit.made.waves.push ( stock::move ( wave ) );

		}

		made.from = machining_given ( given, "wave" ) ? stock::text ( given.get ( "wave" ) ) : edit.made.waves [ 0 ].name;

	}

	if ( edit.made.out [ 0 ].empty ( ) )
		edit.made.out [ 0 ] = name;

	edit.made.nodes.push ( stock::move ( made ) );
	out.value = name;
	out.message = stock::writer ( ).add ( "added the node " ).add ( name ).take ( );

	if ( !toning_store ( at, edit, "Add node", out ) )
		return false;

	if ( at.toning )
		at.toning->node = name;

	return true;

}

bool workshop::toning_node_set ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	int32_t found = toning_node ( edit, given.get ( "node" ), out.message );

	if ( found < 0 )
		return false;

	sound::tone_node& one = edit.made.nodes [ found ];
	stock::text was = one.name;
	stock::text name = machining_given ( given, "name" ) ? stock::text ( given.get ( "name" ) ) : was;

	one.x = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( one.x ) ) );
	one.y = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( one.y ) ) );

	if ( machining_given ( given, one.kind == sound::tone_kind::GRAINS ? "file" : "wave" ) )
		one.from = stock::text ( given.get ( one.kind == sound::tone_kind::GRAINS ? "file" : "wave" ) );

	if ( !( name == was ) && !toning_named ( edit.made, name, out.message ) )
		return false;

	sound::mending_rename ( edit.made, was, name );
	out.message = stock::writer ( ).add ( "changed the node " ).add ( name ).take ( );

	if ( !toning_store ( at, edit, "Change node", out ) )
		return false;

	if ( at.toning && at.toning->node == was )
		at.toning->node = name;

	return true;

}

bool workshop::toning_input_set ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	int32_t found = toning_node ( edit, given.get ( "node" ), out.message );
	int32_t input = -1;

	if ( found < 0 )
		return false;

	sound::tone_node& one = edit.made.nodes [ found ];
	const sound::tone_about& about = sound::tone_abouts [ static_cast < int32_t > ( one.kind ) ];

	for ( int32_t i = 0; i < about.count; i++ )
		if ( stock::equal ( given.get ( "input" ), about.inputs [ i ].name ) )
			input = i;

	if ( input < 0 ) {

		out.message = stock::writer ( ).add ( one.name ).add ( " has no input " ).add ( given.get ( "input" ) ).take ( );

		return false;

	}

	sound::tone_input& to = one.inputs [ input ];

	if ( machining_given ( given, "value" ) || stock::equal ( given.get ( "source" ), "none" ) ) {

		to = sound::tone_input ( );
		to.plus = static_cast < float > ( rigging_number ( given, "value", static_cast < double > ( about.inputs [ input ].usual ) ) );

	} else if ( machining_given ( given, "source" ) ) {

		if ( sound::mending_leads ( edit.made, one.name.get ( ), given.get ( "source" ) ) ) {

			out.message = stock::writer ( ).add ( one.name ).add ( " feeds " ).add ( given.get ( "source" ) ).add ( " already, and a node cannot hear itself" ).take ( );

			return false;

		}

		if ( to.source.empty ( ) )
			to.plus = 0.0f;

		to.source = stock::text ( given.get ( "source" ) );

	}

	if ( to.source.empty ( ) && ( machining_given ( given, "times" ) || machining_given ( given, "plus" ) ) ) {

		out.message = stock::text ( "times and plus fit what a source gives; this input has none" );

		return false;

	}

	to.times = static_cast < float > ( rigging_number ( given, "times", static_cast < double > ( to.times ) ) );
	to.plus = static_cast < float > ( rigging_number ( given, "plus", static_cast < double > ( to.plus ) ) );
	out.message = stock::writer ( ).add ( "set " ).add ( about.inputs [ input ].name ).add ( " of " ).add ( one.name ).take ( );

	return toning_store ( at, edit, "Set node input", out );

}

bool workshop::toning_knob_set ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	stock::text was = stock::text ( given.get ( "knob" ) );
	stock::text name = machining_given ( given, "name" ) ? stock::text ( given.get ( "name" ) ) : was;
	int32_t found = sound::tone_find_knob ( edit.made, was.get ( ) );

	if ( ( found < 0 || !( name == was ) ) && !toning_named ( edit.made, name, out.message ) )
		return false;

	if ( found < 0 ) {

		sound::tone_knob made;

		found = edit.made.knobs.count ( );
		made.name = was = name;
		edit.made.knobs.push ( stock::move ( made ) );

	}

	sound::tone_knob& one = edit.made.knobs [ found ];

	one.usual = static_cast < float > ( rigging_number ( given, "usual", static_cast < double > ( one.usual ) ) );
	one.least = static_cast < float > ( rigging_number ( given, "least", static_cast < double > ( one.least ) ) );
	one.most = static_cast < float > ( rigging_number ( given, "most", static_cast < double > ( one.most ) ) );
	sound::mending_rename ( edit.made, was, name );
	out.value = name;
	out.message = stock::writer ( ).add ( "set the knob " ).add ( name ).take ( );

	return toning_store ( at, edit, "Set tone knob", out );

}

bool workshop::toning_wave_set ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !toning_open ( at, given, edit, out.message ) )
		return false;

	stock::text was = stock::text ( given.get ( "wave" ) );
	stock::text name = machining_given ( given, "name" ) ? stock::text ( given.get ( "name" ) ) : was;
	int32_t found = sound::tone_find_wave ( edit.made, was.get ( ) );

	if ( ( found < 0 || !( name == was ) ) && !toning_named ( edit.made, name, out.message ) )
		return false;

	if ( found < 0 ) {

		sound::tone_wave made;

		found = edit.made.waves.count ( );
		made.name = was = name;
		made.parts.push ( 1.0f );
		edit.made.waves.push ( stock::move ( made ) );

	}

	if ( machining_given ( given, "parts" ) ) {

		stock::text parts = stock::text ( given.get ( "parts" ) );
		sound::tone_wave& one = edit.made.waves [ found ];

		one.parts.clear ( );

		for ( int32_t from = 0; from < parts.size ( ); ) {

			int32_t gap = parts.find ( " ", from );
			int32_t end = gap < 0 ? parts.size ( ) : gap;
			double level = 0.0;

			if ( end > from && !stock::scan_real ( parts.get ( ) + from, end - from, level ).fine ) {

				out.message = stock::text ( "a wave's parts are numbers with spaces between" );

				return false;

			}

			if ( end > from )
				one.parts.push ( static_cast < float > ( level ) );

			from = end + 1;

		}

	}

	sound::mending_rename ( edit.made, was, name );
	out.value = name;
	out.message = stock::writer ( ).add ( "set the wave " ).add ( name ).take ( );

	return toning_store ( at, edit, "Set tone wave", out );

}

bool workshop::toning_remove ( action_context& at, const action_values& given, action_result& out ) {

	toning_edit edit;

	if ( !toning_open ( at, given, edit, out.message ) || !sound::mending_remove ( edit.made, stock::text ( given.get ( "name" ) ), out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "removed " ).add ( given.get ( "name" ) ).take ( );

	return toning_store ( at, edit, "Remove from tone", out );

}

void workshop::toning_look ( toning_sheet& sheet, const project* game ) {

	stock::text path = game && !sheet.path.empty ( ) ? browsing_place ( *game, sheet.path ) : stock::text ( );
	os::file_facts facts;
	bool found = !path.empty ( ) && os::file_look ( path, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( path == sheet.full && stamp == sheet.stamp && size == sheet.size )
		return;

	stock::list < uint8_t > bytes;

	if ( !( path == sheet.full ) )
		sheet.pan [ 0 ] = sheet.pan [ 1 ] = 0.0f;

	sheet.full = path;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.drag = toning_drag::NONE;
	sheet.problem = stock::text ( path.empty ( ) || found ? "" : "the file is missing" );
	sheet.ready = found && os::file_load ( path, bytes ) == os::file_error::NONE && sound::tone_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet.file, sheet.problem );
	sound::mending_place ( sheet.file );

	if ( sheet.ready )
		toning_picture ( sheet, *game );

}

void workshop::toning_picture ( toning_sheet& sheet, const project& game ) {

	float left [ BLOCK_CHUNK ];
	float right [ BLOCK_CHUNK ];
	float* planes [ 2 ] = { left, right };
	sound::block_unit unit;
	bool ended = false;

	for ( auto& each : sheet.picture )
		each [ 0 ] = each [ 1 ] = 0.0f;

	sheet.seconds = sheet.file.seconds > 0.0f ? stock::min ( sheet.file.seconds, TONING_PICTURE_SECONDS ) : TONING_PICTURE_SECONDS;

	sheet.bench.root = browsing_root ( game );

	if ( !play::hearing_start ( sheet.bench, false ) )
		return;

	sound::block_kind* kind = play::tones_find ( sheet.bench, sheet.path );
	int32_t frames = static_cast < int32_t > ( sheet.seconds * static_cast < float > ( sheet.bench.mixer.settings.sample_rate ) );

	if ( !kind )
		sheet.problem = sheet.bench.problem;

	for ( int32_t at = 0; kind && !ended && at < frames; at += BLOCK_CHUNK ) {

		if ( ( at == 0 && !sound::block_make ( unit, *kind ) ) || !sound::block_run ( unit, planes, kind->channels, BLOCK_CHUNK, static_cast < float > ( sheet.bench.mixer.settings.sample_rate ), ended ) )
			break;

		for ( int32_t i = 0; i < BLOCK_CHUNK; i++ ) {

			float* column = sheet.picture [ stock::min ( static_cast < int32_t > ( static_cast < int64_t > ( at + i ) * TONING_PICTURE / frames ), TONING_PICTURE - 1 ) ];

			for ( int32_t c = 0; c < kind->channels; c++ ) {

				column [ 0 ] = stock::min ( column [ 0 ], planes [ c ] [ i ] );
				column [ 1 ] = stock::max ( column [ 1 ], planes [ c ] [ i ] );

			}

		}

	}

	play::hearing_stop ( sheet.bench );

}