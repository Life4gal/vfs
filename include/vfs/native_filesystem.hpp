// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <unordered_map>

#include <vfs/mount_point.hpp>
#include <vfs/native_file.hpp>
#include <vfs/filesystem.hpp>

#include VFS_FILESYSTEM_MUTEX_HEADER

namespace vfs
{
	class NativeFilesystem final : public FileSystem
	{
	public:
		//

	private:
		class Entry
		{
		public:
			using file_view_type = std::weak_ptr<NativeFile>;
			using handlers_type = std::vector<file_view_type>;

			FileInfo info;
			handlers_type handlers;

			auto cleanup_expired_handlers() noexcept -> void;

			auto cleanup(const file_handler_type& handler) noexcept -> void;
		};

		using entries_type = std::unordered_map<path_type, Entry>;

		// MountPoint --> mount path
		path_type mount_path_;
		// root path on native filesystem
		path_type root_path_;

		entries_type entries_;

		bool initialized_;

		mutable VFS_FILESYSTEM_MUTEX mutex_;

		static auto build_entries(const path_type& root_path, const path_type& mount_path, entries_type& out_entries) noexcept -> void;

		static auto close_entries(entries_type& entries, const file_handler_type& file_to_close) noexcept -> void;

		[[nodiscard]] auto do_initialize() noexcept -> bool;

		auto do_shutdown() noexcept -> void;

		[[nodiscard]] auto do_initialized() const noexcept -> bool
		{
			return initialized_;
		}

		[[nodiscard]] auto do_root_path() const noexcept -> const path_type&
		{
			return root_path_;
		}

		[[nodiscard]] auto do_mount_path() const noexcept -> const path_type&
		{
			return mount_path_;
		}

		[[nodiscard]] auto do_file_infos() const noexcept -> file_infos_type;

		[[nodiscard]] auto do_readonly() const noexcept -> bool;

		[[nodiscard]] auto do_file_exists(const path_type& mount_filepath) const noexcept -> bool;

		[[nodiscard]] auto do_open_file(const path_type& mount_filepath, OpenFileMode mode) noexcept -> file_handler_type;

		auto do_close_file(const file_handler_type& file) noexcept -> void;

		[[nodiscard]] auto do_remove_file(const path_type& mount_filepath) noexcept -> bool;

		[[nodiscard]] auto do_copy_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath, bool overwrite) noexcept -> bool;

		[[nodiscard]] auto do_rename_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool;

	public:
		NativeFilesystem(const MountPoint& mount_point, const path_type& root_path) noexcept
			: mount_path_{mount_point.operator MountPoint::view_type()},
			  root_path_{root_path},
			  initialized_{false} {}

		NativeFilesystem(const NativeFilesystem& other) noexcept = delete;
		auto operator=(const NativeFilesystem& other) noexcept -> NativeFilesystem& = delete;

		NativeFilesystem(NativeFilesystem&& other) noexcept = default;
		auto operator=(NativeFilesystem&& other) noexcept -> NativeFilesystem& = default;

		~NativeFilesystem() noexcept override
		{
			shutdown();
		}

		auto initialize() noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_initialize();
		}

		auto shutdown() noexcept -> void override
		{
			std::scoped_lock lock{mutex_};

			return do_shutdown();
		}

		[[nodiscard]] auto initialized() const noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_initialized();
		}

		[[nodiscard]] auto root_path() const noexcept -> const path_type& override
		{
			std::scoped_lock lock{mutex_};

			return do_root_path();
		}

		[[nodiscard]] auto mount_path() const noexcept -> const path_type& override
		{
			std::scoped_lock lock{mutex_};

			return do_mount_path();
		}

		[[nodiscard]] auto file_infos() const noexcept -> file_infos_type override
		{
			std::scoped_lock lock{mutex_};

			return do_file_infos();
		}

		[[nodiscard]] auto readonly() const noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_readonly();
		}

		[[nodiscard]] auto file_exists(const path_type& mount_filepath) const noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_file_exists(mount_filepath);
		}

		[[nodiscard]] auto open_file(const path_type& mount_filepath, const OpenFileMode mode) noexcept -> file_handler_type override
		{
			std::scoped_lock lock{mutex_};

			return do_open_file(mount_filepath, mode);
		}

		auto close_file(const file_handler_type& file) noexcept -> void override
		{
			std::scoped_lock lock{mutex_};

			return do_close_file(file);
		}

		[[nodiscard]] auto create_file(const path_type& mount_filepath) noexcept -> file_handler_type override
		{
			std::scoped_lock lock{mutex_};

			constexpr auto mode = static_cast<OpenFileMode>(
				std::to_underlying(OpenFileMode::READ_WRITE) |
				std::to_underlying(OpenFileMode::TRUNCATE)
			);

			return do_open_file(mount_filepath, mode);
		}

		[[nodiscard]] auto remove_file(const path_type& mount_filepath) noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_remove_file(mount_filepath);
		}

		[[nodiscard]] auto copy_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_copy_file(from_mount_filepath, to_mount_filepath, false);
		}

		[[nodiscard]] auto copy_or_overwrite_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_copy_file(from_mount_filepath, to_mount_filepath, true);
		}

		[[nodiscard]] auto rename_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_rename_file(from_mount_filepath, to_mount_filepath);
		}
	};
}
