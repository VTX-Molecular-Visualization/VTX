#pragma once

#include <QAbstractItemModel>
#include <QString>
#include <QStringList>
#include <app/ecs.hpp>
#include <app/events.hpp>
#include <core/struct/topology.hpp>
#include <io/metadata.hpp>
#include <limits>
#include <utility>
#include <vector>

namespace VTX::UI::QT::Model
{
	/**
	 * @brief Model representing all data in App.
	 */
	class SystemModel : public QAbstractItemModel
	{
	  public:
		enum struct ViewMode : uint8_t
		{
			ByChain,
			ByCategory,
			ByMolecule
		};

		/**
		 * @brief Roles for data retrieval.
		 */
		// Qt item roles must be a plain int enum.
		// NOLINTNEXTLINE(performance-enum-size,cppcoreguidelines-use-enum-class)
		enum Roles
		{
			// SYSTEM, CHAIN, RESIDUE, ATOM.
			ItemRole = Qt::UserRole + 1,
			// NONE, PARTIAL, FULL.
			SelectionStateRole,
			// VISIBLE, PARTIAL, HIDDEN.
			VisibleRole,
			// true/false.
			ColorSchemeRootRole,
			// true/false.
			RepresentationRootRole
		};

		/**
		 * @brief Constructor.
		 */
		SystemModel( Entity, QObject * = nullptr );

		/**
		 * @brief Number of columns is always 1.
		 */
		int columnCount( const QModelIndex & p_parent ) const override;

		/**
		 * @brief Number of rows depending on the parent index.
		 */
		int rowCount( const QModelIndex & p_parent ) const override;

		/**
		 * @brief Data retrieval (display, roles, etc.).
		 */
		QVariant data( const QModelIndex & p_index, int p_role ) const override;

		/**
		 * @brief Create index for given row/column/parent.
		 */
		QModelIndex index( int p_row, int p_column, const QModelIndex & p_parent ) const override;

		/**
		 * @brief Get parent index of given index.
		 */
		QModelIndex parent( const QModelIndex & p_index ) const override;

		void setViewMode( ViewMode p_mode );

		ViewMode getViewMode() const { return _viewMode; }

		/**
		 * @brief Public index creation.
		 */
		QModelIndex makeIndex( int p_row, Core::Struct::E_SYSTEM_ITEM, Index ) const;

		/**
		 * @brief Pack minimum information to identify an item in the model into a single uint64.
		 */
		static quintptr pack( Core::Struct::E_SYSTEM_ITEM, Index );

		/**
		 * @brief Unpack quintptr.
		 */
		static void unpack( quintptr, Core::Struct::E_SYSTEM_ITEM &, Index & );

	  private:
		/**
		 * @brief Entity of fetch data from.
		 */
		const Entity _system;
		ViewMode	 _viewMode = ViewMode::ByChain;

		Index _categoryFromRow( int p_row ) const;
		int	  _categoryRow( Index p_category ) const;

		/**
		 * @brief Precomputed hierarchy for ViewMode::ByMolecule.
		 * Molecules are stored in a std::list: these vectors avoid walking it on every model query.
		 * - A residue belongs to the molecule containing its first atom.
		 * - Residues of unbonded atoms (ions, single oxygen waters...) belong to no molecule:
		 *   they are shown directly under the system, like single residue molecules.
		 */
		struct MoleculeTree
		{
			static constexpr Index NO_MOLECULE = TypeMax<Index>;

			// Rows under the system, sorted by first atom: MOLECULE or (orphan) RESIDUE items.
			std::vector<std::pair<Core::Struct::E_SYSTEM_ITEM, Index>> systemRows;
			std::vector<int>										   moleculeRow;		 // Molecule -> row in system.
			std::vector<std::vector<Index>>							   moleculeResidues; // Molecule -> residues.
			QStringList												   moleculeLabels;	 // Molecule -> label.
			std::vector<Index> residueMolecule; // Residue -> molecule, or NO_MOLECULE.
			std::vector<int>   residueRow;		// Residue -> row in its parent (molecule or system).
		};

		std::optional<MoleculeTree> _moleculeTree = std::nullopt;

		/**
		 * @brief Build the molecule tree. It needs to be called once to display molecules, but it's not built unless
		 * needed.
		 */
		void _buildMoleculeTree();
	};

} // namespace VTX::UI::QT::Model
