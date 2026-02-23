// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <vfs/version.hpp>

#include <vfs/file.hpp>
#include VFS_FILE_MUTEX_HEADER

namespace vfs
{
	class NativeFile final : public File // NOLINT(clang-diagnostic-padded)
	{
	public:
		using handler_type = std::FILE*;

	private:
		FileInfo info_;
		handler_type handler_;
		OpenFileMode mode_;

		[[no_unique_address]] mutable VFS_FILE_MUTEX mutex_;

		[[nodiscard]] auto do_open(OpenFileMode mode) noexcept -> bool;

		auto do_close() noexcept -> void;

		[[nodiscard]] auto do_opened() const noexcept -> bool
		{
			return handler_ != nullptr;
		}

		[[nodiscard]] auto do_readonly() const noexcept -> bool
		{
			return not has_flag(mode_, OpenFileMode::WRITE);
		}

		[[nodiscard]] auto do_info() const noexcept -> const FileInfo&
		{
			return info_;
		}

		[[nodiscard]] auto do_size() const noexcept -> std::uintmax_t;

		[[nodiscard]] auto do_tell() const noexcept -> std::uintmax_t;

		auto do_seek(std::intmax_t offset, Seek origin) noexcept -> std::uintmax_t;

		auto do_read(out_buffer_type buffer) const noexcept -> buffer_size_type;

		auto do_write(in_buffer_type buffer) noexcept -> buffer_size_type;

	public:
		NativeFile(FileInfo info, const handler_type handler) noexcept
			: info_{std::move(info)},
			  handler_{handler},
			  mode_{OpenFileMode::READ} {}

		explicit NativeFile(FileInfo info) noexcept
			: NativeFile{std::move(info), nullptr} {}

		NativeFile(const NativeFile& other) noexcept = delete;
		auto operator=(const NativeFile& other) noexcept -> NativeFile& = delete;

		NativeFile(NativeFile&& other) noexcept = default;
		auto operator=(NativeFile&& other) noexcept -> NativeFile& = default;

		~NativeFile() noexcept override
		{
			close();
		}

		[[nodiscard]] auto open(const OpenFileMode mode) noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_open(mode);
		}

		auto close() noexcept -> void override
		{
			std::scoped_lock lock{mutex_};

			return do_close();
		}

		[[nodiscard]] auto opened() const noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_opened();
		}

		[[nodiscard]] auto readonly() const noexcept -> bool override
		{
			std::scoped_lock lock{mutex_};

			return do_readonly();
		}

		[[nodiscard]] auto info() const noexcept -> const FileInfo& override
		{
			std::scoped_lock lock{mutex_};

			return do_info();
		}

		[[nodiscard]] auto size() const noexcept -> std::uintmax_t override
		{
			std::scoped_lock lock{mutex_};

			return do_size();
		}

		[[nodiscard]] auto tell() const noexcept -> std::uintmax_t override
		{
			std::scoped_lock lock{mutex_};

			return do_tell();
		}

		auto seek(const std::intmax_t offset, const Seek origin) noexcept -> std::uintmax_t override
		{
			std::scoped_lock lock{mutex_};

			return do_seek(offset, origin);
		}

		auto read(const out_buffer_type buffer) noexcept -> buffer_size_type override
		{
			std::scoped_lock lock{mutex_};

			return do_read(buffer);
		}

		auto write(const in_buffer_type buffer) noexcept -> buffer_size_type override
		{
			std::scoped_lock lock{mutex_};

			return do_write(buffer);
		}
	};
}
