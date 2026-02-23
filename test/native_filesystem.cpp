#include <print>

#include <vfs/vfs.hpp>

namespace
{
	auto print_content(const std::string_view title, const std::shared_ptr<vfs::File>& file) noexcept -> void
	{
		if (file and file->opened())
		{
			std::vector<std::byte> buffer(file->size());
			const auto read = file->read(buffer);

			std::string_view content{reinterpret_cast<const char*>(buffer.data()), read};
			std::println(stdout, "{}:\n{}", title, content);
		}
	}
}

extern auto test_native_filesystem(const std::shared_ptr<vfs::VirtualFilesystem>& vfs) noexcept -> void
{
	// root
	{
		if (not vfs->create_system<vfs::NativeFilesystem>("/", "data/root"))
		{
			std::println(stderr, "Failed to create native filesystem");
			return;
		}

		if (const auto file = vfs->open_file("/test.txt", vfs::OpenFileMode::WRITE);
			file)
		{
			const std::string data{"The quick brown fox jumps over the lazy dog\n"};
			file->write({reinterpret_cast<const std::byte*>(data.c_str()), data.size()});
		}

		if (const auto file = vfs->open_file("/test.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/test.txt", file);
		}
	}

	// DLC
	{
		std::println("=============== MOUNT DLC1 ===============");

		if (not vfs->create_system<vfs::NativeFilesystem>("/dlc", "data/dlc1"))
		{
			std::println(stderr, "Failed to create native system for dlc1");
			return;
		}

		if (const auto file = vfs->open_file("/dlc/common.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/dlc/common.txt", file);
		}

		if (const auto file = vfs->open_file("/dlc/file1.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/dlc/file1.txt", file);
		}

		if (const auto file = vfs->open_file("/dlc/file2.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/dlc/file2.txt", file);
		}

		std::println("=============== MOUNT DLC2 ===============");

		if (not vfs->create_system<vfs::NativeFilesystem>("/dlc", "data/dlc2"))
		{
			std::println(stderr, "Failed to create native system for dlc2");
			return;
		}

		if (const auto file = vfs->open_file("/dlc/common.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/dlc/common.txt", file);
		}

		if (const auto file = vfs->open_file("/dlc/file1.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/dlc/file1.txt", file);
		}

		if (const auto file = vfs->open_file("/dlc/file2.txt", vfs::OpenFileMode::READ);
			file)
		{
			print_content("/dlc/file2.txt", file);
		}
	}
}
