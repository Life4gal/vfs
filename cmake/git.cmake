find_package(Git QUIET)
if (NOT GIT_FOUND)
	message(WARNING "Git not found - version information will not be available")
	set(GIT_AVAILABLE FALSE)
else ()
	execute_process(
			COMMAND ${GIT_EXECUTABLE} rev-parse --is-inside-work-tree
			WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
			OUTPUT_VARIABLE IS_GIT_REPO
			OUTPUT_STRIP_TRAILING_WHITESPACE
			ERROR_QUIET
			RESULT_VARIABLE GIT_REPO_CHECK_RESULT
	)

	if (NOT GIT_REPO_CHECK_RESULT EQUAL "0")
		message(WARNING "Not a Git repository - version information will not be available")
		set(GIT_AVAILABLE FALSE)
	else ()
		set(GIT_AVAILABLE TRUE)
	endif ()
endif ()

if (NOT GIT_AVAILABLE)
	set(VFS_GIT_BRANCH_NAME "unknown")
	set(VFS_GIT_COMMIT_HASH "unknown")
	set(VFS_GIT_COMMIT_DATE "unknown")
	set(VFS_GIT_DIRTY_FLAG "unknown")
	set(VFS_GIT_TAG "unknown")
	set(VFS_GIT_COMMIT_INFO "unknown")
else ()
	# ============================================
	# 1. Get branch name
	# ============================================
	execute_process(
			COMMAND ${GIT_EXECUTABLE} symbolic-ref --short HEAD
			WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
			OUTPUT_VARIABLE VFS_GIT_BRANCH_NAME
			OUTPUT_STRIP_TRAILING_WHITESPACE
			ERROR_QUIET
			RESULT_VARIABLE BRANCH_RESULT
	)

	if (NOT BRANCH_RESULT EQUAL "0")
		execute_process(
				COMMAND ${GIT_EXECUTABLE} describe --contains --all HEAD
				WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
				OUTPUT_VARIABLE VFS_GIT_BRANCH_NAME
				OUTPUT_STRIP_TRAILING_WHITESPACE
				ERROR_QUIET
		)
	endif ()

	if (NOT VFS_GIT_BRANCH_NAME)
		set(VFS_GIT_BRANCH_NAME "detached")
	endif ()

	# ============================================
	# 2. Commit Hash
	# ============================================
	execute_process(
			COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
			WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
			OUTPUT_VARIABLE VFS_GIT_COMMIT_HASH
			OUTPUT_STRIP_TRAILING_WHITESPACE
			ERROR_QUIET
			RESULT_VARIABLE HASH_RESULT
	)

	if (HASH_RESULT EQUAL "0")
		set(HAS_HASH_INFO 1)
	else ()
		set(HAS_HASH_INFO 0)
	endif ()

	# ============================================
	# 3. Commit Date
	# ============================================
	if (HAS_HASH_INFO)
		execute_process(
				COMMAND ${GIT_EXECUTABLE} log -1 --format=%cd --date=iso-strict
				WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
				OUTPUT_VARIABLE VFS_GIT_COMMIT_DATE
				OUTPUT_STRIP_TRAILING_WHITESPACE
				ERROR_QUIET
		)
	else ()
		set(VFS_GIT_COMMIT_DATE "1970-01-01T00:00:00+00:00")
	endif ()


	# ============================================
	# 4. Dirty flag
	# ============================================
	if (HAS_HASH_INFO)
		execute_process(
				COMMAND ${GIT_EXECUTABLE} diff-index --quiet HEAD --
				WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
				RESULT_VARIABLE VFS_GIT_DIRTY
				ERROR_QUIET
		)

		if (VFS_GIT_DIRTY EQUAL "0")
			set(VFS_GIT_DIRTY_FLAG "")
			set(VFS_GIT_DIRTY_STATUS "clean")
		else ()
			set(VFS_GIT_DIRTY_FLAG "-dirty")
			set(VFS_GIT_DIRTY_STATUS "dirty")
		endif ()
	else ()
		set(VFS_GIT_DIRTY_FLAG "")
		set(VFS_GIT_DIRTY_STATUS "unknown")
	endif ()

	# ============================================
	# 5. TAG
	# ============================================
	if (HAS_HASH_INFO)
		execute_process(
				COMMAND ${GIT_EXECUTABLE} describe --tags --exact-match
				WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
				OUTPUT_VARIABLE VFS_GIT_TAG
				OUTPUT_STRIP_TRAILING_WHITESPACE
				ERROR_QUIET
		)

		if (NOT VFS_GIT_TAG)
			set(VFS_GIT_TAG "none")
		endif ()
	else ()
		set(VFS_GIT_TAG "none")
	endif ()

	# ============================================
	# 6. Remote URL
	# ============================================
	execute_process(
			COMMAND ${GIT_EXECUTABLE} config --get remote.origin.url
			WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
			OUTPUT_VARIABLE VFS_GIT_REMOTE_URL
			OUTPUT_STRIP_TRAILING_WHITESPACE
			ERROR_QUIET
	)

	# ============================================
	# 7. Commit Info
	# ============================================
	if (NOT HAS_HASH_INFO)
		set(VFS_GIT_COMMIT_INFO "empty repository")
		set(VFS_GIT_COMMIT_INFO_SHORT "empty")
		set(VFS_GIT_COMMIT_INFO_FULL "empty repository")
	else ()
		string(REPLACE "T" " " DATE_WITHOUT_T "${VFS_GIT_COMMIT_DATE}")
		string(REGEX REPLACE "\\+.*$" "" DATE_SHORT "${DATE_WITHOUT_T}")

		set(
				VFS_GIT_COMMIT_INFO_SHORT
				"${VFS_GIT_BRANCH_NAME}/${VFS_GIT_COMMIT_HASH}${VFS_GIT_DIRTY_FLAG}"
		)

		set(
				VFS_GIT_COMMIT_INFO
				"${VFS_GIT_BRANCH_NAME}/${VFS_GIT_COMMIT_HASH}${VFS_GIT_DIRTY_FLAG} (${DATE_SHORT})"
		)

		set(
				VFS_GIT_COMMIT_INFO_FULL
				"branch:${VFS_GIT_BRANCH_NAME} hash:${VFS_GIT_COMMIT_HASH}${VFS_GIT_DIRTY_FLAG} date:${VFS_GIT_COMMIT_DATE} tag:${VFS_GIT_TAG}"
		)
	endif ()
endif ()

set(
		VFS_GIT_BRANCH_NAME
		"${VFS_GIT_BRANCH_NAME}"
		CACHE STRING "${PROJECT_NAME} git branch name"
)
set(
		VFS_GIT_COMMIT_HASH
		"${VFS_GIT_COMMIT_HASH}"
		CACHE STRING "${PROJECT_NAME} git commit hash"
)
set(
		VFS_GIT_COMMIT_DATE
		"${VFS_GIT_COMMIT_DATE}"
		CACHE STRING "${PROJECT_NAME} git commit date"
)
set(
		VFS_GIT_DIRTY_FLAG
		"${VFS_GIT_DIRTY_FLAG}"
		CACHE STRING "${PROJECT_NAME} git dirty flag"
)
set(
		VFS_GIT_DIRTY_STATUS
		"${VFS_GIT_DIRTY_STATUS}"
		CACHE STRING "${PROJECT_NAME} git dirty status"
)
set(
		VFS_GIT_TAG
		"${VFS_GIT_TAG}"
		CACHE STRING "${PROJECT_NAME} git tag"
)
set(
		VFS_GIT_REMOTE_URL
		"${VFS_GIT_REMOTE_URL}"
		CACHE STRING "${PROJECT_NAME} git remote url"
)
set(
		VFS_GIT_COMMIT_INFO
		"${VFS_GIT_COMMIT_INFO}"
		CACHE STRING "${PROJECT_NAME} git commit info"
)
set(
		VFS_GIT_COMMIT_INFO_SHORT
		"${VFS_GIT_COMMIT_INFO_SHORT}"
		CACHE STRING "${PROJECT_NAME} git commit info (short)"
)
set(
		VFS_GIT_COMMIT_INFO_FULL
		"${VFS_GIT_COMMIT_INFO_FULL}"
		CACHE STRING "${PROJECT_NAME} git commit info (full)"
)
