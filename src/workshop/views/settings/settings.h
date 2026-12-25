#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define SETTINGS_LABEL_WIDTH 320.0f
#define SETTINGS_LABEL_LEAST 150.0f
#define SETTINGS_LABEL_SHARE 0.4f
#define SETTINGS_CONTROL_WIDTH 320.0f
#define SETTINGS_CONTROL_LEAST 80.0f
#define SETTINGS_EVERY_WIDTH 80.0f
#define SETTINGS_LAYER_NUMBER 20.0f
#define SETTINGS_LAYER_NAME 200.0f
#define SETTINGS_LAYER_CELL 24.0f
#define SETTINGS_LAYER_INSET 5.0f
#define SETTINGS_EDITOR 0
#define SETTINGS_PROJECT 1
#define SETTINGS_PHYSICS 2
#define SETTINGS_CODE 3

namespace workshop {

	void views_settings ( shell& made );

	void views_settings_seek ( shell& made, int32_t list );

	float views_settings_label_width ( const shell& made );

	float views_settings_control_width ( const shell& made );

	int32_t views_settings_row ( shell& made, const char* key, const char* name, const char* note );

	void views_settings_head ( shell& made, const char* name );

	void views_settings_language ( shell& made, stock::text& wanted );

	void views_settings_editor ( shell& made, stock::text& wanted );

	void views_settings_intros ( shell& made, const project& game, stock::text& wanted );

	void views_settings_intro ( shell& made, const content::intro_film& film, int32_t place, stock::text& wanted );

	void views_settings_project ( shell& made, stock::text& wanted );

	void views_settings_checks ( shell& made, const project& game, stock::text& wanted );

	void views_settings_budgets ( shell& made, const project& game, stock::text& wanted );

	void views_settings_maker ( shell& made, int32_t which, stock::text& wanted );

	void views_settings_systems ( shell& made, const project& game, stock::text& wanted );

	void views_settings_physics ( shell& made, stock::text& wanted );

	void views_settings_word ( shell& made, stock::text& wanted );

	void views_settings_text ( shell& made, const char* key, const char* name, const char* note, const stock::text& value, const char* field, bool browse, stock::text& wanted );

}