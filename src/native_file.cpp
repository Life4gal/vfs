// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#include <vfs/native_file.hpp>

namespace vfs
{
	namespace
	{
		[[nodiscard]] constexpr auto map_seek(const File::Seek origin) noexcept -> int
		{
			switch (origin)
			{
				case File::Seek::BEGIN:
				{
					return SEEK_SET;
				}
				case File::Seek::END:
				{
					return SEEK_END;
				}
				case File::Seek::SET:
				{
					return SEEK_CUR;
				}
				default: // NOLINT(clang-diagnostic-covered-switch-default)
				{
					std::unreachable();
				}
			}
		}
	}

	auto NativeFile::do_open(const OpenFileMode mode) noexcept -> bool
	{
		if (not valid_mode(mode))
		{
			return false;
		}

		if (do_opened() and mode_ == mode)
		{
			do_seek(0, Seek::BEGIN);
			return true;
		}

		mode_ = mode;

		const auto mode_string = [&] noexcept -> std::string
		{
			const auto r = has_flag(mode, OpenFileMode::READ);
			const auto w = has_flag(mode, OpenFileMode::WRITE);
			const auto append = has_flag(mode, OpenFileMode::APPEND);
			const auto truncate = has_flag(mode, OpenFileMode::TRUNCATE);

			if (r and not w)
			{
				return "rb";
			}

			if (not r and w)
			{
				if (append)
				{
					return "ab";
				}

				if (truncate)
				{
					return "wb";
				}

				return "r+b";
			}

			if (r and w)
			{
				if (append)
				{
					return "a+b";
				}

				if (truncate)
				{
					return "w+b";
				}

				return "r+b";
			}

			return "rb";
		}();

		const auto native_path_string = info_.native_path().string();
		handler_ = std::fopen(native_path_string.c_str(), mode_string.c_str());

		return handler_ != nullptr;
	}

	auto NativeFile::do_close() noexcept -> void
	{
		if (do_opened())
		{
			[[maybe_unused]] const auto result = std::fclose(handler_);
			handler_ = nullptr;
			mode_ = OpenFileMode::READ;
		}
	}

	auto NativeFile::do_size() const noexcept -> std::uintmax_t
	{
		if (not do_opened())
		{
			return 0;
		}

		const auto& native_path = do_info().native_path();

		std::error_code ec{};
		const auto size = std::filesystem::file_size(native_path, ec);
		if (ec)
		{
			return 0;
		}

		return size;
	}

	auto NativeFile::do_tell() const noexcept -> std::uintmax_t
	{
		if (not do_opened())
		{
			return 0;
		}

		const auto pos = std::ftell(handler_);
		return pos != -1 ? static_cast<std::uintmax_t>(pos) : 0;
	}

	// ReSharper disable once CppMemberFunctionMayBeConst
	auto NativeFile::do_seek(const std::intmax_t offset, const Seek origin) noexcept -> std::uintmax_t
	{
		if (not do_opened())
		{
			return 0;
		}

		if (const auto whence = map_seek(origin);
			std::fseek(handler_, static_cast<long>(offset), whence) != 0)
		{
			return 0;
		}

		return do_tell();
	}

	auto NativeFile::do_read(out_buffer_type buffer) const noexcept -> buffer_size_type
	{
		if (buffer.empty())
		{
			return 0;
		}

		if (not do_opened())
		{
			return 0;
		}

		if (not has_flag(mode_, OpenFileMode::READ))
		{
			return 0;
		}

		if (const auto read = std::fread(buffer.data(), sizeof(out_buffer_type::value_type), buffer.size(), handler_);
			read > 0)
		{
			return read;
		}

		return 0;
	}

	// ReSharper disable once CppMemberFunctionMayBeConst
	auto NativeFile::do_write(const in_buffer_type buffer) noexcept -> buffer_size_type
	{
		if (buffer.empty())
		{
			return 0;
		}

		if (not do_opened())
		{
			return 0;
		}

		if (not has_flag(mode_, OpenFileMode::WRITE))
		{
			return 0;
		}

		if (const auto written = std::fwrite(buffer.data(), sizeof(in_buffer_type::value_type), buffer.size(), handler_);
			written > 0)
		{
			return written;
		}

		return 0;
	}
}
