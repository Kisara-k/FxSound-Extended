/*
FxSound
Copyright (C) 2025  FxSound LLC

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "FxTileGrid.h"
#include "FxTheme.h"

namespace
{
	Font tileFont()
	{
		auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());
		return theme.getNormalFont().withHeight(13.5f);
	}

	int textWidth(const String& text)
	{
#if JUCE_MAJOR_VERSION >= 8
		return static_cast<int>(std::ceil(GlyphArrangement::getStringWidth(tileFont(), text)));
#else
		return tileFont().getStringWidth(text);
#endif
	}
}

//==============================================================================
FxTileGrid::FxTileGrid(const String& description)
{
	setDescription(description);
	setTitle(description);
	setFocusContainerType(FocusContainerType::focusContainer);

	viewport_.setViewedComponent(&content_, false);
	viewport_.setScrollBarsShown(false, false, true, false);
	viewport_.setScrollBarThickness(6);
	viewport_.setScrollOnDragMode(Viewport::ScrollOnDragMode::nonHover);
	addAndMakeVisible(viewport_);
}

void FxTileGrid::setTiles(const Array<Tile>& tiles)
{
	// Reuse buttons where possible so keyboard focus and hover survive a refresh
	while (tiles_.size() > tiles.size())
	{
		tiles_.removeLast();
	}
	for (auto i = 0; i < tiles.size(); i++)
	{
		if (i < tiles_.size())
		{
			tiles_[i]->update(tiles[i]);
		}
		else
		{
			auto* button = tiles_.add(new TileButton(*this, tiles[i]));
			content_.addAndMakeVisible(button);
		}
	}

	layoutTiles();
	scrollToSelected();
}

void FxTileGrid::setColumns(int columns)
{
	columns_ = jmax(0, columns);
	layoutTiles();
}

void FxTileGrid::scrollToSelected()
{
	for (auto* tile : tiles_)
	{
		if (tile->getTile().selected)
		{
			auto view = viewport_.getViewArea();
			if (tile->getY() < view.getY() || tile->getBottom() > view.getBottom())
			{
				viewport_.setViewPosition(0, tile->getY());
			}
			return;
		}
	}
}

void FxTileGrid::resized()
{
	viewport_.setBounds(getLocalBounds());
	layoutTiles();
}

void FxTileGrid::lookAndFeelChanged()
{
	layoutTiles(); // Fonts change with the language
	repaint();
}

void FxTileGrid::enablementChanged()
{
	repaint();
}

int FxTileGrid::getRowCount(int width) const
{
	return flowTiles(width, false);
}

int FxTileGrid::flowTiles(int width, bool apply) const
{
	if (tiles_.isEmpty() || width <= 0)
	{
		return 0;
	}

	// Leave room for the scroll bar so tiles don't reflow when it appears
	auto available = width - viewport_.getScrollBarThickness() - 2;
	auto x = 0;
	auto rows = 1;
	auto column_width = columns_ > 0 ? (available - GAP * (columns_ - 1)) / columns_ : 0;
	for (auto* tile : tiles_)
	{
		auto tile_width = columns_ > 0 ? column_width : jmin(tile->getPreferredWidth(), available);
		if (x > 0 && x + tile_width > available)
		{
			x = 0;
			rows++;
		}
		if (apply)
		{
			tile->setBounds(x, (rows - 1) * (TILE_HEIGHT + GAP), tile_width, TILE_HEIGHT);
		}
		x += tile_width + GAP;
	}

	return rows;
}

void FxTileGrid::layoutTiles()
{
	auto width = viewport_.getMaximumVisibleWidth();
	if (width <= 0)
	{
		return;
	}

	auto height = heightForRows(flowTiles(width, true));
	content_.setSize(width, height);

	// Only show the scroll bar when some tiles are out of view; the wheel scrolls either way
	viewport_.setScrollBarsShown(height > viewport_.getHeight(), false, true, false);
}

Component* FxTileGrid::getTileComponent(int id) const
{
	for (auto* tile : tiles_)
	{
		if (tile->getTile().id == id)
			return tile;
	}
	return nullptr;
}

//==============================================================================
FxTileGrid::TileButton::TileButton(FxTileGrid& owner, const Tile& tile)
	: Button(tile.text), owner_(owner)
{
	setMouseCursor(MouseCursor::PointingHandCursor);
	setWantsKeyboardFocus(true);

	update(tile);
}

void FxTileGrid::TileButton::update(const Tile& tile)
{
	tile_ = tile;
	setName(tile.text);
	// Full name when a fixed-width tile cuts it short, or the action's description
	setTooltip(tile.tooltip.isNotEmpty() ? tile.tooltip : tile.text);
	setTitle(tile.tooltip.isNotEmpty() ? tile.tooltip : tile.text + (tile.modified ? String(", ") + TRANS("unsaved changes") : String()));
	setToggleState(tile.selected, NotificationType::dontSendNotification);
	setEnabled(tile.available);
	repaint();
}

int FxTileGrid::TileButton::getPreferredWidth() const
{
	if (tile_.action)
	{
		return ACTION_WIDTH;
	}

	auto width = textWidth(tile_.modified ? tile_.text + " *" : tile_.text) + PADDING * 2;
	return jmax(56, width);
}

void FxTileGrid::TileButton::clicked()
{
	if (owner_.onSelect && (tile_.action || !tile_.selected))
	{
		owner_.onSelect(tile_.id);
	}
}

void FxTileGrid::TileButton::mouseDown(const MouseEvent& e)
{
	if (e.mods.isPopupMenu())
	{
		if (owner_.onContextMenu && !tile_.action && isEnabled())
		{
			owner_.onContextMenu(tile_.id, *this);
		}
		return; // A right click opens the menu; it doesn't choose the tile
	}

	Button::mouseDown(e);
}

void FxTileGrid::TileButton::mouseUp(const MouseEvent& e)
{
	if (e.mods.isPopupMenu())
	{
		return;
	}

	Button::mouseUp(e);
}

void FxTileGrid::TileButton::paintButton(Graphics& g, bool highlighted, bool down)
{
	auto bounds = getLocalBounds().toFloat().reduced(0.5f);
	auto corner = 6.0f;
	auto enabled = owner_.isEnabled() && tile_.available;
	auto accent = Colour(FXCOLOR(ImageButton)).withAlpha(1.0f);

	g.setColour(Colour(FXCOLOR(ComboBoxBackground)).withAlpha(1.0f));
	g.fillRoundedRectangle(bounds, corner);

	if (tile_.selected)
	{
		g.setColour(accent.withAlpha(enabled ? 0.18f : 0.08f));
		g.fillRoundedRectangle(bounds, corner);
		g.setColour(accent.withAlpha(enabled ? 1.0f : 0.35f));
		g.drawRoundedRectangle(bounds, corner, 1.2f);
	}
	else if (hasKeyboardFocus(false))
	{
		g.setColour(Colour(FXCOLOR(HighlightedText)).withAlpha(0.5f));
		g.drawRoundedRectangle(bounds, corner, 1.0f);
	}

	Colour text_colour;
	if (tile_.selected || ((highlighted || down) && enabled))
		text_colour = Colour(FXCOLOR(HighlightedText));
	else
		text_colour = Colour(FXCOLOR(DefaultText));
	text_colour = text_colour.withAlpha(enabled ? 1.0f : 0.4f);

	if (tile_.action)
	{
		// Plus sign drawn as strokes so it is centred in any font
		auto centre = bounds.getCentre();
		auto arm = 6.0f;
		g.setColour(text_colour);
		g.drawLine(centre.x - arm, centre.y, centre.x + arm, centre.y, 1.6f);
		g.drawLine(centre.x, centre.y - arm, centre.x, centre.y + arm, 1.6f);
		return;
	}

	g.setFont(tileFont());
	auto text_area = getLocalBounds().reduced(PADDING, 0);
	if (tile_.modified)
	{
		// Star for unsaved changes, in the accent colour, right after the name
		auto star_width = textWidth(" *");
		auto name_width = jmin(textWidth(tile_.text), text_area.getWidth() - star_width);
		g.setColour(text_colour);
		g.drawFittedText(tile_.text, text_area.withWidth(name_width), Justification::centredLeft, 1, 0.9f);
		g.setColour(accent.withAlpha(enabled ? 1.0f : 0.4f));
		g.drawText(" *", text_area.withX(text_area.getX() + name_width).withWidth(star_width), Justification::centredLeft, false);
		return;
	}

	g.setColour(text_colour);
	g.drawFittedText(tile_.text, text_area, Justification::centredLeft, 1, 0.9f);
}
