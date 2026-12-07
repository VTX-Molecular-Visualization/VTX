#pragma once

#include "ui/qt/dialog/base_dialog.hpp"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QTreeWidget>
#include <core/struct/property.hpp>
#include <util/filesystem.hpp>
#include <util/json.hpp>
#include <vector>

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
		 * @brief Tree entry.
		 */
		struct Entry
		{
			QTreeWidgetItem *		  item = nullptr;
			Util::Json::FieldPath	  fieldPath;
			size_t					  size = 0;
			Core::Struct::E_VALUE_TYPE type = Core::Struct::E_VALUE_TYPE::STRING;
			QPointer<QComboBox>		  cbScope;
			QPointer<QLineEdit>		  editName;
			bool					  enabled = false;
		};

		/**
		 * @brief The full JSON document.
		 */
		Util::Json::Document _document;

		/**
		 * @brief System selection combo box.
		 */
		QPointer<QComboBox> _cbSystem;

		/**
		 * @brief Tree to display properties.
		 */
		QPointer<QTreeWidget> _tree;

		/**
		 * @brief List of entries.
		 */
		std::vector<Entry> _entries;

		/**
		 * @brief Label to display counts.
		 */
		QPointer<QLabel> _labelCounts;

		/**
		 * @brief Import button.
		 */
		QPointer<QPushButton> _buttonImport;

		/**
		 * @brief Add a node for given JSON pointer.
		 */
		bool _addNode(
			QTreeWidgetItem *,
			const QString &,
			const Util::Json::Document &,
			const Util::Json::Document::json_pointer &
		);

		/**
		 * @brief Add an entry for given JSON source.
		 */
		bool _addEntry( QTreeWidgetItem *, const QString &, const Util::Json::Document &, Util::Json::FieldPath );

		/**
		 * @brief Update all entries.
		 */
		void _refresh();

		/**
		 * @brief Update the import button state.
		 */
		void _updateImportButton();

		/**
		 * @brief Indicate if an import will override existing properties.
		 */
		void _updateStatus();

		/**
		 * @brief Run.
		 */
		void _import() const;
	};
} // namespace VTX::UI::QT::Dialog
