#include "gui/game/subtitles/subtitles.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool gui::subtitles_wanted ( lathe::ui_captions kept, bool spoken ) {

	return kept == lathe::ui_captions::ALL || ( kept == lathe::ui_captions::SPEECH && spoken );

}

float gui::subtitles_seconds ( const stock::text& words ) {

	int32_t letters = 0;

	for ( int32_t i = 0; i < words.size ( ); i++ )
		if ( ( static_cast < uint8_t > ( words [ i ] ) & 0xC0 ) != 0x80 )
			letters++;

	return stock::clamp ( static_cast < float > ( letters ) / SUBTITLES_LETTERS, SUBTITLES_LEAST, SUBTITLES_LONGEST );

}

stock::text gui::subtitles_words ( stage& on, const stock::text& key, const stock::text& speaker, bool spoken ) {

	stock::writer words;
	stock::writer out;

	strings_say ( on.languages, key.get ( ), nullptr, 0, false, 0, words );

	if ( !speaker.empty ( ) ) {

		stock::writer name;

		strings_say ( on.languages, speaker.get ( ), nullptr, 0, false, 0, name );
		out.add ( name.get ( ) ).add ( ": " );

	}

	if ( spoken )
		return out.add ( words.get ( ) ).take ( );

	return out.letter ( '[' ).add ( words.get ( ) ).letter ( ']' ).take ( );

}

void gui::subtitles_add ( stage& on ) {

	context& ui = on.ui;
	const theme& look = on.scaled;
	int32_t first = stock::max ( on.captioned.count ( ) - SUBTITLES_SHOWN_MOST, 0 );

	if ( !on.building || on.captioned.empty ( ) )
		return;

	while ( ui.open.count ( ) > 1 && ui.open.back ( ) != on.safe_at )
		end ( ui );

	int32_t list = column ( ui, "captions", look.space_small );

	ui.nodes [ list ].align = node_align::CENTER;
	ui.nodes [ list ].anchored = true;
	ui.nodes [ list ].anchor_x = 0.5f;
	ui.nodes [ list ].anchor_y = 1.0f;
	ui.nodes [ list ].anchor_dy = -stage_length ( on, SUBTITLES_ABOVE );

	int32_t skin = skin_find ( on.styled.skins, "caption" );

	for ( int32_t i = first; i < on.captioned.count ( ); i++ ) {

		int32_t box = panel ( ui, "caption", tone::PANEL, 0.0f, look.space, i );

		stage_dress ( on, box, skin );

		int32_t said = label ( ui, "words", tone::TEXT );

		stage_dress ( on, said, skin );
		ui.nodes [ said ].skin = SKINS_NONE;
		ui.nodes [ said ].padding = 0.0f;
		ui.nodes [ said ].want_width = 0.0f;
		ui.nodes [ said ].want_height = 0.0f;

		float shrunk = look.text / stock::max ( ui.nodes [ said ].text_size, 1.0f );

		ui.nodes [ said ].words = label_lines ( ui, on.captioned [ i ], on.safe_box [ 2 ] * SUBTITLES_WIDE * shrunk );
		end ( ui );

	}

	end ( ui );

}