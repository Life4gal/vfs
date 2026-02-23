project(
		VFSTest
		LANGUAGES CXX
)

add_executable(
		${PROJECT_NAME} 
		
		${CMAKE_CURRENT_SOURCE_DIR}/native_filesystem.cpp
		
		${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
) 

target_compile_features(
		${PROJECT_NAME}
		PRIVATE
		cxx_std_23
)

target_link_libraries(
		${PROJECT_NAME}

		VFS
)

add_custom_command(
	TARGET ${PROJECT_NAME} POST_BUILD

	COMMAND ${CMAKE_COMMAND} -E echo "Copying data from `${CMAKE_CURRENT_SOURCE_DIR}/data` to `$<TARGET_FILE_DIR:${PROJECT_NAME}>/data`"
	COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:${PROJECT_NAME}>/data"
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/data"
)

add_test(
		NAME ${PROJECT_NAME}
		COMMAND ${PROJECT_NAME}
		WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
