option(VTX_ENABLE_NATIVE_OPTIMIZATIONS "Enable CPU-specific release optimizations for local builds." OFF)
option(VTX_ENABLE_INTERPROCEDURAL_OPTIMIZATION "Enable interprocedural optimization for VTX targets." OFF)
option(VTX_ENABLE_PCH "Enable precompiled headers for VTX targets." ON)
option(VTX_BUILD_TESTS "Build VTX test executables." ON)
set(_vtx_clang_tidy_levels OFF WARN ERR)
set(VTX_CLANG_TIDY "OFF" CACHE STRING "clang-tidy analysis level for VTX targets (OFF, WARN, ERR).")
if(NOT VTX_CLANG_TIDY IN_LIST _vtx_clang_tidy_levels)
	message(FATAL_ERROR "VTX_CLANG_TIDY must be OFF, WARN or ERR (got <${VTX_CLANG_TIDY}>).")
endif()
message(STATUS "VTX - clang-tidy: ${VTX_CLANG_TIDY}")
if(VTX_ENABLE_PCH AND NOT VTX_CLANG_TIDY STREQUAL "OFF")
	message(STATUS "VTX - precompiled headers disabled because clang-tidy is enabled")
endif()

# Exclude vendor sources from linting.
function(_vtx_exclude_vendor_sources_from_linting p_target)
	get_target_property(srcs ${p_target} SOURCES)
	foreach(src IN LISTS srcs)
		file(TO_CMAKE_PATH "${src}" src_patch)
		if(src_patch MATCHES "(^|/)vendor/")
			set_source_files_properties("${src}" TARGET_DIRECTORY ${p_target} PROPERTIES SKIP_LINTING ON)
		endif()
	endforeach()
endfunction()

# Exclude vendor sources from precompiled headers.
function(_vtx_exclude_vendor_sources_from_pch p_target)
	get_target_property(srcs ${p_target} SOURCES)
	foreach(src IN LISTS srcs)
		file(TO_CMAKE_PATH "${src}" src_patch)
		if(src_patch MATCHES "(^|/)vendor/")
			set_source_files_properties("${src}" TARGET_DIRECTORY ${p_target} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
		endif()
	endforeach()
endfunction()

# Configure a target with VTX-specific settings.
function(vtx_configure_target p_target)
	cmake_parse_arguments(PARSE_ARGV 1 arg "NO_LINTER" "PCH" "")

	# Static analysis.
	if(NOT VTX_CLANG_TIDY STREQUAL "OFF" AND NOT arg_NO_LINTER)
		get_filename_component(_vtx_compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
		# TODO: remove hardcoded path.
		find_program(VTX_CLANG_TIDY_EXECUTABLE NAMES clang-tidy
			HINTS "${_vtx_compiler_dir}/../../../../../Llvm/x64/bin"
			REQUIRED
		)
		set_property(TARGET ${p_target} PROPERTY CXX_CLANG_TIDY "${VTX_CLANG_TIDY_EXECUTABLE}")
		if(VTX_CLANG_TIDY STREQUAL "WARN")
			set_property(TARGET ${p_target} APPEND PROPERTY CXX_CLANG_TIDY "--warnings-as-errors=-*")
		else()
			set_property(TARGET ${p_target} APPEND PROPERTY CXX_CLANG_TIDY "--warnings-as-errors=*")
		endif()
		if(MSVC)
			# Workaround for MSVC: clang-tidy discard flagd starting with '/'.
			string(TOUPPER "${CMAKE_BUILD_TYPE}" _vtx_build_type)
			separate_arguments(_vtx_cxx_flags NATIVE_COMMAND "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${_vtx_build_type}}")
			list(APPEND _vtx_cxx_flags /EHsc /W3 /utf-8 /fp:fast /Zc:__cplusplus)
			list(REMOVE_DUPLICATES _vtx_cxx_flags)
			foreach(_vtx_flag IN LISTS _vtx_cxx_flags)
				if(_vtx_flag MATCHES "^/")
					set_property(TARGET ${p_target} APPEND PROPERTY CXX_CLANG_TIDY "--extra-arg=${_vtx_flag}")
				endif()
			endforeach()
		endif()
		# Defer function call to the end of the configuration to ensure that all sources have been added to the target.
		cmake_language(EVAL CODE "cmake_language(DEFER CALL _vtx_exclude_vendor_sources_from_linting [[${p_target}]])"
		)
	endif()

	# Precompiled headers.
	if(VTX_ENABLE_PCH AND VTX_CLANG_TIDY STREQUAL "OFF")
		target_precompile_headers(${p_target} PRIVATE
			"$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_FUNCTION_LIST_DIR}/vtx_pch.hpp>"
		)
		if(arg_PCH)
			target_precompile_headers(${p_target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${arg_PCH}>")
		endif()
		cmake_language(EVAL CODE "cmake_language(DEFER CALL _vtx_exclude_vendor_sources_from_pch [[${p_target}]])")
	endif()

	# Warnings as errors (/WX and -Werror).
	set_property(TARGET ${p_target} PROPERTY COMPILE_WARNING_AS_ERROR ON)

	# Hidden symbol visibility by default, as on MSVC and as recommended by pybind11 (its namespace is hidden).
	set_target_properties(${p_target} PROPERTIES
		CXX_VISIBILITY_PRESET hidden
		VISIBILITY_INLINES_HIDDEN ON
	)

	# Compiler-specific options.
	if(APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
		target_compile_options(${p_target} PRIVATE
			$<$<COMPILE_LANGUAGE:CXX>:-fexperimental-library>
		)
	elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
		target_compile_options(${p_target} PRIVATE
			$<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>
			$<$<COMPILE_LANGUAGE:CXX>:-Wall>
			$<$<COMPILE_LANGUAGE:CXX>:-ffast-math>
			$<$<COMPILE_LANGUAGE:CXX>:-fno-finite-math-only>
		)
		target_compile_options(${p_target} PRIVATE
			$<$<CONFIG:Release>:-O3>
		)
		target_compile_options(${p_target} PRIVATE
			$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:-Wno-error=array-bounds>
			$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:-Wno-error=stringop-overflow>
		)
		if(VTX_ENABLE_NATIVE_OPTIMIZATIONS)
			target_compile_options(${p_target} PRIVATE
				$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:-march=native>
			)
		endif()
	elseif(MSVC)
		# General.
		target_compile_options(${p_target} PRIVATE 
			$<$<COMPILE_LANGUAGE:CXX>:/W3>              # Warning level 3
			$<$<COMPILE_LANGUAGE:CXX>:/MP>		        # Multicore compilation.
			$<$<COMPILE_LANGUAGE:CXX>:/sdl>             # Security Checks
			$<$<COMPILE_LANGUAGE:CXX>:/utf-8>           # UTF-8 encoding
			$<$<COMPILE_LANGUAGE:CXX>:/fp:fast>         # Floating Point
			$<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>  # Report the correct C++ standard in __cplusplus
			$<$<COMPILE_LANGUAGE:CXX>:/Zc:preprocessor> # Use the standard-conforming preprocessor
		)
		target_compile_definitions(${p_target} PRIVATE
			NOMINMAX		    # Prevent Windows headers from defining min/max macros
			WIN32_LEAN_AND_MEAN # Exclude rarely used Windows headers
		)
		# Optimization.
		target_compile_options(${p_target} PRIVATE 
			$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:/O2 /Ob2 /Ot /Oi>
		)
		if(VTX_ENABLE_NATIVE_OPTIMIZATIONS)
			target_compile_options(${p_target} PRIVATE
				$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:/arch:AVX2>
			)
		endif()
	endif()
	
	if(VTX_ENABLE_INTERPROCEDURAL_OPTIMIZATION)
		set_property(TARGET ${p_target} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
	endif()
	
	# Force _DEBUG preprocessor on all plateforms.
	if(DEFINED CMAKE_BUILD_TYPE)
		if("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
			target_compile_definitions(${p_target} PRIVATE _DEBUG)
		endif()
	endif()
endfunction()
