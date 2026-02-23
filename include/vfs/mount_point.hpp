// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <string>

namespace vfs
{
	class MountPoint final
	{
	public:
		using value_type = std::string;
		using view_type = std::string_view;

		[[nodiscard]] constexpr static auto root() noexcept -> MountPoint
		{
			return MountPoint{"/"};
		}

	private:
		value_type value_;

		[[nodiscard]] constexpr static auto normalize(view_type value) -> value_type
		{
			// remove leading and trailing whitespace
			{
				constexpr std::string_view whitespace{" \t\n\r"};

				{
					const auto first = value.find_first_not_of(whitespace);

					// return root if the string is all whitespace
					if (first == std::string_view::npos)
					{
						return "/";
					}
					value.remove_prefix(first);
				}
				{
					const auto last = value.find_last_not_of(whitespace);

					value.remove_suffix(value.size() - last - 1);
				}
			}

			const auto starts_with_slash = value.starts_with('/');
			const auto ends_with_slash = value.ends_with('/');

			value_type result{};
			result.reserve(
				value.size() +
				// add one if not starts with '/'
				(starts_with_slash ? 0 : 1) +
				// add one if not ends with '/'
				(ends_with_slash ? 0 : 1)
			);

			if (not starts_with_slash)
			{
				result += '/';
			}

			result += value;

			if (not ends_with_slash)
			{
				result += '/';
			}

			return result;
		}

	public:
		constexpr explicit MountPoint(const view_type value) noexcept
			: value_{normalize(value)} {}

		[[nodiscard]] constexpr explicit(false) operator view_type() const noexcept
		{
			return value_;
		}

		[[nodiscard]] constexpr auto size() const noexcept -> std::size_t
		{
			return value_.size();
		}

		[[nodiscard]] constexpr auto operator<=>(const MountPoint& other) const noexcept -> auto = default;
	};
}

template<>
struct std::hash<vfs::MountPoint>
{
	[[nodiscard]] static auto operator()(const vfs::MountPoint& mount_point) noexcept -> std::size_t
	{
		return std::hash<vfs::MountPoint::view_type>{}(mount_point);
	}
};
