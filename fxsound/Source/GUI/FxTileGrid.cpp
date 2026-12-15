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
	for (auto* tile : tiles_)
	{
		tile->updateUndoImages();
	}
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

//==============================================================================
FxTileGrid::TileButton::TileButton(FxTileGrid& owner, const Tile& tile)
	: Button(tile.text), owner_(owner), undo_button_("undoButton", DrawableButton::ButtonStyle::ImageFitted)
{
	setMouseCursor(MouseCursor::PointingHandCursor);
	setWantsKeyboardFocus(true);

	undo_button_.setMouseCursor(MouseCursor::PointingHandCursor);
	undo_button_.setTooltip(TRANS("Undo Preset Changes"));
	undo_button_.setTitle(TRANS("Undo Preset Changes"));
	undo_button_.onClick = [this]() {
		if (owner_.onUndo)
		{
			owner_.onUndo(tile_.id);
		}
	};
	addChildComponent(undo_button_);
	updateUndoImages();

	update(tile);
}

void FxTileGrid::TileButton::update(const Tile& tile)
{
	tile_ = tile;
	setName(tile.text);
	setTooltip(tile.text); // Full name when a fixed-width tile cuts it short
	setTitle(tile.text + (tile.modified ? String(", ") + TRANS("modified") : String()));
	setToggleState(tile.selected, NotificationType::dontSendNotification);
	setEnabled(tile.available);
	undo_button_.setVisible(tile.modified);
	resized();
	repaint();
}

int FxTileGrid::TileButton::getPreferredWidth() const
{
	auto width = textWidth(tile_.text) + PADDING * 2;
	if (tile_.modified)
	{
		width += UNDO_SIZE + 4;
	}
	return jmax(56, width);
}

void FxTileGrid::TileButton::updateUndoImages()
{
	undo_image_ = Drawable::createFromImageData(FXIMAGE(RestoreDefaultsButton), FXIMAGESIZE(RestoreDefaultsButton));
	undo_hover_image_ = Drawable::createFromImageData(FXIMAGE(RestoreDefaultsButtonHover), FXIMAGESIZE(RestoreDefaultsButtonHover));
	undo_button_.setImages(undo_image_.get(), undo_hover_image_.get());
}

void FxTileGrid::TileButton::resized()
{
	undo_button_.setBounds(getWidth() - PADDING + 4 - UNDO_SIZE - 4, (getHeight() - UNDO_SIZE) / 2, UNDO_SIZE, UNDO_SIZE);
}

void FxTileGrid::TileButton::clicked()
{
	if (owner_.onSelect && !tile_.selected)
	{
		owner_.onSelect(tile_.id);
	}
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
	g.setColour(text_colour.withAlpha(enabled ? 1.0f : 0.4f));
	g.setFont(tileFont());

	auto text_area = getLocalBounds().reduced(PADDING, 0);
	if (tile_.modified)
	{
		text_area.removeFromRight(UNDO_SIZE + 4);
	}
	g.drawFittedText(tile_.text, text_area, Justification::centredLeft, 1, 0.9f);
}
