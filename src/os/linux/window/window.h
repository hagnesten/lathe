#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/linux/kernel/kernel.h"

#if defined ( __linux__ )

namespace os {

	struct linux_clipboard {

		stock::spin lock;
		char* block = nullptr;
		int64_t size = 0;
		int64_t room = 0;
		bool held = false;

	};

	extern linux_clipboard linux_clipboard_now;

}

#endif