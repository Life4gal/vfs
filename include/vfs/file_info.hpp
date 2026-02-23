// This file is part of VFS
// Copyright (C) 2026 Life4gal <life4gal@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level directory of this distribution.

#pragma once

#include <filesystem>

namespace vfs
{
	using path_type = std::filesystem::path;

	class FileInfo final
	{
	public:
		//

	private:
		path_type filepath_;
		path_type virtual_path_;
		path_type native_path_;

		path_type filename_;
		path_type extension_;
		path_type base_filename_;

	public:
		FileInfo(const path_type& mount_path, const path_type& root_path, const path_type& filepath) noexcept
		{
			filepath_ = filepath.lexically_relative(root_path);
			if (filepath_.empty())
			{
				filepath_ = filepath.relative_path();
			}

			virtual_path_ = mount_path / filepath_;
			native_path_ = root_path / filepath_;

			filename_ = filepath_.filename();
			extension_ = filepath_.extension();
			base_filename_ = filepath_.stem();
		}

		[[nodiscard]] auto filepath() const noexcept -> const path_type&
		{
			return filepath_;
		}

		// virtual path == mount path
		[[nodiscard]] auto virtual_path() const noexcept -> const path_type&
		{
			return virtual_path_;
		}

		// native path == real path
		[[nodiscard]] auto native_path() const noexcept -> const path_type&
		{
			return native_path_;
		}

		[[nodiscard]] auto filename() const noexcept -> const path_type&
		{
			return filename_;
		}

		[[nodiscard]] auto extension() const noexcept -> const path_type&
		{
			return extension_;
		}

		[[nodiscard]] auto base_filename() const noexcept -> const path_type&
		{
			return base_filename_;
		}

		[[nodiscard]] auto operator<=>(const FileInfo& other) const noexcept -> auto
		{
			return virtual_path_ <=> other.virtual_path_;
		}
	};
}
