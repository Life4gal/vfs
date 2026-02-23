// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <mutex>

namespace vfs
{
	class TrivialMutex final
	{
	public:
		constexpr static auto lock() noexcept -> void {}

		constexpr static auto try_lock() noexcept -> bool
		{
			return true;
		}

		constexpr static auto unlock() noexcept -> void {}
	};
}
