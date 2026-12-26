#pragma once

#include "workshop/shell/shell.h"

namespace workshop {

	void shell_bar ( shell& made );

	void shell_caption ( shell& made );

	void shell_tools_edit ( shell& made );

	void shell_tools_play ( shell& made );

	void shell_tools_game ( shell& made );

	bool shell_caption_button ( shell& made, const char* words, const char* action, gui::glyph shape, bool closing );

	bool shell_button ( shell& made, const char* words, const char* action );

	bool shell_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink );

	bool shell_icon_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink, bool ready = true );

	void shell_workspaces ( shell& made );

	void shell_players ( shell& made, const project& game );

}