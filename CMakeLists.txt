cmake_minimum_required(VERSION 3.25)

set(
		VFS_MAJOR_VERSION
		1
		CACHE STRING
		"VirtualFilesystem major version"
)
set(
		VFS_MINOR_VERSION
		0
		CACHE STRING
		"VirtualFilesystem minor version"
)
set(
		VFS_PATCH_VERSION
		0
		CACHE STRING
		"VirtualFilesystem patch version"
)
set(
		VFS_VERSION
		"${VFS_MAJOR_VERSION}.${VFS_MINOR_VERSION}.${VFS_PATCH_VERSION}"
		CACHE STRING
		"VirtualFilesystem version"
)

project(
		VFS
		VERSION ${VFS_VERSION}
		DESCRIPTION "VirtualFilesystem"
		HOMEPAGE_URL "https://github.com/Life4gal/vfs"
		LANGUAGES CXX
)

# ===================================================================================================
# OPTION

option(VFS_TEST "Generate the test target." ON)
option(VFS_INSTALL "Install targets and generate package config." ${PROJECT_IS_TOP_LEVEL})

# ===================================================================================================
# DEFINES

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/defines.cmake)

# ===================================================================================================
# DEPENDENCIES

# packageProject
#CPMAddPackage("gh:TheLartians/PackageProject.cmake@1.13.0")

# ===================================================================================================
# PACK

set(VFS_VERSION_HEADER_FILE ${CMAKE_CURRENT_BINARY_DIR}/include/vfs/version.hpp)

configure_file(
		${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.hpp.in
		${VFS_VERSION_HEADER_FILE}
		@ONLY
)

# ===================================================================================================
# LIBRARY

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_library(${PROJECT_NAME} STATIC)

#set_target_properties(
#	${PROJECT_NAME} PROPERTIES
#	VERSION ${VFS_VERSION}
#	SOVERSION ${VFS_MAJOR_VERSION}
#)

target_include_directories(
		${PROJECT_NAME}

		PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
		# version header file
		$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
		$<INSTALL_INTERFACE:include>
)

target_compile_options(
		${PROJECT_NAME}
		
		PUBLIC
		${VFS_COMPILE_FLAGS}
)

target_compile_features(
		${PROJECT_NAME}
		PRIVATE
		cxx_std_23
)

set(
		VFS_SOURCE_FILES_PUBLIC
		
		${PROJECT_SOURCE_DIR}/include/vfs/file_info.hpp
		${PROJECT_SOURCE_DIR}/include/vfs/mutex.hpp
		${PROJECT_SOURCE_DIR}/include/vfs/mount_point.hpp

		${PROJECT_SOURCE_DIR}/include/vfs/file.hpp
		${PROJECT_SOURCE_DIR}/include/vfs/filesystem.hpp

		${PROJECT_SOURCE_DIR}/include/vfs/native_file.hpp
		${PROJECT_SOURCE_DIR}/include/vfs/native_filesystem.hpp

		${PROJECT_SOURCE_DIR}/include/vfs/virtual_filesystem.hpp
		${PROJECT_SOURCE_DIR}/include/vfs/vfs.hpp
)

set(
		VFS_SOURCE_FILES_PRIVATE

		${PROJECT_SOURCE_DIR}/src/native_file.cpp
		${PROJECT_SOURCE_DIR}/src/native_filesystem.cpp

		${PROJECT_SOURCE_DIR}/src/virtual_filesystem.cpp
)

set_source_files_properties(
		${VFS_SOURCE_FILES_PUBLIC}
		${VFS_SOURCE_FILES_PRIVATE}
		PROPERTIES
		LANGUAGE CXX
)

target_sources(
		${PROJECT_NAME}
		PUBLIC
		FILE_SET public_header_files
		TYPE HEADERS
		BASE_DIRS 
		${CMAKE_CURRENT_SOURCE_DIR}/include
		# version header file
		${CMAKE_CURRENT_BINARY_DIR}/include
		FILES
		${VFS_SOURCE_FILES_PUBLIC}
		${VFS_VERSION_HEADER_FILE}
)

target_sources(
		${PROJECT_NAME}
		PRIVATE
		${VFS_SOURCE_FILES_PRIVATE}
)

# ===================================================================================================
# TESTS

if (VFS_TEST)
	enable_testing()
	add_subdirectory(test)
endif (VFS_TEST)

# ===================================================================================================
# INSTALL

if (VFS_INSTALL)
	include(GNUInstallDirs)
	include(CMakePackageConfigHelpers)

	install(
		TARGETS ${PROJECT_NAME}
		EXPORT ${PROJECT_NAME}Targets
		FILE_SET public_header_files DESTINATION include
		ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
		LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
		RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
		INCLUDES DESTINATION include
	)

	install(
		EXPORT ${PROJECT_NAME}Targets
		FILE ${PROJECT_NAME}Targets.cmake
		NAMESPACE ${PROJECT_NAME}::
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	)

	configure_package_config_file(
		${CMAKE_CURRENT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.cmake.in
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
		INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	)

	write_basic_package_version_file(
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
		VERSION ${VFS_VERSION}
		COMPATIBILITY SameMajorVersion
	)

	install(
		FILES
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	)

	configure_file(
		${CMAKE_CURRENT_SOURCE_DIR}/cmake/${PROJECT_NAME}.pc.in
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc
		@ONLY
	)

	install(
		FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
	)

	set(CPACK_PACKAGE_NAME ${PROJECT_NAME})
	set(CPACK_PACKAGE_VENDOR ${PROJECT_NAME})
	set(CPACK_PACKAGE_VERSION ${VFS_VERSION})
	set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Virtual Filesystem Library")
	set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
	set(CPACK_DEBIAN_PACKAGE_DEPENDS "")
	set(CPACK_RPM_PACKAGE_REQUIRES "")

	include(CPack)
endif (VFS_INSTALL)
