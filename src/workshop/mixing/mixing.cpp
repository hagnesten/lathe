#include "workshop/mixing/mixing.h"
#include "workshop/configuring/configuring.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "sound/mixing/altering/altering.h"
#include "sound/mixing/levels/levels.h"
#include "sound/outputs/speakers/speakers.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::mixing_register ( action_registry& registry ) {

	stock::writer kinds;

	for ( int32_t k = 1; k < CATALOG_KINDS; k++ )
		kinds.add ( k > 1 ? " " : "" ).add ( sound::catalog_effects [ k ].name );

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	const argument_row bus = { .name = "bus", .tip = "The bus, by name", .required = true };
	const argument_row effect = { .name = "effect", .tip = "The effect, by the name it has on the bus", .required = true };
	const argument_row mood = { .name = "mood", .tip = "Change it in this mood only; the mixer itself when left out" };
	const argument_row name = { .name = "name", .tip = "The mood, by name", .required = true };
	const argument_row seconds = { .name = "seconds", .kind = argument_kind::NUMBER, .tip = "How long the mix takes to glide into it, from 0 to 60; kept when left out" };
	const action_row rows [ ] = {
		{
			.name = "mixer_create",
			.title = "Create mixer",
			.description = "Gives the open project a mixer file with only the master bus, or uses the file at that path if there is one.",
			.keywords = "sound mixer new bus audio volume",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = mixing_create,
			.arguments = { { .name = "path", .tip = "Where the mixer file goes in the project's folder", .fallback = MIXING_FILE } }
		},
		{
			.name = "mixer_limits",
			.title = "Change mixer limits",
			.description = "Changes how many sounds play and are heard at once, the limiter on the master bus, the speakers the game is mixed for, and whether it follows the system's output. A new number of voices or speakers is used from the next Play.",
			.keywords = "sound mixer voices limiter ceiling release",
			.needs = edits,
			.run = mixing_limits,
			.arguments = {
				{ .name = "voices", .kind = argument_kind::WHOLE, .tip = "The most sounds playing at once; kept when left out" },
				{ .name = "mixed", .kind = argument_kind::WHOLE, .tip = "The most of them heard at once, the loudest first; kept when left out" },
				{ .name = "ceiling", .kind = argument_kind::NUMBER, .tip = "The loudest the limiter lets out, in decibels from -24 to 0; kept when left out" },
				{ .name = "release", .kind = argument_kind::NUMBER, .tip = "Seconds the limiter takes to let go, from 0.001 to 5; kept when left out" },
				{ .name = "speakers", .tip = "The speakers the game is mixed for: device, mono, stereo, headphones, quad, 5.1, 7.1 or 7.1.4; kept when left out" },
				{ .name = "follow", .kind = argument_kind::TRUTH, .tip = "Whether the sound moves when another device becomes the system's output; kept when left out" }
			}
		},
		{
			.name = "mixer_bus_add",
			.title = "Add bus",
			.description = "Adds a bus to the mixer. It is one step.",
			.keywords = "sound mixer new bus group channel",
			.needs = edits,
			.run = mixing_bus_add,
			.arguments = {
				{ .name = "name", .tip = "The new bus's name: letters, digits and _", .required = true },
				{ .name = "parent", .tip = "The bus it plays into", .fallback = DESK_MASTER }
			}
		},
		{
			.name = "mixer_bus_set",
			.title = "Change bus",
			.description = "Renames, reroutes, mutes or solos a bus, limits how many voices it plays at once, or sets its level in the mixer or in one mood. It is one step.",
			.keywords = "sound mixer bus gain volume level mute solo parent rename",
			.needs = edits,
			.run = mixing_bus_set,
			.arguments = {
				bus,
				{ .name = "name", .tip = "A new name, changed wherever the mixer uses it; kept when left out" },
				{ .name = "parent", .tip = "The bus it plays into; kept when left out" },
				{ .name = "gain", .kind = argument_kind::NUMBER, .tip = "The level in decibels, from -96, which is silent, to 24; kept when left out" },
				{ .name = "mute", .kind = argument_kind::TRUTH, .tip = "Whether it is silenced; kept when left out" },
				{ .name = "solo", .kind = argument_kind::TRUTH, .tip = "Whether only it and other soloed buses are heard; kept when left out" },
				{ .name = "heard", .kind = argument_kind::NUMBER, .tip = "How many voices it plays at once with the buses under it, at most 4096; 0 is no limit; kept when left out" },
				mood
			}
		},
		{
			.name = "mixer_bus_remove",
			.title = "Remove bus",
			.description = "Removes a bus with its effects and every send to it; the buses that played into it play into its parent. It is one step.",
			.keywords = "sound mixer bus delete",
			.needs = edits,
			.run = mixing_bus_remove,
			.arguments = { bus }
		},
		{
			.name = "mixer_send_set",
			.title = "Set send",
			.description = "Sends a copy of a bus to another bus at a level, or changes the level of the send it already has. It is one step.",
			.keywords = "sound mixer send add level reverb",
			.needs = edits,
			.run = mixing_send_set,
			.arguments = {
				bus,
				{ .name = "to", .tip = "The bus the send feeds", .required = true },
				{ .name = "level", .kind = argument_kind::NUMBER, .tip = "How loud the copy is, in decibels from -96 to 24", .fallback = "0" }
			}
		},
		{
			.name = "mixer_send_remove",
			.title = "Remove send",
			.description = "Removes a bus's send to another bus. It is one step.",
			.keywords = "sound mixer send delete",
			.needs = edits,
			.run = mixing_send_remove,
			.arguments = { bus, { .name = "to", .tip = "The bus the send feeds", .required = true } }
		},
		{
			.name = "mixer_effect_add",
			.title = "Add effect",
			.description = "Puts an effect at the end of a bus's effects with its usual settings. It is one step.",
			.keywords = "sound mixer effect filter compressor reverb delay insert",
			.needs = edits,
			.run = mixing_effect_add,
			.arguments = {
				bus,
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What the effect does", .required = true, .choices = kinds.get ( ) },
				{ .name = "name", .tip = "Its name on the bus; what it does, numbered if that is taken, when left out" }
			}
		},
		{
			.name = "mixer_effect_set",
			.title = "Change effect",
			.description = "Changes a setting of an effect or turns it on or off, in the mixer or in one mood, or changes its name, the bus it listens to, the recording it plays through or the sound block of the game's code it runs. It is one step.",
			.keywords = "sound mixer effect setting frequency threshold ducking",
			.needs = edits,
			.run = mixing_effect_set,
			.arguments = {
				bus,
				effect,
				{ .name = "setting", .tip = "A setting of the effect to change, such as frequency" },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "The setting's new value" },
				{ .name = "on", .kind = argument_kind::TRUTH, .tip = "Whether the bus goes through it; kept when left out" },
				{ .name = "name", .tip = "A new name on the bus; kept when left out" },
				{ .name = "key", .tip = "The bus a compressor listens to in place of its own, or none; kept when left out" },
				{ .name = "code", .tip = "The sound block of the game's code a block runs, by name; kept when left out" },
				{ .name = "file", .tip = "The sound file a convolution plays through, from the game's folder; kept when left out" },
				mood
			}
		},
		{
			.name = "mixer_effect_move",
			.title = "Move effect",
			.description = "Changes where an effect comes in its bus's order. It is one step.",
			.keywords = "sound mixer effect order earlier later",
			.needs = edits,
			.run = mixing_effect_move,
			.arguments = { bus, effect, { .name = "place", .kind = argument_kind::WHOLE, .tip = "Where it goes in the bus's order, counted from 0, which hears the bus first", .required = true, .least = 0.0 } }
		},
		{
			.name = "mixer_effect_remove",
			.title = "Remove effect",
			.description = "Takes an effect off a bus. It is one step.",
			.keywords = "sound mixer effect delete",
			.needs = edits,
			.run = mixing_effect_remove,
			.arguments = { bus, effect }
		},
		{
			.name = "mixer_mood_add",
			.title = "Add mood",
			.description = "Adds a mood that changes nothing yet; set levels and effects in it with the mood argument of mixer_bus_set and mixer_effect_set. It is one step.",
			.keywords = "sound mixer mood new state",
			.needs = edits,
			.run = mixing_mood_add,
			.arguments = { name, seconds }
		},
		{
			.name = "mixer_mood_set",
			.title = "Change mood",
			.description = "Renames a mood or changes how long the mix takes to glide into it. It is one step.",
			.keywords = "sound mixer mood seconds rename",
			.needs = edits,
			.run = mixing_mood_set,
			.arguments = { name, seconds, { .name = "rename", .tip = "A new name; kept when left out" } }
		},
		{
			.name = "mixer_mood_clear",
			.title = "Clear from mood",
			.description = "Makes a mood leave a bus's level, or one of its effects, as the mixer has it. It is one step.",
			.keywords = "sound mixer mood reset clear",
			.needs = edits,
			.run = mixing_mood_clear,
			.arguments = { name, bus, { .name = "effect", .tip = "The effect on that bus to leave alone; the bus's level when left out" } }
		},
		{
			.name = "mixer_mood_remove",
			.title = "Remove mood",
			.description = "Removes a mood from the mixer. It is one step.",
			.keywords = "sound mixer mood delete",
			.needs = edits,
			.run = mixing_mood_remove,
			.arguments = { name }
		},
		{
			.name = "mixer_mood_play",
			.title = "Play mood",
			.description = "Glides the playing game's mix into a mood, or back out of it.",
			.keywords = "sound mixer mood blend switch",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = mixing_mood_play,
			.arguments = {
				{ .name = "name", .tip = "The mood, by name; back to the mixer as it is when left out" },
				{ .name = "seconds", .kind = argument_kind::NUMBER, .tip = "How long the glide takes; the mood's own time when left out" }
			}
		},
		{
			.name = "mixer_page",
			.title = "Show mixer page",
			.description = "Shows the Mixer view on its strips, on the way sound flows between the buses, or on the log of what played.",
			.keywords = "sound mixer strips flow graph log history events",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = mixing_page_show,
			.arguments = {
				{ .name = "page", .tip = "strips, flow or log", .required = true }
			}
		},
		{
			.name = "sound_log",
			.title = "Read sound log",
			.description = "Lists what the playing game's sound did: what started, ended, went unheard, was asked for or went wrong, and when.",
			.keywords = "sound log history events voices debug",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = mixing_log,
			.arguments = {
				{ .name = "find", .tip = "Only lines with this in them, such as a file, a bus or ended" },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "How many of the newest lines, 50 when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::mixing_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	if ( os::file_replace ( path, text.get ( ), text.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool workshop::mixing_step ( const journal_step& step ) {

	for ( const journal_op& op : step.ops )
		if ( op.write != mixing_write )
			return false;

	return true;

}

bool workshop::mixing_open ( const action_context& at, mixing_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( at.game->mixer.empty ( ) ) {

		why = stock::text ( "the project has no mixer; mixer_create makes one" );

		return false;

	}

	out.path = project_path ( *at.game, at.game->mixer );

	if ( os::file_load ( out.path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( out.path ).add ( "; mixer_create makes it" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return sound::desk_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::mixing_store ( action_context& at, const mixing_edit& edit, const char* title, action_result& out ) {

	stock::text after = sound::desk_text ( edit.made );
	stock::text why;
	sound::desk checked;

	if ( !sound::desk_read ( after.get ( ), after.size ( ), checked, why ) ) {

		int32_t said = why.find ( ": " );

		out.message = why.starts ( "line " ) && said >= 0 ? why.part ( said + 2, why.size ( ) - said - 2 ) : why;

		return false;

	}

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, mixing_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::mixing_named ( const stock::text& name, const char* what, stock::text& why ) {

	if ( sound::desk_name ( name ) )
		return true;

	why = stock::writer ( ).add ( what ).add ( "'s name is letters, digits and _, starting with a letter" ).take ( );

	return false;

}

int32_t workshop::mixing_bus ( const mixing_edit& edit, const char* name, stock::text& why ) {

	int32_t found = sound::desk_find ( edit.made, name );

	if ( found < 0 )
		why = stock::writer ( ).add ( "there is no bus named " ).add ( name ).take ( );

	return found;

}

int32_t workshop::mixing_effect ( const mixing_edit& edit, int32_t bus, const char* name, stock::text& why ) {

	int32_t found = sound::desk_find_effect ( edit.made.buses [ bus ], name );

	if ( found < 0 )
		why = stock::writer ( ).add ( edit.made.buses [ bus ].name ).add ( " has no effect named " ).add ( name ).take ( );

	return found;

}

int32_t workshop::mixing_mood ( const mixing_edit& edit, const char* name, stock::text& why ) {

	int32_t found = sound::desk_find_mood ( edit.made, name );

	if ( found < 0 )
		why = stock::writer ( ).add ( "there is no mood named " ).add ( name ).take ( );

	return found;

}

bool workshop::mixing_create ( action_context& at, const action_values& given, action_result& out ) {

	bool named = !at.game->mixer.empty ( );
	stock::text file = named ? at.game->mixer : stock::text ( given.get ( "path" ) );
	stock::text full = project_path ( *at.game, file );
	bool there = os::file_exists ( full );
	sound::desk made;

	if ( named && there ) {

		out.message = stock::writer ( ).add ( "the project already has a mixer, " ).add ( file ).take ( );

		return false;

	}

	sound::desk_start ( made );

	if ( !there && !mixing_write ( full, sound::desk_text ( made ), out.message ) )
		return false;

	if ( !named ) {

		action_values setting;

		setting.names.push ( stock::text ( "field" ) );
		setting.values.push ( stock::text ( "mixer" ) );
		setting.names.push ( stock::text ( "value" ) );
		setting.values.push ( file );

		if ( !configuring_project ( at, setting, out ) )
			return false;

	}

	out.message = stock::writer ( ).add ( there ? "the project uses the mixer " : "made the mixer " ).add ( file ).take ( );
	out.value = file;

	return true;

}

bool workshop::mixing_limits ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	edit.made.voices = static_cast < int32_t > ( rigging_number ( given, "voices", edit.made.voices ) );
	edit.made.mixed_voices = static_cast < int32_t > ( rigging_number ( given, "mixed", stock::min ( edit.made.mixed_voices, edit.made.voices ) ) );
	edit.made.ceiling = static_cast < float > ( rigging_number ( given, "ceiling", edit.made.ceiling ) );
	edit.made.release = static_cast < float > ( rigging_number ( given, "release", edit.made.release ) );

	if ( machining_given ( given, "speakers" ) )
		edit.made.speakers = stock::text ( given.get ( "speakers" ) );

	if ( edit.made.speakers == SPEAKERS_DEVICE )
		edit.made.speakers = stock::text ( );

	if ( machining_given ( given, "follow" ) )
		edit.made.stays = !stock::equal ( given.get ( "follow" ), "true" );

	out.message = stock::text ( "changed the mixer's limits" );

	return mixing_store ( at, edit, "Change mixer limits", out );

}

bool workshop::mixing_bus_add ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	sound::desk_bus made;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	made.name = stock::text ( given.get ( "name" ) );
	made.parent = stock::text ( given.get ( "parent" ) );

	if ( !mixing_named ( made.name, "a bus", out.message ) )
		return false;

	out.value = made.name;
	out.message = stock::writer ( ).add ( "added the bus " ).add ( made.name ).take ( );
	edit.made.buses.push ( stock::move ( made ) );

	return mixing_store ( at, edit, "Add bus", out );

}

bool workshop::mixing_bus_set ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );

	if ( bus < 0 )
		return false;

	sound::desk_bus& each = edit.made.buses [ bus ];

	if ( machining_given ( given, "mute" ) )
		each.mute = stock::equal ( given.get ( "mute" ), "true" );

	if ( machining_given ( given, "solo" ) )
		each.solo = stock::equal ( given.get ( "solo" ), "true" );

	if ( machining_given ( given, "heard" ) )
		each.heard = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "heard", 0.0 ), 0.0, static_cast < double > ( DESK_HEARD_MOST ) ) );

	if ( machining_given ( given, "gain" ) ) {

		float decibels = static_cast < float > ( rigging_number ( given, "gain", 0.0 ) );

		if ( machining_given ( given, "mood" ) ) {

			int32_t mood = mixing_mood ( edit, given.get ( "mood" ), out.message );

			if ( mood < 0 )
				return false;

			sound::altering_mood_gain ( edit.made.moods [ mood ], each.name ).decibels = decibels;

		} else {

			each.decibels = decibels;

		}

	}

	stock::text name = each.name;

	if ( bus == 0 && ( machining_given ( given, "name" ) || machining_given ( given, "parent" ) || each.solo ) ) {

		out.message = stock::text ( "the master bus keeps its name, plays into the speakers and cannot be soloed" );

		return false;

	}

	if ( machining_given ( given, "name" ) ) {

		name = stock::text ( given.get ( "name" ) );

		if ( !mixing_named ( name, "a bus", out.message ) )
			return false;

		if ( sound::desk_find ( edit.made, name.get ( ) ) >= 0 && !( name == each.name ) ) {

			out.message = stock::writer ( ).add ( "a bus named " ).add ( name ).add ( " is already on the mixer" ).take ( );

			return false;

		}

		sound::altering_bus_name ( edit.made, bus, name );

	}

	if ( machining_given ( given, "parent" ) && !sound::altering_bus_parent ( edit.made, bus, stock::text ( given.get ( "parent" ) ), out.message ) )
		return false;

	out.value = name;
	out.message = stock::writer ( ).add ( "changed the bus " ).add ( name ).take ( );

	if ( !mixing_store ( at, edit, "Change bus", out ) )
		return false;

	if ( at.mixing && at.mixing->bus == given.get ( "bus" ) )
		at.mixing->bus = name;

	return true;

}

bool workshop::mixing_bus_remove ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );

	if ( bus < 0 )
		return false;

	if ( bus == 0 ) {

		out.message = stock::text ( "every mixer keeps its master bus" );

		return false;

	}

	out.message = stock::writer ( ).add ( "removed the bus " ).add ( edit.made.buses [ bus ].name ).take ( );
	sound::altering_bus_remove ( edit.made, bus );

	return mixing_store ( at, edit, "Remove bus", out );

}

bool workshop::mixing_send_set ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );

	if ( bus < 0 )
		return false;

	stock::list < sound::desk_send >& sends = edit.made.buses [ bus ].sends;
	sound::desk_send made;
	bool known = false;

	made.to = stock::text ( given.get ( "to" ) );
	made.decibels = static_cast < float > ( rigging_number ( given, "level", 0.0 ) );

	for ( sound::desk_send& one : sends ) {

		if ( !( one.to == made.to ) )
			continue;

		one.decibels = made.decibels;
		known = true;

	}

	out.message = stock::writer ( ).add ( edit.made.buses [ bus ].name ).add ( " sends to " ).add ( made.to ).take ( );

	if ( !known )
		sends.push ( stock::move ( made ) );

	return mixing_store ( at, edit, known ? "Change send" : "Add send", out );

}

bool workshop::mixing_send_remove ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	const char* to = given.get ( "to" );

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );

	if ( bus < 0 )
		return false;

	sound::desk_bus& each = edit.made.buses [ bus ];

	for ( int32_t s = 0; s < each.sends.count ( ); s++ ) {

		if ( !( each.sends [ s ].to == to ) )
			continue;

		each.sends.remove ( s );
		out.message = stock::writer ( ).add ( each.name ).add ( " no longer sends to " ).add ( to ).take ( );

		return mixing_store ( at, edit, "Remove send", out );

	}

	out.message = stock::writer ( ).add ( each.name ).add ( " has no send to " ).add ( to ).take ( );

	return false;

}

bool workshop::mixing_effect_add ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	sound::desk_effect made;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );

	if ( bus < 0 )
		return false;

	sound::desk_bus& each = edit.made.buses [ bus ];

	made.kind = sound::catalog_named ( given.get ( "kind" ) );
	sound::catalog_usual ( made.kind, made.values );
	made.name = stock::text ( given.get ( machining_given ( given, "name" ) ? "name" : "kind" ) );

	if ( !mixing_named ( made.name, "an effect", out.message ) )
		return false;

	for ( int32_t number = 2; !machining_given ( given, "name" ) && sound::desk_find_effect ( each, made.name.get ( ) ) >= 0; number++ )
		made.name = stock::writer ( ).add ( given.get ( "kind" ) ).letter ( '_' ).number ( number ).take ( );

	out.value = made.name;
	out.message = stock::writer ( ).add ( "added " ).add ( made.name ).add ( " to " ).add ( each.name ).take ( );
	each.effects.push ( stock::move ( made ) );

	if ( !mixing_store ( at, edit, "Add effect", out ) )
		return false;

	if ( at.mixing ) {

		at.mixing->bus = each.name;
		at.mixing->effect = out.value;

	}

	return true;

}

bool workshop::mixing_effect_set ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );
	int32_t place = bus < 0 ? -1 : mixing_effect ( edit, bus, given.get ( "effect" ), out.message );

	if ( place < 0 )
		return false;

	sound::desk_effect& effect = edit.made.buses [ bus ].effects [ place ];
	sound::desk_mood_effect* laid = nullptr;

	if ( machining_given ( given, "mood" ) && ( machining_given ( given, "on" ) || machining_given ( given, "setting" ) ) ) {

		int32_t mood = mixing_mood ( edit, given.get ( "mood" ), out.message );

		if ( mood < 0 )
			return false;

		laid = &sound::altering_mood_effect ( edit.made.moods [ mood ], edit.made.buses [ bus ].name, effect.name );

	}

	if ( machining_given ( given, "on" ) ) {

		( laid ? laid->off : effect.off ) = stock::equal ( given.get ( "on" ), "false" );

		if ( laid )
			laid->turns = true;

	}

	if ( machining_given ( given, "setting" ) ) {

		bool coded = sound::catalog_about ( effect.kind ).coded;
		stock::text setting ( given.get ( "setting" ) );
		int32_t which = !coded ? sound::catalog_parameter ( effect.kind, setting.get ( ) ) : sound::desk_name ( setting ) ? sound::desk_slot ( laid ? laid->slots : effect.slots, setting ) : -1;

		if ( which < 0 || !machining_given ( given, "value" ) ) {

			stock::writer said;

			if ( which < 0 )
				said.add ( "a " ).add ( sound::catalog_about ( effect.kind ).name ).add ( " has no setting named " ).add ( given.get ( "setting" ) );
			else
				said.add ( "mixer_effect_set needs the value of " ).add ( given.get ( "setting" ) );

			out.message = said.take ( );

			return false;

		}

		( laid ? laid->values : effect.values ) [ which ] = static_cast < float > ( rigging_number ( given, "value", 0.0 ) );

		if ( laid )
			laid->set [ which ] = true;

	}

	if ( machining_given ( given, "key" ) )
		effect.key = stock::text ( stock::equal ( given.get ( "key" ), "none" ) ? "" : given.get ( "key" ) );

	if ( machining_given ( given, "code" ) ) {

		stock::text code ( given.get ( "code" ) );

		if ( !sound::catalog_about ( effect.kind ).coded || !sound::desk_name ( code ) ) {

			out.message = stock::writer ( ).add ( "a " ).add ( sound::catalog_about ( effect.kind ).name ).add ( " does not run a sound block named " ).add ( code ).take ( );

			return false;

		}

		effect.code = code;

	}

	if ( machining_given ( given, "file" ) ) {

		if ( !sound::catalog_about ( effect.kind ).filed ) {

			out.message = stock::writer ( ).add ( "a " ).add ( sound::catalog_about ( effect.kind ).name ).add ( " takes no file" ).take ( );

			return false;

		}

		effect.file = stock::text ( given.get ( "file" ) );

	}

	stock::text name = effect.name;

	if ( machining_given ( given, "name" ) ) {

		name = stock::text ( given.get ( "name" ) );

		if ( !mixing_named ( name, "an effect", out.message ) )
			return false;

		sound::altering_effect_name ( edit.made, bus, place, name );

	}

	out.value = name;
	out.message = stock::writer ( ).add ( "changed " ).add ( name ).add ( " on " ).add ( edit.made.buses [ bus ].name ).take ( );

	if ( !mixing_store ( at, edit, "Change effect", out ) )
		return false;

	if ( at.mixing && at.mixing->bus == edit.made.buses [ bus ].name && at.mixing->effect == given.get ( "effect" ) )
		at.mixing->effect = name;

	return true;

}

bool workshop::mixing_effect_move ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );
	int32_t from = bus < 0 ? -1 : mixing_effect ( edit, bus, given.get ( "effect" ), out.message );

	if ( from < 0 )
		return false;

	stock::list < sound::desk_effect >& effects = edit.made.buses [ bus ].effects;
	sound::desk_effect moved = effects [ from ];
	int32_t to = stock::min ( static_cast < int32_t > ( rigging_number ( given, "place", 0.0 ) ), effects.count ( ) - 1 );

	effects.remove ( from );
	effects.insert ( to, moved );
	out.message = stock::writer ( ).add ( "moved " ).add ( moved.name ).add ( " to place " ).number ( to ).take ( );

	return mixing_store ( at, edit, "Move effect", out );

}

bool workshop::mixing_effect_remove ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t bus = mixing_bus ( edit, given.get ( "bus" ), out.message );
	int32_t effect = bus < 0 ? -1 : mixing_effect ( edit, bus, given.get ( "effect" ), out.message );

	if ( effect < 0 )
		return false;

	out.message = stock::writer ( ).add ( "removed " ).add ( given.get ( "effect" ) ).add ( " from " ).add ( edit.made.buses [ bus ].name ).take ( );
	sound::altering_effect_remove ( edit.made, bus, effect );

	return mixing_store ( at, edit, "Remove effect", out );

}

bool workshop::mixing_mood_add ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	sound::desk_mood made;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	made.name = stock::text ( given.get ( "name" ) );

	if ( !mixing_named ( made.name, "a mood", out.message ) )
		return false;

	made.seconds = static_cast < float > ( rigging_number ( given, "seconds", made.seconds ) );
	out.value = made.name;
	out.message = stock::writer ( ).add ( "added the mood " ).add ( made.name ).take ( );
	edit.made.moods.push ( stock::move ( made ) );

	if ( !mixing_store ( at, edit, "Add mood", out ) )
		return false;

	if ( at.mixing )
		at.mixing->mood = out.value;

	return true;

}

bool workshop::mixing_mood_set ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t mood = mixing_mood ( edit, given.get ( "name" ), out.message );

	if ( mood < 0 )
		return false;

	sound::desk_mood& each = edit.made.moods [ mood ];

	each.seconds = static_cast < float > ( rigging_number ( given, "seconds", each.seconds ) );

	if ( machining_given ( given, "rename" ) )
		each.name = stock::text ( given.get ( "rename" ) );

	if ( !mixing_named ( each.name, "a mood", out.message ) )
		return false;

	out.value = each.name;
	out.message = stock::writer ( ).add ( "changed the mood " ).add ( each.name ).take ( );

	if ( !mixing_store ( at, edit, "Change mood", out ) )
		return false;

	if ( at.mixing && at.mixing->mood == given.get ( "name" ) )
		at.mixing->mood = each.name;

	return true;

}

bool workshop::mixing_mood_clear ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	const char* bus = given.get ( "bus" );
	const char* effect = given.get ( "effect" );

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t mood = mixing_mood ( edit, given.get ( "name" ), out.message );

	if ( mood < 0 )
		return false;

	sound::desk_mood& each = edit.made.moods [ mood ];

	if ( machining_given ( given, "effect" ) ) {

		for ( int32_t e = each.effects.count ( ) - 1; e >= 0; e-- )
			if ( each.effects [ e ].bus == bus && each.effects [ e ].effect == effect )
				each.effects.remove ( e );

	} else {

		for ( int32_t g = each.gains.count ( ) - 1; g >= 0; g-- )
			if ( each.gains [ g ].bus == bus )
				each.gains.remove ( g );

	}

	out.message = stock::writer ( ).add ( each.name ).add ( " leaves " ).add ( bus ).add ( machining_given ( given, "effect" ) ? "'s effect" : "'s level" ).add ( " alone" ).take ( );

	return mixing_store ( at, edit, "Clear from mood", out );

}

bool workshop::mixing_mood_remove ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	int32_t mood = mixing_mood ( edit, given.get ( "name" ), out.message );

	if ( mood < 0 )
		return false;

	edit.made.moods.remove ( mood );
	out.message = stock::writer ( ).add ( "removed the mood " ).add ( given.get ( "name" ) ).take ( );

	return mixing_store ( at, edit, "Remove mood", out );

}

bool workshop::mixing_page_show ( action_context& at, const action_values& given, action_result& out ) {

	const char* names [ 3 ] = { "strips", "flow", "log" };

	for ( int32_t i = 0; at.mixing && at.layout && i < 3; i++ ) {

		if ( !stock::equal ( given.get ( "page" ), names [ i ] ) )
			continue;

		at.mixing->page = static_cast < mixing_page > ( i );
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::MIXER ) );
		out.message = stock::writer ( ).add ( "showing the mixer's " ).add ( names [ i ] ).take ( );

		return true;

	}

	out.message = stock::text ( at.mixing ? "the page is strips, flow or log" : "there is no Mixer view here" );

	return false;

}

bool workshop::mixing_log ( action_context& at, const action_values& given, action_result& out ) {

	const stock::list < play::log_entry >& entries = at.play->hearing.log.entries;
	const char* find = given.get ( "find" );
	stock::text most ( given.get ( "most" ) );
	stock::writer said;
	int32_t left = 50;
	int32_t first = entries.count ( );
	int32_t shown = 0;

	if ( !most.empty ( ) && ( !stock::scan_number ( most.get ( ), most.size ( ), left ).fine || left < 1 ) ) {

		out.message = stock::text ( "most is a whole number of lines" );

		return false;

	}

	while ( first > 0 && shown < left )
		shown += play::log_matches ( entries [ --first ], find ) ? 1 : 0;

	for ( int32_t i = first; i < entries.count ( ); i++ )
		if ( play::log_matches ( entries [ i ], find ) )
			said.add ( said.size ( ) > 0 ? "\n" : "" ).add ( play::log_line ( entries [ i ] ) );

	out.message = shown > 0 ? said.take ( ) : stock::text ( "nothing in the sound log matches" );
	out.value = out.message;

	return true;

}

bool workshop::mixing_mood_play ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "name" );

	play::hearing_mixer_check ( at.play->hearing );

	if ( !play::hearing_mood ( at.play->hearing, name, static_cast < float > ( rigging_number ( given, "seconds", -1.0 ) ) ) ) {

		out.message = at.play->hearing.problem;

		return false;

	}

	out.message = machining_given ( given, "name" ) ? stock::writer ( ).add ( "gliding into " ).add ( name ).take ( ) : stock::text ( "gliding back to the mixer as it is" );

	return true;

}

void workshop::mixing_look ( mixing_sheet& sheet, const project* game ) {

	stock::text path = game && !game->mixer.empty ( ) ? project_path ( *game, game->mixer ) : stock::text ( );
	os::file_facts facts;
	bool found = !path.empty ( ) && os::file_look ( path, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( path == sheet.path && stamp == sheet.stamp && size == sheet.size )
		return;

	stock::list < uint8_t > bytes;

	sheet.path = path;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.problem = stock::text ( );
	sheet.ready = found && os::file_load ( path, bytes ) == os::file_error::NONE && sound::desk_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet.file, sheet.problem );
	mixing_lay ( sheet );

}

void workshop::mixing_lay ( mixing_sheet& sheet ) {

	int32_t mood = sound::desk_find_mood ( sheet.file, sheet.mood.get ( ) );

	sheet.held = stock::text ( );
	sheet.laid = sheet.file;

	if ( mood >= 0 )
		sound::desk_lay ( sheet.laid, sheet.file.moods [ mood ] );
	else
		sheet.mood = stock::text ( );

}

void workshop::mixing_listen ( mixing_sheet& sheet, play::play_state& play ) {

	play::hearing_state& hearing = play.hearing;
	int64_t now = os::clock_now ( );
	float fallen = play.paused ? 0.0f : static_cast < float > ( static_cast < double > ( now - sheet.heard ) / 1.0e9 ) * MIXING_FALL;

	sheet.heard = now;

	if ( !play.playing )
		sheet.logged = -1;
	else if ( sheet.page == mixing_page::LOG && sheet.logged != hearing.log.written ) {

		sheet.log = hearing.log.entries;
		sheet.logged = hearing.log.written;

	}

	if ( !play.playing || !hearing.mixer.started ( ) ) {

		sheet.levels.clear ( );
		sheet.voices.clear ( );
		sheet.counts = sound::mixer_counts ( );

		return;

	}

	stock::list < mixing_level > levels;

	for ( const sound::rig_bus& each : hearing.rig.buses ) {

		const mixing_level* before = mixing_level_of ( sheet, each.name );
		mixing_level made;

		made.bus = each.name;
		made.peak = stock::max ( sound::gain_to_decibels ( hearing.mixer.take_peak ( each.id ) ), DESK_SILENT );
		made.shown = stock::max ( made.peak, before ? before->shown - fallen : DESK_SILENT );
		levels.push ( stock::move ( made ) );

	}

	sheet.levels = stock::move ( levels );
	sheet.counts = hearing.mixer.counts ( );
	mixing_measure ( sheet, hearing );

}

void workshop::mixing_measure ( mixing_sheet& sheet, play::hearing_state& hearing ) {

	play::overheard* whole = play::overhearing_open ( hearing.ears, hearing.mixer, DESK_MASTER, MIXER_MASTER );

	play::hearing_lines ( hearing, sheet.voices );

	if ( !whole )
		return;

	play::overhearing_take ( *whole );
	sheet.louds [ 0 ] = sound::loudness_over ( whole->meter, LOUDNESS_PARTS_NOW );
	sheet.louds [ 1 ] = sound::loudness_over ( whole->meter, LOUDNESS_PARTS );
	sheet.louds [ 2 ] = sound::loudness_whole ( whole->meter );

}

void workshop::mixing_preview ( const mixing_sheet& sheet, play::play_state& play ) {

	stock::text why;

	if ( play.playing && play.hearing.mixer.started ( ) )
		sound::rig_apply ( play.hearing.rig, play.hearing.mixer, sheet.laid, MIXING_GLIDE, why );

}

const workshop::mixing_level* workshop::mixing_level_of ( const mixing_sheet& sheet, const stock::text& bus ) {

	for ( const mixing_level& one : sheet.levels )
		if ( one.bus == bus )
			return &one;

	return nullptr;

}

void workshop::mixing_counts ( const mixing_sheet& sheet, tools::profile_capture& capture, tools::profile_counts& into ) {

	into.voices = sheet.counts.mixed;
	into.silent_voices = sheet.counts.silent_voices;

	for ( const mixing_level& one : sheet.levels ) {

		tools::profile_level made;

		made.name = tools::capture_name ( capture, one.bus.get ( ) );
		made.decibels = one.peak;
		into.levels.push ( made );

	}

}