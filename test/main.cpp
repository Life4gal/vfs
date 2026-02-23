#include <vfs/vfs.hpp>

extern auto test_native_filesystem(const std::shared_ptr<vfs::VirtualFilesystem>& vfs) noexcept -> void;

auto main() noexcept -> int
{
	auto vfs = std::make_shared<vfs::VirtualFilesystem>();

	test_native_filesystem(vfs);
}
