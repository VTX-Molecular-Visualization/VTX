#pragma once

#include "ui/qt/dialog/base_dialog.hpp"
#include <QComboBox>
#include <QPointer>
#include <util/filesystem.hpp>
#include <util/json.hpp>

namespace VTX::UI::QT::Dialog
{

	/**
	 * @brief Dialog to select properties to import.
	 */
	class ImportProperties : public BaseDialog<ImportProperties>
	{
	  public:
		/**
		 * @brief Construct.
		 */
		ImportProperties( const FilePath & );

	  private:
		/**
		 * @brief The full JSON document.
		 */
		Util::Json::Document _document;

		/**
		 * @brief System selection combo box.
		 */
		QPointer<QComboBox> _cbSystem;
	};
} // namespace VTX::UI::QT::Dialog
