#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/cooking/serving/serving.h"
#include "content/links/links.h"
#include "graphics/canvas/canvas.h"
#include "os/files/watching/watching.h"
#include "ship/player/player.h"
#include "workshop/project/project.h"

namespace program {

	struct tailing_state {

		workshop::project from;
		stock::text source;
		stock::text folder;
		stock::text scene;
		content::serving_hold served;
		content::asset_links links;
		os::folder_watch watch;

		tailing_state ( ) = default;

		tailing_state ( const tailing_state& ) = delete;

		tailing_state& operator = ( const tailing_state& ) = delete;

		~tailing_state ( );

	};

	bool tailing_start ( tailing_state& state, const stock::text& project, const stock::text& game, stock::text& why );

	void tailing_dress ( tailing_state& state, ship::player_state& played );

	int32_t tailing_take ( tailing_state& state, const stock::list < os::watch_event >& changes, ship::player_state& played, graphics::canvas& paint, stock::text& said );

	int32_t tailing_frame ( tailing_state& state, ship::player_state& played, graphics::canvas& paint, stock::text& said );

	void tailing_models ( tailing_state& state, stock::list < stock::text >& names );

	void tailing_say ( const stock::text& words );

	bool tailing_rows ( const stock::text& folder, const stock::text& relative, ship::player_state& played );

	bool tailing_one ( const stock::text& folder, const stock::text& relative, ship::player_state& played, graphics::canvas& paint );

	void tailing_stop ( tailing_state& state );

}