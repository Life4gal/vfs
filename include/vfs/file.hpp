// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <span>

#include <vfs/file_info.hpp>

namespace vfs
{
	// Open file mode
	enum class OpenFileMode : std::uint8_t
	{
		READ = 0b0000'0001,
		WRITE = 0b0000'0010,
		READ_WRITE = READ | WRITE,
		APPEND = 0b0000'0100,
		TRUNCATE = 0b0000'1000,
	};

	class File
	{
	public:
		// Seek modes
		enum class Seek : std::uint8_t
		{
			BEGIN,
			END,
			SET,
		};

		using in_buffer_type = std::span<const std::byte>;
		using out_buffer_type = std::span<std::byte>;
		using buffer_size_type = out_buffer_type::size_type;

		constexpr File() noexcept = default;

		constexpr File(const File& other) noexcept = delete;
		constexpr auto operator=(const File& other) noexcept -> File& = delete;

		constexpr File(File&& other) noexcept = default;
		constexpr auto operator=(File&& other) noexcept -> File& = default;

		virtual ~File() noexcept = default;

		[[nodiscard]] constexpr static auto has_flag(const OpenFileMode mode, const OpenFileMode flag) noexcept -> bool
		{
			return std::to_underlying(mode) & std::to_underlying(flag);
		}

		// Validate if mode is correct
		[[nodiscard]] constexpr static auto valid_mode(const OpenFileMode mode) noexcept -> bool
		{
			if (not has_flag(mode, OpenFileMode::READ) and not has_flag(mode, OpenFileMode::WRITE))
			{
				return false;
			}

			if (has_flag(mode, OpenFileMode::APPEND) and not has_flag(mode, OpenFileMode::WRITE))
			{
				return false;
			}

			if (has_flag(mode, OpenFileMode::TRUNCATE) and not has_flag(mode, OpenFileMode::WRITE))
			{
				return false;
			}

			return true;
		}

		// Open file for reading/writing
		[[nodiscard]] virtual auto open(OpenFileMode mode) noexcept -> bool = 0;

		// Close file
		virtual auto close() noexcept -> void = 0;

		// Check is file ready for reading/writing
		[[nodiscard]] virtual auto opened() const noexcept -> bool = 0;

		// Check is readonly file (not writable)
		[[nodiscard]] virtual auto readonly() const noexcept -> bool = 0;

		// Get file information
		[[nodiscard]] virtual auto info() const noexcept -> const FileInfo& = 0;

		// Get file size
		[[nodiscard]] virtual auto size() const noexcept -> std::uintmax_t = 0;

		// Returns offset in file
		[[nodiscard]] virtual auto tell() const noexcept -> std::uintmax_t = 0;

		// Seek on a file
		virtual auto seek(std::intmax_t offset, Seek origin) noexcept -> std::uintmax_t = 0;

		// Read data from file to buffer
		virtual auto read(out_buffer_type buffer) noexcept -> buffer_size_type = 0;

		// Write buffer data to file
		virtual auto write(in_buffer_type buffer) noexcept -> buffer_size_type = 0;
	};
}
