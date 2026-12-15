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
#include "FxView.h"
#include "FxAudioControls.h"
#include "FxEqualizer.h"
#include "FxVisualizer.h"
#include "FxTileGrid.h"

//==============================================================================
/*
*/
class FxProView  : public FxView
{
public:
    FxProView();

	std::function<void()> onHeightChanged; // The grids grew or shrank: the window must refit
    ~FxProView() = default;

	void startVisualizer();
	void pauseVisualizer();

	void update();

    void setLookAndFeel();

private:
	static constexpr int WIDTH = 1040;
	static constexpr int MAX_GRID_ROWS = 4; // The grids grow to this many rows, then scroll
	static constexpr int BASE_HEIGHT = 491 - 40; // Content height without the grids (40: the former dropdowns)
	static constexpr int PRESET_GRID_X = 40;
	static constexpr int PRESET_GRID_WIDTH = 520;
	static constexpr int OUTPUT_GRID_X = 580;
	static constexpr int OUTPUT_GRID_WIDTH = 420; // Two columns of device names
	static constexpr int PANEL_X = 20;    // Inner panel inset from the window side
	static constexpr int PANEL_Y = 0;     // Inner panel right at the top (the window lets it rise into the title bar's empty lower edge)
	static constexpr int GRID_Y = PANEL_Y + 16;
	static constexpr int AUDIO_X = 40;

	void resized() override;
	void paint(Graphics& g) override;
	void comboBoxChanged(ComboBox* combobox) override;
	void modelChanged(FxModel::Event model_event) override;

	void mouseEnter(const MouseEvent& mouse_event) override;
	void mouseExit(const MouseEvent& mouse_event) override;

	void updatePresetGrid();
	void updateOutputGrid();
	void updateGridRows();
	void showPresetMenu(int preset_index, Component& tile);
	void promptPresetName(bool rename, juce::Rectangle<int> anchor);
	int getGridHeight() const;
	int getDesiredHeight() const;
	int getPanelHeight() const;

	int grid_rows_ = 2;

	FxAudioControls audio_controls_;
	FxEqualizer equalizer_;
    TooltipWindow tool_tip_;
    FxVisualizer visualizer_;
    FxTileGrid preset_grid_;
    FxTileGrid output_grid_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxProView)
};
