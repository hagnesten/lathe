#include "tests/property_tests/property_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/morphs_tests/morphs_tests.h"
#include "animation/channels/channels.h"
#include "animation/fields/fields.h"
#include "animation/posing/posing.h"
#include "workshop/naming/naming.h"
#include "fonts/builtin/pixel/pixel.h"
#include "world/lines/lines.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::property_start ( property_bench& made ) {

	journal_bench_start ( made.bench );
	workshop::actions_builtin ( made.registry );
	made.at.doc = &made.bench.doc;
	made.at.animation = &made.view;
	made.at.layout = &made.layout;
	made.door = workshop::journal_create ( made.bench.doc );
	made.lamp = workshop::journal_create ( made.bench.doc );
	workshop::journal_set ( made.bench.doc, made.door, "name.value", "\"Door\"" );
	workshop::journal_set ( made.bench.doc, made.lamp, "name.value", "\"Lamp\"" );
	property_run ( made, stock::writer ( ).add ( "entity_move id=@" ).natural ( made.lamp ).add ( " parent=@" ).natural ( made.door ).get ( ) );
	property_run ( made, property_line ( "component_add", made.door, "type=rotation" ).get ( ) );
	property_run ( made, property_line ( "component_add", made.lamp, "type=light_3d" ).get ( ) );
	property_run ( made, property_line ( "field_set", made.lamp, "field=light_3d.intensity values=2" ).get ( ) );
	made.clip = workshop::actions_id ( property_run ( made, property_line ( "animation_clip_create", made.door, "name=Open length=2" ).get ( ) ).get ( ) );

}

stock::text tests::property_run ( property_bench& made, const char* line ) {

	workshop::action_result done = workshop::actions_command ( made.registry, made.at, line );

	return done.fine ? ( done.value.empty ( ) ? stock::text ( "fine" ) : done.value ) : stock::text ( stock::writer ( ).add ( "refused: " ).add ( done.message ).get ( ) );

}

stock::text tests::property_line ( const char* action, uint64_t id, const char* rest ) {

	return stock::text ( stock::writer ( ).add ( action ).add ( " id=@" ).natural ( id ).letter ( ' ' ).add ( rest ).get ( ) );

}

float tests::property_value ( const property_bench& made, uint64_t id, const char* field ) {

	animation::field_place place;
	float value = -1000.0f;

	if ( animation::fields_find ( made.bench.game.types, field, place ) )
		animation::fields_get ( made.bench.game, world::scenes_find ( made.bench.game, id ), place, value );

	return value;

}

int32_t tests::property_track ( const property_bench& made, animation::clip_data& data, const char* field ) {

	stock::text why;

	if ( !animation::clips_read ( made.bench.game, world::scenes_find ( made.bench.game, made.clip ), data, why ) )
		return -1;

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ )
		if ( stock::equal ( animation::clips_channel_name ( data, data.tracks [ t ].channel ), field ) )
			return t;

	return -1;

}

void tests::property_names_reach_numbers_and_refuse_the_rest ( check& report ) {

	property_bench made;

	property_start ( made );

	world::world& game = made.bench.game;
	world::entity lamp = world::scenes_find ( game, made.lamp );
	const char* fine [ 6 ] = { "light_3d.intensity", "light_3d.color.y", "light_3d.shadows", "light_3d.kind", "position.value.z", "rotation.value.yaw" };
	const char* wrong [ 9 ] = { "", "light_3d", "light_3d.", "light_3d.glow", "light_3d.color", "light_3d.intensity.x", "nothing.value", "rotation.value.x", "name.value" };
	animation::field_place place;
	stock::list < stock::text > parts;
	bool found = true;
	bool refused = true;

	for ( const char* one : fine )
		found = found && animation::fields_find ( game.types, one, place );

	for ( const char* one : wrong )
		refused = refused && !animation::fields_find ( game.types, one, place );

	report.expect ( found, "numbers, parts of vectors, switches, choices and turns are found by name" );
	report.expect ( refused, "whole components, unknown names, texts and paths that go too far are refused" );
	animation::fields_find ( game.types, "light_3d.color.y", place );
	report.expect ( animation::fields_set ( game, lamp, place, 0.25f ) && property_value ( made, made.lamp, "light_3d.color.y" ) == 0.25f && property_value ( made, made.lamp, "light_3d.color.x" ) == 1.0f, "setting one part leaves the others" );
	report.expect ( !animation::fields_set ( game, world::scenes_find ( game, made.door ), place, 0.5f ), "an entity without the component is left alone" );
	animation::fields_list ( game.types, "light_3d.color", parts );
	report.expect ( parts.count ( ) == 4 && parts [ 3 ] == "light_3d.color.w", "a field with parts lists them" );
	report.expect ( property_run ( made, property_line ( "animation_key_set", made.clip, stock::writer ( ).add ( "target=@" ).natural ( made.lamp ).add ( " channel=light_3d.glow time=0 value=1" ).get ( ) ).get ( ) ).starts ( "refused" ), "and a key for a number no component has is refused" );

}

void tests::property_tracks_play_and_fade ( check& report ) {

	property_bench made;

	property_start ( made );

	stock::text target = stock::writer ( ).add ( "target=@" ).natural ( made.lamp ).take ( );

	property_run ( made, property_line ( "animation_key_set", made.clip, stock::writer ( ).add ( target ).add ( " channel=light_3d.intensity time=0 value=2" ).get ( ) ).get ( ) );
	property_run ( made, property_line ( "animation_key_set", made.clip, stock::writer ( ).add ( target ).add ( " channel=light_3d.intensity time=2 value=6" ).get ( ) ).get ( ) );
	property_run ( made, property_line ( "animation_key_set", made.clip, stock::writer ( ).add ( target ).add ( " channel=light_3d.shadows time=0 value=1" ).get ( ) ).get ( ) );
	property_run ( made, property_line ( "animation_key_set", made.clip, stock::writer ( ).add ( target ).add ( " channel=light_3d.shadows time=1 value=0" ).get ( ) ).get ( ) );

	world::world& game = made.bench.game;
	world::entity door = world::scenes_find ( game, made.door );
	animation::clip_data open;
	animation::clip_data dim;
	animation::clip_key key;
	stock::text why;

	animation::clips_read ( game, world::scenes_find ( game, made.clip ), open, why );
	animation::posing_apply ( game, door, open, 0.5f, nullptr, 0.0f, 0.0f );
	report.expect ( property_value ( made, made.lamp, "light_3d.intensity" ) == 3.0f && property_value ( made, made.lamp, "light_3d.shadows" ) == 1.0f, "a clip sets a light's brightness between its keys" );
	animation::posing_apply ( game, door, open, 1.0f, nullptr, 0.0f, 0.0f );
	report.expect ( property_value ( made, made.lamp, "light_3d.shadows" ) == 0.0f, "and a switch only at its keys" );

	dim.length = 1.0f;
	dim.names.push ( stock::text ( "light_3d.intensity" ) );
	dim.names.push ( stock::text ( "Lamp" ) );
	key.value = 0.0f;

	animation::clip_track track;

	track.target = 1;
	track.channel = CHANNELS_FIELD;
	track.keys.push ( key );
	dim.tracks.push ( track );
	animation::posing_apply ( game, door, open, 1.0f, &dim, 0.0f, 0.25f );
	report.expect ( stock::abs ( property_value ( made, made.lamp, "light_3d.intensity" ) - 3.0f ) < 1.0e-5f, "a fade blends the same number of two clips, though each lists its names in its own order" );

}

void tests::property_turns_pass_a_half_turn_and_a_quarter_pitch ( check& report ) {

	property_bench made;

	property_start ( made );
	property_run ( made, property_line ( "animation_edit", made.clip, "" ).get ( ) );
	property_run ( made, "animation_record" );

	const float angles [ 3 ] = { 0.0f, 2.6f, 3.6f };

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::quaternion turn = stock::from_euler ( angles [ i ], 0.0f, 0.0f );

		property_run ( made, stock::writer ( ).add ( "animation_time time=" ).real ( i * 0.5 ).get ( ) );
		property_run ( made, property_line ( "field_set", made.door, stock::writer ( ).add ( "field=rotation.value values=\"" ).real ( turn.x ).letter ( ' ' ).real ( turn.y ).letter ( ' ' ).real ( turn.z ).letter ( ' ' ).real ( turn.w ).letter ( '"' ).get ( ) ).get ( ) );

	}

	animation::clip_data data;
	int32_t yaw = property_track ( made, data, "rotation.value.yaw" );

	report.expect ( yaw >= 0 && data.tracks [ yaw ].keys.count ( ) >= 2 && stock::abs ( data.tracks [ yaw ].keys.back ( ).value - 3.6f ) < 1.0e-3f, "a door recorded past a half turn keeps turning the same way" );

	animation::clip_data roll;
	animation::clip_track track;
	animation::clip_key key;
	world::world& game = made.bench.game;
	world::entity door = world::scenes_find ( game, made.door );
	stock::quaternion seen;

	roll.length = 1.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		const char* names [ 3 ] = { "rotation.value.yaw", "rotation.value.pitch", "rotation.value.roll" };

		roll.names.push ( stock::text ( names [ i ] ) );
		track.target = CLIPS_SELF;
		track.channel = CHANNELS_FIELD + static_cast < uint32_t > ( i );
		track.keys.clear ( );
		key.value = i == 1 ? 2.0f : 0.3f;
		track.keys.push ( key );
		roll.tracks.push ( track );

	}

	animation::posing_apply ( game, door, roll, 0.0f, nullptr, 0.0f, 0.0f );
	stock::bytes_copy ( &seen, world::world_read ( game, door, game.types.rotation ), sizeof ( seen ) );
	report.expect ( stock::angle_between ( seen, stock::from_euler ( 0.3f, 2.0f, 0.3f ) ) < 1.0e-3f, "and a wheel pitched past a quarter turn stands where its three angles put it" );

}

void tests::property_edits_while_recording_write_only_keys ( check& report ) {

	property_bench made;

	property_start ( made );

	stock::text before = journal_text ( made.bench );

	property_run ( made, property_line ( "animation_edit", made.clip, "" ).get ( ) );
	property_run ( made, "animation_time time=1" );
	property_run ( made, "animation_record" );

	int32_t steps = made.bench.doc.at;
	animation::clip_data data;

	report.expect ( property_run ( made, property_line ( "field_set", made.lamp, "field=light_3d.intensity values=5" ).get ( ) ) == "fine", "a field is set while recording" );

	int32_t track = property_track ( made, data, "light_3d.intensity" );

	report.expect ( track >= 0 && data.tracks [ track ].keys.count ( ) == 1 && data.tracks [ track ].keys [ 0 ].time == 1.0f && data.tracks [ track ].keys [ 0 ].value == 5.0f && made.bench.doc.at == steps + 1, "it writes one key at the playhead, in one step" );
	report.expect ( property_value ( made, made.lamp, "light_3d.intensity" ) == 5.0f, "and the scene shows it" );
	report.expect ( property_run ( made, property_line ( "field_set", made.lamp, "field=light_3d.color values=\"1 0.5 0.92 1\"" ).get ( ) ) == "fine", "one part of a color is changed" );
	report.expect ( property_track ( made, data, "light_3d.color.y" ) >= 0 && property_track ( made, data, "light_3d.color.x" ) < 0 && property_track ( made, data, "light_3d.color.z" ) < 0, "and only that part gets a key" );

	while ( made.bench.doc.at > steps )
		property_run ( made, "edit_undo" );

	property_run ( made, "animation_record" );
	report.expect ( journal_text ( made.bench ) == before && property_value ( made, made.lamp, "light_3d.intensity" ) == 2.0f, "undone, the lamp has its own brightness and the file is as it was" );

}

void tests::property_preview_is_never_saved ( check& report ) {

	property_bench made;
	stock::text saved;

	property_start ( made );

	stock::text target = stock::writer ( ).add ( "target=@" ).natural ( made.lamp ).take ( );

	property_run ( made, property_line ( "animation_key_set", made.clip, stock::writer ( ).add ( target ).add ( " channel=light_3d.intensity time=0 value=9" ).get ( ) ).get ( ) );
	workshop::resting_settle ( made.at );
	saved = journal_text ( made.bench );
	workshop::resting_resume ( made.at );
	report.expect ( property_value ( made, made.lamp, "light_3d.intensity" ) == 9.0f, "the clip shown poses the lamp" );
	workshop::resting_settle ( made.at );
	report.expect ( journal_text ( made.bench ) == saved && property_value ( made, made.lamp, "light_3d.intensity" ) == 2.0f, "every action finds the scene with its own values" );
	workshop::resting_resume ( made.at );
	report.expect ( property_value ( made, made.lamp, "light_3d.intensity" ) == 9.0f, "and the clip poses it again after" );

	workshop::action_result set = workshop::actions_command ( made.registry, made.at, property_line ( "field_set", made.lamp, "field=light_3d.intensity values=4" ).get ( ) );

	report.expect ( set.fine && set.message.find ( "Record" ) >= 0 && property_value ( made, made.lamp, "light_3d.intensity" ) == 9.0f, "without recording, an edit says the clip plays this value" );
	workshop::resting_settle ( made.at );
	report.expect ( property_value ( made, made.lamp, "light_3d.intensity" ) == 4.0f, "and the lamp's own brightness is the new one" );
	workshop::resting_resume ( made.at );
	property_run ( made, "edit_undo" );
	workshop::resting_settle ( made.at );
	report.expect ( journal_text ( made.bench ) == saved, "undo brings back the scene as it was" );

}

void tests::property_key_button_keys_one_field ( check& report ) {

	property_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	property_start ( made );
	fonts::pixel_font_open ( bytes, font );
	made.at.animation = nullptr;
	made.at.layout = nullptr;
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.lamp;
	shell_frame_at ( shell, nullptr, false );
	report.expect ( shell_node ( shell, gui::node_kind::BUTTON, "Key" ) == nullptr, "with no clip shown the inspector has no key buttons" );
	workshop::shell_act ( shell, property_line ( "animation_edit", made.clip, "" ).get ( ) );
	shell.selected = made.lamp;
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* label = shell_node ( shell, gui::node_kind::TEXT, "Intensity" );
	const gui::node* button = nullptr;

	for ( const gui::node& one : shell.ui.nodes )
		if ( label && one.kind == gui::node_kind::BUTTON && one.words == "Key" && stock::abs ( one.y + one.height * 0.5f - label->y - label->height * 0.5f ) < 4.0f )
			button = &one;

	if ( !report.expect ( button != nullptr, "with a clip shown the light's intensity has one" ) )
		return;

	gui::node target = *button;

	shell_frame_at ( shell, &target, false );
	shell_frame_at ( shell, &target, true );
	shell_frame_at ( shell, &target, false );

	animation::clip_data data;
	int32_t track = property_track ( made, data, "light_3d.intensity" );

	report.expect ( track >= 0 && data.tracks.count ( ) == 1 && data.tracks [ track ].keys [ 0 ].value == 2.0f, "a click keys that field alone, at the value it has" );
	shell_frame_at ( shell, nullptr, false );
	report.expect ( shell_node ( shell, gui::node_kind::BUTTON, "Key again" ) != nullptr, "and the button shows there is a key at the playhead" );

}

void tests::property_morphs_are_keyed_by_name ( check& report ) {

	figures_bench made;
	workshop::animation_state view;
	workshop::dock_layout layout;

	if ( !morphs_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	made.at.animation = &view;
	made.at.layout = &layout;

	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );
	workshop::action_result clip = figures_act ( made, stock::writer ( ).add ( "animation_clip_create" ).add ( hero ).add ( " name=Swell length=1" ).get ( ) );

	report.expect ( clip.fine, clip.message.get ( ) );
	figures_act ( made, stock::writer ( ).add ( "animation_edit id=" ).add ( clip.value ).get ( ) );
	figures_act ( made, "animation_record" );
	figures_act ( made, stock::writer ( ).add ( "morph_set" ).add ( hero ).add ( " name=Bulge value=0" ).get ( ) );
	figures_act ( made, "animation_time time=1" );

	workshop::action_result set = figures_act ( made, stock::writer ( ).add ( "morph_set" ).add ( hero ).add ( " name=Bulge value=1" ).get ( ) );

	report.expect ( set.fine, set.message.get ( ) );
	figures_act ( made, "animation_time time=0.5" );
	report.expect ( stock::abs ( morphs_drawn_weight ( made, nullptr, 0.0f ) - 0.5f ) < 1.0e-5f, "a morph target recorded at two times is half way between them" );
	figures_bench_close ( made );

}

void tests::property_tests ( suite& into ) {

	into.add ( "property_names_reach_numbers_and_refuse_the_rest", property_names_reach_numbers_and_refuse_the_rest );
	into.add ( "property_tracks_play_and_fade", property_tracks_play_and_fade );
	into.add ( "property_turns_pass_a_half_turn_and_a_quarter_pitch", property_turns_pass_a_half_turn_and_a_quarter_pitch );
	into.add ( "property_edits_while_recording_write_only_keys", property_edits_while_recording_write_only_keys );
	into.add ( "property_preview_is_never_saved", property_preview_is_never_saved );
	into.add ( "property_key_button_keys_one_field", property_key_button_keys_one_field );
	into.add ( "property_morphs_are_keyed_by_name", property_morphs_are_keyed_by_name );

}