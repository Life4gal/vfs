// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#include <vfs/native_filesystem.hpp>

#include <algorithm>
#include <ranges>
#include <print>

#include VFS_LOG_OUTPUT_HEADER

namespace vfs
{
	auto NativeFilesystem::Entry::cleanup_expired_handlers() noexcept -> void
	{
		const auto r = std::ranges::remove_if(
			handlers,
			&file_view_type::expired
		);
		handlers.erase(r.begin(), handlers.end());
	}

	auto NativeFilesystem::Entry::cleanup(const file_handler_type& handler) noexcept -> void
	{
		// const auto it = std::ranges::find(handlers, handler.get(), &file_view_type::get);
		const auto it = std::ranges::find(handlers, handler, &file_view_type::lock);
		handlers.erase(it);
	}

	auto NativeFilesystem::build_entries(const path_type& root_path, const path_type& mount_path, entries_type& out_entries) noexcept -> void
	{
		std::error_code ec{};
		for (const auto& entry: std::filesystem::directory_iterator{root_path})
		{
			const auto& path = entry.path();

			if (const auto status = entry.status(ec);
				is_directory(status))
			{
				build_entries(path, mount_path, out_entries);
				continue;
			}

			FileInfo info{mount_path, root_path, path};
			auto virtual_path = info.virtual_path();

			out_entries.emplace(std::move(virtual_path), std::move(info));
		}
	}

	auto NativeFilesystem::close_entries(entries_type& entries, const file_handler_type& file_to_close) noexcept -> void
	{
		if (file_to_close)
		{
			const auto& virtual_path = file_to_close->info().virtual_path();

			if (const auto it = entries.find(virtual_path);
				it != entries.end())
			{
				file_to_close->close();
			}
		}

		std::ranges::for_each(
			entries | std::views::values,
			[&](auto& entry) noexcept -> void
			{
				entry.cleanup_expired_handlers();
				entry.cleanup(file_to_close);
			}
		);
	}

	auto NativeFilesystem::do_initialize() noexcept -> bool
	{
		if (do_initialized())
		{
			return true;
		}

		std::error_code ec{};

		const auto& root_path = do_root_path();
		const auto& mount_path = do_mount_path();

		if (not exists(root_path, ec))
		{
			std::println(
				VFS_LOG_OUTPUT,
				"[NativeFilesystem] Root path does not exist | {}\n"
				"\tNative: {}\n"
				"\tMount: {}",
				ec ? ec.message() : "",
				root_path.string(),
				mount_path.string()
			);
			return false;
		}

		if (not is_directory(root_path, ec))
		{
			std::println(
				VFS_LOG_OUTPUT,
				"[NativeFilesystem] Root path is not a directory | {}\n"
				"\tNative: {}\n"
				"\tMount: {}",
				ec ? ec.message() : "",
				root_path.string(),
				mount_path.string()
			);
			return false;
		}

		build_entries(root_path, mount_path, entries_);

		initialized_ = true;
		return true;
	}

	auto NativeFilesystem::do_shutdown() noexcept -> void
	{
		root_path_.clear();
		mount_path_.clear();
		entries_.clear();

		initialized_ = false;
	}

	auto NativeFilesystem::do_file_infos() const noexcept -> file_infos_type
	{
		return entries_ | std::views::values | std::views::transform(&Entry::info) | std::ranges::to<file_infos_type>();
	}

	auto NativeFilesystem::do_readonly() const noexcept -> bool
	{
		if (not do_initialized())
		{
			return true;
		}

		const auto& root_path = do_root_path();
		const auto status = std::filesystem::status(root_path);
		const auto perms = status.permissions();

		return
				(perms & std::filesystem::perms::owner_write) == std::filesystem::perms::none or
				(perms & std::filesystem::perms::group_write) == std::filesystem::perms::none or
				(perms & std::filesystem::perms::others_write) == std::filesystem::perms::none;
	}

	auto NativeFilesystem::do_file_exists(const path_type& mount_filepath) const noexcept -> bool
	{
		const auto it = entries_.find(mount_filepath);
		if (it == entries_.end())
		{
			return false;
		}

		const auto& info = it->second.info;
		const auto& virtual_path = info.virtual_path();
		const auto& native_path = info.native_path();

		std::error_code ec{};
		const auto r = exists(native_path, ec);

		if (ec)
		{
			std::println(
				VFS_LOG_OUTPUT,
				"[NativeFilesystem] Failed to check if file exists | {}\n"
				"\tNative: {}\n"
				"\tMount: {}",
				ec ? ec.message() : "",
				native_path.string(),
				virtual_path.string()
			);
		}

		return r;
	}

	auto NativeFilesystem::do_open_file(const path_type& mount_filepath, const OpenFileMode mode) noexcept -> file_handler_type
	{
		const auto writable_required = File::has_flag(mode, OpenFileMode::WRITE);
		if (do_readonly() and writable_required)
		{
			return nullptr;
		}

		entries_type::iterator entry_it;

		if (const auto it = entries_.find(mount_filepath);
			it == entries_.end())
		{
			if (writable_required)
			{
				// Create new file entry if not exists in writable mode
				FileInfo info{do_mount_path(), do_root_path(), mount_filepath};
				auto virtual_path = info.virtual_path();
				entry_it = entries_.emplace(std::move(virtual_path), std::move(info)).first;
			}
			else
			{
				return nullptr;
			}
		}
		else
		{
			entry_it = it;
		}

		auto& [info, handlers] = entry_it->second;

		auto handler = std::make_shared<NativeFile>(info);
		if (not handler->open(mode))
		{
			return nullptr;
		}

		handlers.emplace_back(handler);

		return handler;
	}

	auto NativeFilesystem::do_close_file(const file_handler_type& file) noexcept -> void
	{
		close_entries(entries_, file);
	}

	auto NativeFilesystem::do_remove_file(const path_type& mount_filepath) noexcept -> bool
	{
		if (do_readonly())
		{
			return false;
		}

		const auto it = entries_.find(mount_filepath);
		if (it == entries_.end())
		{
			return false;
		}

		close_entries(entries_, nullptr);

		entries_.erase(it);

		const auto& info = it->second.info;
		const auto& virtual_path = info.virtual_path();
		const auto& native_path = info.native_path();

		std::error_code ec{};
		const auto r = remove(native_path, ec);

		if (ec)
		{
			std::println(
				VFS_LOG_OUTPUT,
				"[NativeFilesystem] Failed to remove file | {}\n"
				"\tNative: {}\n"
				"\tMount: {}",
				ec ? ec.message() : "",
				native_path.string(),
				virtual_path.string()
			);
		}

		return r;
	}

	auto NativeFilesystem::do_copy_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath, bool overwrite) noexcept -> bool
	{
		if (do_readonly())
		{
			return false;
		}

		const auto& root_path = do_root_path();
		const auto& mount_path = do_mount_path();

		// Check is from/to starts with mount path
		if (not from_mount_filepath.native().starts_with(mount_path.native()) or not to_mount_filepath.native().starts_with(mount_path.native()))
		{
			return false;
		}

		// Check if from file exists
		const auto from_it = entries_.find(from_mount_filepath);
		if (from_it == entries_.end())
		{
			return false;
		}

		// Check if to file exists, if exists and not overwrite, return false
		if (const auto to_it = entries_.find(to_mount_filepath);
			to_it != entries_.end() and not overwrite)
		{
			return false;
		}

		const auto& from_info = from_it->second.info;
		FileInfo to_info{mount_path, root_path, to_mount_filepath};

		const auto& from_virtual_path = from_info.virtual_path();
		const auto& from_native_path = from_info.native_path();
		const auto& to_virtual_path = to_info.virtual_path();
		const auto& to_native_path = to_info.native_path();

		// Perform copy file on filesystem
		std::error_code ec{};
		const auto option = overwrite ? std::filesystem::copy_options::overwrite_existing : std::filesystem::copy_options::skip_existing;

		if (const auto r = std::filesystem::copy_file(from_native_path, to_native_path, option, ec);
			not r or ec)
		{
			std::println(
				VFS_LOG_OUTPUT,
				"[NativeFilesystem] Failed to copy file | {}\n"
				"From:\n\tNative: {}\n\tMount: {}\n"
				"To:\n\tNative: {}\n\tMount: {}",
				ec ? ec.message() : "",
				from_native_path.string(),
				from_virtual_path.string(),
				to_native_path.string(),
				to_virtual_path.string()
			);
			return false;
		}

		// Remove existing to file entry if exists
		if (const auto to_it = entries_.find(to_virtual_path);
			to_it != entries_.end())
		{
			entries_.erase(to_it);
		}

		// Add new entry
		entries_.emplace(to_virtual_path, std::move(to_info));
		return true;
	}

	auto NativeFilesystem::do_rename_file(const path_type& from_mount_filepath, const path_type& to_mount_filepath) noexcept -> bool
	{
		if (do_readonly())
		{
			return false;
		}

		const auto& root_path = do_root_path();
		const auto& mount_path = do_mount_path();

		// Check is from/to starts with mount path
		if (not from_mount_filepath.native().starts_with(mount_path.native()) or not to_mount_filepath.native().starts_with(mount_path.native()))
		{
			return false;
		}

		// Check if from file exists
		const auto from_it = entries_.find(from_mount_filepath);
		if (from_it == entries_.end())
		{
			return false;
		}

		// Check if to file exists, if exists, return false
		if (const auto to_it = entries_.find(to_mount_filepath);
			to_it != entries_.end())
		{
			return false;
		}

		const auto& from_info = from_it->second.info;
		FileInfo to_info{mount_path, root_path, to_mount_filepath};

		const auto& from_virtual_path = from_info.virtual_path();
		const auto& from_native_path = from_info.native_path();
		const auto& to_virtual_path = to_info.virtual_path();
		const auto& to_native_path = to_info.native_path();

		// Perform rename file on filesystem
		std::error_code ec{};
		std::filesystem::rename(from_native_path, to_native_path, ec);

		if (ec)
		{
			std::println(
				VFS_LOG_OUTPUT,
				"[NativeFilesystem] Failed to rename file | {}\n"
				"From:\n\tNative: {}\n\tMount: {}\n"
				"To:\n\tNative: {}\n\tMount: {}",
				ec ? ec.message() : "",
				from_native_path.string(),
				from_virtual_path.string(),
				to_native_path.string(),
				to_virtual_path.string()
			);
			return false;
		}

		// Remove existing from file entry
		entries_.erase(from_it);

		// Remove existing to file entry if exists
		if (const auto to_it = entries_.find(to_virtual_path);
			to_it != entries_.end())
		{
			entries_.erase(to_it);
		}

		// Add new entry
		entries_.emplace(to_virtual_path, std::move(to_info));
		return true;
	}
}
