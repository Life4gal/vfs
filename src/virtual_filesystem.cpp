// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#include <vfs/vfs.hpp>

#include <algorithm>
#include <ranges>

namespace vfs
{
	auto VirtualFilesystem::shutdown() noexcept -> void
	{
		std::ranges::for_each(
			map_ | std::views::values,
			[](auto& systems) noexcept -> void
			{
				std::ranges::for_each(
					systems,
					[](const auto& system) noexcept -> void
					{
						if (system)
						{
							system->shutdown();
						}
					}
				);

				systems.clear();
			}
		);
	}

	auto VirtualFilesystem::do_register_system(const MountPoint& mount_point, std::shared_ptr<FileSystem> system) noexcept -> void
	{
		map_[mount_point].emplace_back(std::move(system));

		if (const auto it = std::ranges::find(sorted_mount_points_, mount_point);
			it == sorted_mount_points_.end())
		{
			sorted_mount_points_.push_back(mount_point);
			std::ranges::sort(
				sorted_mount_points_,
				[](const auto& a, const auto& b) noexcept -> bool
				{
					return a.size() > b.size();
				}
			);
		}
	}

	auto VirtualFilesystem::do_unregister_system(const MountPoint& mount_point, const std::shared_ptr<FileSystem>& system) noexcept -> void
	{
		if (const auto mount_it = map_.find(mount_point);
			mount_it != map_.end())
		{
			auto& systems = mount_it->second;

			const auto system_r = std::ranges::remove(systems, system);
			systems.erase(system_r.begin(), systems.end());

			if (systems.empty())
			{
				map_.erase(mount_it);

				const auto sorted_it = std::ranges::find(sorted_mount_points_, mount_point);
				sorted_mount_points_.erase(sorted_it);
			}
		}
	}

	auto VirtualFilesystem::do_has_system(const MountPoint& mount_point, const std::shared_ptr<FileSystem>& system) const noexcept -> bool
	{
		if (const auto mount_it = map_.find(mount_point);
			mount_it != map_.end())
		{
			const auto& systems = mount_it->second;

			const auto system_it = std::ranges::find(systems, system);
			return system_it != systems.end();
		}

		return false;
	}

	auto VirtualFilesystem::do_unmount(const MountPoint& mount_point) noexcept -> void
	{
		map_.erase(mount_point);

		const auto sorted_it = std::ranges::find(sorted_mount_points_, mount_point);
		sorted_mount_points_.erase(sorted_it);
	}

	auto VirtualFilesystem::do_has_mount(const MountPoint& mount_point) const noexcept -> bool
	{
		const auto mount_it = map_.find(mount_point);

		return mount_it != map_.end();
	}

	auto VirtualFilesystem::do_mounted_systems(const MountPoint& mount_point) const noexcept -> std::optional<std::reference_wrapper<const systems_type>>
	{
		if (const auto mount_it = map_.find(mount_point);
			mount_it != map_.end())
		{
			return std::cref(mount_it->second);
		}

		return std::nullopt;
	}
}
