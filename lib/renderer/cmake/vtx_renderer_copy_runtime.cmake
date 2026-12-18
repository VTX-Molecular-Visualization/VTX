function(_vtx_renderer_slang_runtime_files out_var)
	get_target_property(slang_location slang::slang IMPORTED_LOCATION_RELEASE)
	get_filename_component(slang_dir "${slang_location}" DIRECTORY)

	set(slang_runtime_files)
	if(WIN32)
		file(GLOB slang_runtime_files "${slang_dir}/slang*.dll")
	elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
		file(GLOB slang_runtime_files
			"${slang_dir}/libslang-compiler.so.*"
			"${slang_dir}/libslang-glslang-*.so"
			"${slang_dir}/libslang-glsl-module-*.so"
		)
	else()
		set(${out_var} "" PARENT_SCOPE)
		return()
	endif()

	if(NOT slang_runtime_files)
		message(FATAL_ERROR "Unable to locate the Slang runtime under <${slang_dir}>.")
	endif()

	set(${out_var} ${slang_runtime_files} PARENT_SCOPE)
endfunction()

function(vtx_renderer_copy_runtime target)
	_vtx_renderer_slang_runtime_files(slang_runtime_files)
	if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
		set_property(TARGET ${target} APPEND PROPERTY BUILD_RPATH "$ORIGIN")
		set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "$ORIGIN")
	endif()
	vtx_copy_files(${target} "$<TARGET_FILE_DIR:${target}>" ${slang_runtime_files})
endfunction()

function(vtx_renderer_install_runtime target)
	if(WIN32)
		vtx_install_target_files(${target} PATTERNS PATTERN "slang*.dll")
	elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
		vtx_install_target_files(${target} PATTERNS PATTERN "libslang-*.so*")
	endif()
endfunction()
