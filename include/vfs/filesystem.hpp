// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <memory>
#include <vector>

#include <vfs/file.hpp>

namespace vfs
{
	class FileSystem
	{
	public:
		// FileInfo
		using file_infos_type = std::vector<FileInfo>;

		// File
		using file_handler_type = std::shared_ptr<File>;
		using file_view_type = std::weak_ptr<File>;

		constexpr FileSystem() noexcept = default;

		constexpr FileSystem(const FileSystem& other) noexcept = delete;
		constexpr auto operator=(const FileSystem& other) noexcept -> FileSystem& = delete;

		constexpr FileSystem(FileSystem&& other) noexcept = default;
		constexpr auto operator=(FileSystem&& other) noexcept -> FileSystem& = default;

		virtual ~FileSystem() noexcept = default;

		virtual auto initialize() noexcept -> bool = 0;

		virtual auto shutdown() noexcept -> void = 0;

		[[nodiscard]] virtual auto initialized() const noexcept -> bool = 0;

		[[nodiscard]] virtual auto root_path() const noexcept -> const path_type& = 0;

		[[nodiscard]] virtual auto mount_path() const noexcept -> const path_type& = 0;

		// Retrieve all files in filesystem
		[[nodiscard]] virtual auto file_infos() const noexcept -> file_infos_type = 0;

		// Check is readonly filesystem
		[[nodiscard]] virtual auto readonly() const noexcept -> bool = 0;

		// Check if file exists on filesystem
		[[nodiscard]] virtual auto file_exists(const path_type& mount_filepath) const noexcept -> bool = 0;

		// Open existing file for reading, if not exists return null
		[[nodiscard]] virtual auto open_file(const path_type& mount_filepath, OpenFileMode mode) noexcept -> file_handler_type = 0;

		// Close file
		virtual auto close_file(const file_handler_type& file) noexcept -> void = 0;

		// Create file on writeable filesystem
		[[nodiscard]] virtual auto create_file(const path_type& mount_filepath) noexcept -> file_handler_type = 0;

		// Remove existing file on writable filesystem
		[[nodiscard]] virtual auto remove_file(const path_type& mount_filepath) noexcept -> bool = 0;

		// Copy existing file on writable filesystem
		[[nodiscard]] virtual auto copy_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool = 0;

		// Copy existing file on writable filesystem, if to_virtual_path exists, overwrite it
		[[nodiscard]] virtual auto copy_or_overwrite_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool = 0;

		// Rename existing file on writable filesystem (move file)
		[[nodiscard]] virtual auto rename_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool = 0;
	};
}
