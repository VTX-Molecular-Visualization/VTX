#pragma once

#include <util/filesystem.hpp>

namespace VTX::App::Helper::Writer
{
	/**
	 * @brief Responsible for gathering atom selection and writing it into a file.
	 */
	void writeSelection( FilePath );

	/**
	 * @brief Responsible for gathering visible atoms and writing it them into a file.
	 */
	void writeVisible( FilePath );
} // namespace VTX::App::Helper::Writer
