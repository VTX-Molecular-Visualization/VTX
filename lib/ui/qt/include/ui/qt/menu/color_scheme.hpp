#pragma once

#include "ui/qt/helper.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/style/icons.hpp"
#include "ui/qt/style/style_manager.hpp"
#include "ui/qt/widget/base_widget.hpp"
#include <QMenu>
#include <QPainter>
#include <QWidgetAction>
#include <app/helper/property.hpp>
#include <app/preset/color_layout.hpp>
#include <app/scene/color_layout.hpp>
#include <app/system/color.hpp>
#include <core/struct/topology.hpp>
#include <optional>
#include <span>
#include <renderer/color.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace VTX::UI::QT::Menu
{

	class ColorScheme : public Widget::BaseWidget<ColorScheme, QMenu>
	{
		Q_OBJECT

	  public:
		struct Selected
		{
			App::System::E_COLOR_SCHEME				  scheme {};
			std::optional<Renderer::ColorIndex>		  index	   = std::nullopt;
			std::optional<App::System::PropertyColor> property = std::nullopt;
		};

		struct SecondaryStructureSelected
		{
			App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE scheme {};
			std::optional<Renderer::ColorIndex>				index = std::nullopt;
		};

		ColorScheme( QWidget * const													  p_parent,
					 const std::optional<App::System::E_COLOR_SCHEME>					  p_scheme = std::nullopt,
					 const std::optional<App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE> p_secondaryStructureScheme
					 = std::nullopt,
					 const std::vector<App::Helper::Property::PropertyName> &	   p_properties	   = {},
					 const std::optional<App::System::PropertyColor> &			   p_propertyColor = std::nullopt ) :
			BaseWidget( p_parent )
		{
			using namespace App::System;
			using Renderer::ColorIndex;

			auto & colorLayoutIntance = App::ECS::getFirstComponent<App::Scene::ColorLayout>();
			auto & colorlayout		  = App::REG().get<App::Preset::ColorLayout>( colorLayoutIntance.preset );

			setTitle( "Color scheme" );
			setIcon( STYLE().iconFromCodepoint( Style::Icons::COLOR_LAYOUT ) );

			QMenu::addSection( "Primary structure" );

			auto addItem = [ this ](

							   const QString &					   p_label,
							   const Selected &					   p_data,
							   const std::optional<E_COLOR_SCHEME> p_currentScheme )
			{
				QAction * a = QMenu::addAction( p_label );
				if ( p_currentScheme )
				{
					a->setCheckable( true );
					a->setChecked( *p_currentScheme == p_data.scheme );
				}
				connect( a, &QAction::triggered, this, [ this, p_data ]() { emit selected( p_data ); } );
			};

			addItem( "Atom", { E_COLOR_SCHEME::ATOM }, p_scheme );
			addItem( "Carbon by chain", { E_COLOR_SCHEME::CARBON_CHAIN }, p_scheme );
			addItem( "Residue", { E_COLOR_SCHEME::RESIDUE }, p_scheme );
			addItem( "Chain", { E_COLOR_SCHEME::CHAIN }, p_scheme );

			auto addCustomSubMenu = [ this, &colorlayout ]( const QString & p_label, const E_COLOR_SCHEME p_scheme )
			{
				auto * subMenu = QMenu::addMenu( p_label );
				for ( ColorIndex i = 0; i < App::Preset::LAYOUT_COUNT_CUSTOM; ++i )
				{
					auto * wa	= Helper::makeQObject<QWidgetAction>( subMenu );
					auto * item = new ColorItem( subMenu, wa, QT::Helper::toQColor( colorlayout.getCustomColor( i ) ) );
					item->setMinimumSize( 120, 24 );
					const Selected selected
						= { p_scheme, static_cast<ColorIndex>( App::Preset::LAYOUT_OFFSET_CUSTOM + i ) };
					wa->setDefaultWidget( item );
					connect( wa, &QAction::triggered, this, [ this, selected ]() { emit this->selected( selected ); } );
					subMenu->addAction( wa );
				}
			};

			addCustomSubMenu( "Custom", E_COLOR_SCHEME::CUSTOM );
			addCustomSubMenu( "Carbon custom", E_COLOR_SCHEME::CARBON_CUSTOM );

			if ( not p_properties.empty() )
			{
				auto * const propertyMenu = QMenu::addMenu( "Property" );
				for ( const auto & [ name, scope ] : p_properties )
				{
					const QString label = QString( "%1 (%2)" ).arg(
						QString::fromStdString( name ), scope == Core::Struct::E_SYSTEM_ITEM::ATOM ? "atom" : "residue"
					);
					auto * const scaleMenu = propertyMenu->addMenu( label );

					for ( const auto & [ scaleLabel, scale ] :
						  { std::pair { "Linear", E_GRADIENT_SCALE::LINEAR },
							std::pair { "Logarithmic", E_GRADIENT_SCALE::LOG } } )
					{
						auto * const gradientMenu = scaleMenu->addMenu( scaleLabel );

						gradientMenu->addSection( "Sequential" );
						for ( size_t i = 0; i < Util::Color::GRADIENT_COUNT; ++i )
						{
							const auto gradient = static_cast<Util::Color::E_GRADIENT>( i );
							if ( gradient == Util::Color::FIRST_DIVERGING_GRADIENT )
							{
								gradientMenu->addSection( "Diverging" );
							}

							const PropertyColor propertyColor { name, scope, gradient, scale };
							const bool isCurrent = p_propertyColor.has_value() && *p_propertyColor == propertyColor;

							auto * wa	= Helper::makeQObject<QWidgetAction>( gradientMenu );
							auto * item = new GradientItem( gradientMenu, wa, gradient, isCurrent );
							item->setMinimumSize( 240, 24 );
							wa->setDefaultWidget( item );

							const Selected selected = { E_COLOR_SCHEME::PROPERTY, std::nullopt, propertyColor };
							connect(
								wa, &QAction::triggered, this, [ this, selected ]() { emit this->selected( selected ); }
							);
							gradientMenu->addAction( wa );
						}
					}
				}
			}

			if ( p_secondaryStructureScheme )
			{
				addSeparator();
				QMenu::addSection( "Secondary structure" );

				auto addSecondaryStructureSubItem
					= [ this ]( const QString &											p_label,
								const E_COLOR_SCHEME_SECONDARY_STRUCTURE				p_scheme,
								const std::optional<E_COLOR_SCHEME_SECONDARY_STRUCTURE> p_currentScheme )
				{
					QAction * a = QMenu::addAction( p_label );
					if ( p_currentScheme )
					{
						a->setCheckable( true );
						a->setChecked( *p_currentScheme == p_scheme );
					}
					connect( a,
							 &QAction::triggered,
							 this,
							 [ this, p_scheme ]()
							 { emit secondaryStructureSelected( SecondaryStructureSelected { p_scheme } ); } );
				};

				addSecondaryStructureSubItem(
					"Type", E_COLOR_SCHEME_SECONDARY_STRUCTURE::STRUCTURE, p_secondaryStructureScheme );
				addSecondaryStructureSubItem(
					"Chain", E_COLOR_SCHEME_SECONDARY_STRUCTURE::CHAIN, p_secondaryStructureScheme );
				addSecondaryStructureSubItem(
					"Residue", E_COLOR_SCHEME_SECONDARY_STRUCTURE::RESIDUE, p_secondaryStructureScheme );

				auto * const customSecondaryStructureMenu = QMenu::addMenu( "Custom" );
				for ( ColorIndex i = 0; i < App::Preset::LAYOUT_COUNT_CUSTOM; ++i )
				{
					auto * wa	= Helper::makeQObject<QWidgetAction>( customSecondaryStructureMenu );
					auto * item = new ColorItem(
						customSecondaryStructureMenu, wa, QT::Helper::toQColor( colorlayout.getCustomColor( i ) )
					);
					item->setMinimumSize( 120, 24 );
					const SecondaryStructureSelected selected
						= { E_COLOR_SCHEME_SECONDARY_STRUCTURE::CUSTOM,
							static_cast<ColorIndex>( App::Preset::LAYOUT_OFFSET_CUSTOM + i ) };
					wa->setDefaultWidget( item );
					connect( wa,
							 &QAction::triggered,
							 this,
							 [ this, selected ]() { emit this->secondaryStructureSelected( selected ); } );
					customSecondaryStructureMenu->addAction( wa );
				}
			}
		}

	  signals:
		void selected( const Selected & );
		void secondaryStructureSelected( const SecondaryStructureSelected & );

	  private:
		class ActionItem : public QWidget
		{
		  public:
			ActionItem( QMenu * const p_menu, const QAction * const p_action ) : _menu( p_menu ), _action( p_action )
			{
				setMinimumHeight( 24 );
				connect( p_menu, &QMenu::hovered, this, [ this ]() { update(); } );
			}

		  protected:
			void paintEvent( QPaintEvent * ) override
			{
				const bool active = _menu->activeAction() == _action;

				QPainter p( this );
				if ( active )
				{
					p.fillRect( rect(), palette().color( QPalette::Highlight ) );
				}
				_paintContent( p, active );
			}

			virtual void _paintContent( QPainter &, const bool p_active ) = 0;

		  private:
			const QMenu *	_menu;
			const QAction * _action;
		};

		/**
		 * @brief Private widget to display a color in the menu.
		 */
		class ColorItem : public ActionItem
		{
		  public:
			ColorItem( QMenu * const p_menu, const QAction * const p_action, const QColor & p_color ) :
				ActionItem( p_menu, p_action ), _color( p_color )
			{
			}

		  protected:
			void _paintContent( QPainter & p_painter, const bool p_active ) override
			{
				constexpr int ACTIVE_MARGIN = 3;

				const QRect area = p_active
									   ? rect().adjusted( ACTIVE_MARGIN, ACTIVE_MARGIN, -ACTIVE_MARGIN, -ACTIVE_MARGIN )
									   : rect();
				p_painter.fillRect( area, _color );
			}

		  private:
			QColor _color;
		};

		class GradientItem : public ActionItem
		{
		  public:
			GradientItem(
				QMenu * const				  p_menu,
				const QAction * const		  p_action,
				const Util::Color::E_GRADIENT p_gradient,
				const bool					  p_current
			) :
				ActionItem( p_menu, p_action ), _gradient( p_gradient ), _current( p_current )
			{
			}

		  protected:
			void _paintContent( QPainter & p_painter, const bool p_active ) override
			{
				constexpr int LABEL_WIDTH = 80;
				constexpr int MARGIN	  = 4;

				QFont font = p_painter.font();
				font.setBold( _current );
				p_painter.setFont( font );
				p_painter.setPen( palette().color( p_active ? QPalette::HighlightedText : QPalette::Text ) );
				const std::string_view name = Util::Color::getGradientName( _gradient );
				p_painter.drawText(
					QRect( MARGIN, 0, LABEL_WIDTH - MARGIN, height() ),
					Qt::AlignVCenter | Qt::AlignLeft,
					QString::fromUtf8( name.data(), static_cast<qsizetype>( name.size() ) )
				);

				const std::span<const Util::Color::Rgba> colors = Util::Color::getGradientColors( _gradient );
				const QRectF ramp( LABEL_WIDTH, MARGIN, width() - LABEL_WIDTH - MARGIN, height() - 2 * MARGIN );
				const qreal	 step = ramp.width() / static_cast<qreal>( colors.size() );
				for ( size_t i = 0; i < colors.size(); ++i )
				{
					p_painter.fillRect(
						QRectF( ramp.left() + step * static_cast<qreal>( i ), ramp.top(), step + 1., ramp.height() ),
						QT::Helper::toQColor( colors[ i ] )
					);
				}
			}

		  private:
			Util::Color::E_GRADIENT _gradient;
			bool					_current;
		};
	};

} // namespace VTX::UI::QT::Menu
