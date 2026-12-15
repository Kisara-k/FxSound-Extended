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

#pragma once

#include <JuceHeader.h>

//==============================================================================
// Always-visible choice list: a wrapping grid of selectable text tiles that scrolls vertically when
// the tiles need more rows than fit. A modified tile shows a star; an action tile (such as "+") runs
// onSelect on every click; right-clicking a tile runs onContextMenu.
class FxTileGrid : public Component
{
public:
	struct Tile
	{
		int id = 0;
		String text;
		bool selected = false;
		bool modified = false;  // Shows a star after the text (unsaved changes)
		bool available = true;  // Unavailable tiles are drawn dimmed and can't be chosen
		bool action = false;    // A command tile, not a choice: compact, never selected
		String tooltip;
	};

	static constexpr int TILE_HEIGHT = 28;
	static constexpr int GAP = 8;

	explicit FxTileGrid(const String& description);
	~FxTileGrid() override = default;

	void setTiles(const Array<Tile>& tiles);
	void setColumns(int columns);
	int getRowCount(int width) const; // Rows the tiles need at this grid width
	static int heightForRows(int rows) { return rows * TILE_HEIGHT + jmax(0, rows - 1) * GAP; } // 0: tiles as wide as their text, wrapping; n: n equal columns
	void scrollToSelected();

	std::function<void(int id)> onSelect;
	std::function<void(int id, Component& tile)> onContextMenu;
	Component* getTileComponent(int id) const;

	void resized() override;
	void lookAndFeelChanged() override;
	void enablementChanged() override;

private:
	class TileButton : public Button
	{
	public:
		TileButton(FxTileGrid& owner, const Tile& tile);

		void update(const Tile& tile);
		int getPreferredWidth() const;
		const Tile& getTile() const { return tile_; }

	private:
		static constexpr int PADDING = 11;
		static constexpr int ACTION_WIDTH = 36;

		void paintButton(Graphics& g, bool highlighted, bool down) override;
		void clicked() override;
		void mouseDown(const MouseEvent& e) override;
		void mouseUp(const MouseEvent& e) override;

		FxTileGrid& owner_;
		Tile tile_;
	};

	void layoutTiles();
	int flowTiles(int width, bool apply) const; // Lays the tiles out (apply) or only measures; returns rows

	Viewport viewport_;
	Component content_;
	OwnedArray<TileButton> tiles_;
	int columns_ = 0;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxTileGrid)
};
