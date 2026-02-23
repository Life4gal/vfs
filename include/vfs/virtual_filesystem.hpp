// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <optional>
#include <unordered_map>

#include <vfs/version.hpp>

#include <vfs/filesystem.hpp>
#include <vfs/mount_point.hpp>

#include VFS_VFS_MUTEX_HEADER

namespace vfs
{
	class VirtualFilesystem final
	{
	public:
		using systems_type = std::vector<std::shared_ptr<FileSystem>>;
		using systems_map_type = std::unordered_map<MountPoint, systems_type>;

		using mount_points_type = std::vector<MountPoint>;

	private:
		systems_map_type map_;
		mount_points_type sorted_mount_points_;

		mutable VFS_VFS_MUTEX mutex_;

		auto shutdown() noexcept -> void;

		auto do_register_system(const MountPoint& mount_point, std::shared_ptr<FileSystem> system) noexcept -> void;

		auto do_unregister_system(const MountPoint& mount_point, const std::shared_ptr<FileSystem>& system) noexcept -> void;

		[[nodiscard]] auto do_has_system(const MountPoint& mount_point, const std::shared_ptr<FileSystem>& system) const noexcept -> bool;

		auto do_unmount(const MountPoint& mount_point) noexcept -> void;

		[[nodiscard]] auto do_has_mount(const MountPoint& mount_point) const noexcept -> bool;

		[[nodiscard]] auto do_mounted_systems(const MountPoint& mount_point) const noexcept -> std::optional<std::reference_wrapper<const systems_type>>;

		template<typename Callback>
		auto visit_mounted_systems(const path_type& mount_filepath, Callback callback) const noexcept -> auto //
			requires
			// implicit
			requires
			{
				{ callback(std::shared_ptr<FileSystem>{}) } -> std::convertible_to<bool>;
			} or
			// explicit
			requires
			{
				bool{callback(std::shared_ptr<FileSystem>{})};
			}
		{
			using result_type = std::invoke_result_t<Callback, std::shared_ptr<FileSystem>>;

			const auto path = mount_filepath.string();

			for (const auto& mount_point: sorted_mount_points_)
			{
				if (not path.starts_with(mount_point))
				{
					continue;
				}

				const auto systems_opt = do_mounted_systems(mount_point);
				if (not systems_opt)
				{
					continue;
				}

				const auto& systems = systems_opt->get();
				// reversed: the last registered system has the highest priority
				for (auto it = systems.rbegin(); it != systems.rend(); ++it)
				{
					const auto& system = *it;

					if (auto result = callback(system);
						result)
					{
						return result;
					}
				}
			}

			return result_type{};
		}

	public:
		VirtualFilesystem() noexcept = default;

		VirtualFilesystem(const VirtualFilesystem& other) noexcept = delete;
		auto operator=(const VirtualFilesystem& other) noexcept -> VirtualFilesystem& = delete;

		VirtualFilesystem(VirtualFilesystem&& other) noexcept = default;
		auto operator=(VirtualFilesystem&& other) noexcept -> VirtualFilesystem& = default;

		~VirtualFilesystem() noexcept
		{
			shutdown();
		}

		// ============================================================
		// SYSTEM
		// ============================================================

		template<std::derived_from<FileSystem> T>
		auto register_system(const MountPoint& mount_point, std::shared_ptr<T> system) noexcept -> void
		{
			std::scoped_lock lock{mutex_};

			VirtualFilesystem::do_register_system(mount_point, std::move(system));
		}

		template<std::derived_from<FileSystem> T, typename... Args>
			requires std::is_constructible_v<T, MountPoint, Args...>
		[[nodiscard]] auto create_system(const MountPoint& mount_point, Args&&... args) noexcept -> std::shared_ptr<T>
		{
			auto system = std::make_shared<T>(mount_point, std::forward<Args>(args)...);
			system->initialize();

			VirtualFilesystem::register_system(mount_point, system);
			return system;
		}

		template<std::derived_from<FileSystem> T, typename... Args>
			requires std::is_constructible_v<T, MountPoint, Args...>
		[[nodiscard]] auto create_system(const MountPoint::view_type mount_point, Args&&... args) noexcept -> std::shared_ptr<T>
		{
			return VirtualFilesystem::create_system<T>(MountPoint{mount_point}, std::forward<Args>(args)...);
		}

		auto unregister_system(const MountPoint& mount_point, const std::shared_ptr<FileSystem>& system) noexcept -> void
		{
			std::scoped_lock lock{mutex_};

			do_unregister_system(mount_point, system);
		}

		auto unregister_system(const MountPoint::view_type mount_point, const std::shared_ptr<FileSystem>& system) noexcept -> void
		{
			unregister_system(MountPoint{mount_point}, system);
		}

		[[nodiscard]] auto has_system(const MountPoint& mount_point, const std::shared_ptr<FileSystem>& system) const noexcept -> bool
		{
			std::scoped_lock lock{mutex_};

			return do_has_system(mount_point, system);
		}

		[[nodiscard]] auto has_system(const MountPoint::view_type mount_point, const std::shared_ptr<FileSystem>& system) const noexcept -> bool
		{
			return has_system(MountPoint{mount_point}, system);
		}

		// ============================================================
		// MOUNT POINT
		// ============================================================

		auto unmount(const MountPoint& mount_point) noexcept -> void
		{
			std::scoped_lock lock{mutex_};

			do_unmount(mount_point);
		}

		auto unmount(const MountPoint::view_type mount_point) noexcept -> void
		{
			unmount(MountPoint{mount_point});
		}

		[[nodiscard]] auto has_mount(const MountPoint& mount_point) const noexcept -> bool
		{
			std::scoped_lock lock{mutex_};

			return do_has_mount(mount_point);
		}

		[[nodiscard]] auto has_mount(const MountPoint::view_type mount_point) const noexcept -> bool
		{
			return has_mount(MountPoint{mount_point});
		}

		[[nodiscard]] auto mounted_systems(const MountPoint& mount_point) const noexcept -> std::optional<std::reference_wrapper<const systems_type>>
		{
			std::scoped_lock lock{mutex_};

			return do_mounted_systems(mount_point);
		}

		[[nodiscard]] auto mounted_systems(const MountPoint::view_type mount_point) const noexcept -> std::optional<std::reference_wrapper<const systems_type>>
		{
			return mounted_systems(MountPoint{mount_point});
		}

		// ============================================================
		// FILE
		// ============================================================

		[[nodiscard]] auto open_file(const path_type& mount_filepath, const OpenFileMode mode) const noexcept -> std::shared_ptr<File>
		{
			std::scoped_lock lock{mutex_};

			const auto callback = [&](const std::shared_ptr<FileSystem>& system) noexcept -> std::shared_ptr<File>
			{
				if (system->file_exists(mount_filepath))
				{
					if (auto file = system->open_file(mount_filepath, mode); file)
					{
						return file;
					}
				}

				return nullptr;
			};

			return visit_mounted_systems(mount_filepath, callback);
		}

		[[nodiscard]] auto is_file_exists(const path_type& mount_filepath) const noexcept -> bool
		{
			std::scoped_lock lock{mutex_};

			const auto callback = [&](const std::shared_ptr<FileSystem>& system) noexcept -> bool
			{
				return system->file_exists(mount_filepath);
			};

			return visit_mounted_systems(mount_filepath, callback);
		}
	};
}
