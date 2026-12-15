/*
FxSound
Copyright (C) 2025  FxSound LLC

Contributors:
	www.theremino.com (2025)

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

#include <JuceHeader.h>
#include "FxProView.h"
#include "FxController.h"
#include "FxTheme.h"

//==============================================================================
FxProView::FxProView() : tool_tip_(this), preset_grid_(TRANS("Preset List")), output_grid_(TRANS("Playback Device List"))
{
	// The Pro view shows presets and devices as tile grids; the dropdowns stay for the Lite view
	preset_list_.setVisible(false);
	endpoint_list_.setVisible(false);
	addAndMakeVisible(preset_grid_);
	addAndMakeVisible(output_grid_);
	output_grid_.addMouseListener(this, true);
	output_grid_.setColumns(2);

	preset_grid_.onSelect = [](int index) { FxController::getInstance().setPreset(index); };
	preset_grid_.onUndo = [](int index) { FxController::getInstance().undoPreset(index); };
	output_grid_.onSelect = [this](int index) {
		FxController::getInstance().setOutput(index, false);
		// setOutput doesn't notify listeners when told not to, so refresh the highlight here
		updateOutputGrid();
	};

	addAndMakeVisible(audio_controls_);
	addAndMakeVisible(equalizer_);
    addChildComponent(visualizer_);

	equalizer_.addMouseListener(this, true);
	audio_controls_.addMouseListener(this, true);

    auto& theme = dynamic_cast<LookAndFeel_V4&>(getLookAndFeel());

    tool_tip_.setColour(TooltipWindow::ColourIds::textColourId, theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::defaultText));
    tool_tip_.setOpaque(false);

	setOpaque(false);
	setSize(WIDTH, getDesiredHeight());
}

void FxProView::startVisualizer()
{
	visualizer_.start();
}

void FxProView::pauseVisualizer()
{
	visualizer_.pause();
}

void FxProView::update()
{
	audio_controls_.update();
	equalizer_.update();

	visualizer_.calcGradient();

    if (FxController::getInstance().isAudioProcessing())
    {
        visualizer_.reset();
    }

	visualizer_.setVisible(true);
	setSize(WIDTH, getDesiredHeight());
	// -------------------------- Values always visible since version 2.0 (otherwise they do not appear on touch screens)
	equalizer_.showValues(true);
	audio_controls_.showValues(true);
}

void FxProView::setLookAndFeel()
{
	audio_controls_.setLookAndFeel();
}

void FxProView::resized()
{
    preset_grid_.setBounds(PRESET_GRID_X, GRID_Y, PRESET_GRID_WIDTH, getGridHeight());
    output_grid_.setBounds(OUTPUT_GRID_X, GRID_Y, OUTPUT_GRID_WIDTH, getGridHeight());
    auto audio_y = preset_grid_.getBottom() + 16;

    // Hidden, but the device error notification is placed below the endpoint list's bounds
    preset_list_.setBounds(preset_grid_.getBounds());
    endpoint_list_.setBounds(output_grid_.getBounds());

    auto visualizer_offset = 0;
    if (visualizer_.isVisible())
    {
        visualizer_.setBounds(40, preset_grid_.getBottom() + 16, visualizer_.getWidth(), visualizer_.getHeight());
        visualizer_offset = visualizer_.getHeight() + 20;
    }

    auto bounds = getLocalBounds();

	audio_controls_.setBounds(audio_controls_.getBounds().withX(AUDIO_X).withY(audio_y+visualizer_offset));
	equalizer_.setBounds(equalizer_.getBounds().withX(audio_controls_.getRight() + 16).withY(audio_y+visualizer_offset));
}

void FxProView::paint(Graphics& g)
{
	auto& theme = dynamic_cast<LookAndFeel_V4&>(getLookAndFeel());

    auto visualizer_offset = 0;
    if (visualizer_.isVisible())
    {
        visualizer_offset = visualizer_.getHeight() + 20;
    }

	g.setFillType(FillType(theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::windowBackground)));
	g.fillAll();

	g.setFillType(FillType(Colour(FXCOLOR(PanelBackground)).withAlpha(0.2f)));
	g.fillRoundedRectangle(20.0f, 16.0f, 1000.0f, static_cast<float>(BASE_HEIGHT + getGridHeight() - 144 + visualizer_offset), 8.0f);

    auto enable_controls = FxModel::getModel().getPowerState();

    preset_list_.setEnabled(enable_controls);
    preset_grid_.setEnabled(enable_controls);
    audio_controls_.setEnabled(enable_controls);
    equalizer_.setEnabled(enable_controls);
	visualizer_.setEnabled(enable_controls);
}

void FxProView::comboBoxChanged(ComboBox* combobox)
{
	FxView::comboBoxChanged(combobox);
}

void FxProView::modelChanged(FxModel::Event model_event)
{
	FxView::modelChanged(model_event);

	if (model_event == FxModel::Event::PresetSelected)
	{
		update();
	}

	if (model_event == FxModel::Event::PresetSelected || model_event == FxModel::Event::PresetListUpdated
		|| model_event == FxModel::Event::PresetModified)
	{
		updatePresetGrid();
	}

	if (model_event == FxModel::Event::OutputListUpdated || model_event == FxModel::Event::OutputSelected
		|| model_event == FxModel::Event::OutputError)
	{
		updateOutputGrid();
	}
}

void FxProView::updatePresetGrid()
{
	auto& model = FxModel::getModel();

	Array<FxTileGrid::Tile> tiles;
	for (auto i = 0; i < model.getPresetCount(); i++)
	{
		if (!model.isPresetListed(i))
		{
			continue;
		}

		auto preset = model.getPreset(i);
		FxTileGrid::Tile tile;
		tile.id = i;
		tile.text = preset.name;
		tile.selected = i == model.getSelectedPreset();
		tile.modified = preset.modified;
		tiles.add(tile);
	}

	preset_grid_.setTiles(tiles);
	updateGridRows();
}

void FxProView::updateOutputGrid()
{
	auto& model = FxModel::getModel();
	auto selected = model.getSelectedOutputIndex();
	auto selected_unavailable = endpoint_list_.getError();

	Array<FxTileGrid::Tile> tiles;
	auto index = 0;
	for (auto& device : model.getOutputDevices())
	{
		FxTileGrid::Tile tile;
		tile.id = index;
		tile.text = device.deviceFriendlyName.c_str();
		tile.selected = index == selected;
		tile.available = device.deviceNumChannel >= 2 && !(tile.selected && selected_unavailable);
		tiles.add(tile);
		index++;
	}

	output_grid_.setTiles(tiles);
	updateGridRows();
}

int FxProView::getGridHeight() const
{
	return FxTileGrid::heightForRows(grid_rows_);
}

int FxProView::getDesiredHeight() const
{
	return BASE_HEIGHT + getGridHeight() + (visualizer_.isVisible() ? 20 : 0);
}

void FxProView::updateGridRows()
{
	// Both grids share one height: the taller need wins, up to MAX_GRID_ROWS
	auto rows = jlimit(1, MAX_GRID_ROWS, jmax(preset_grid_.getRowCount(PRESET_GRID_WIDTH), output_grid_.getRowCount(OUTPUT_GRID_WIDTH)));
	if (rows == grid_rows_)
	{
		return;
	}

	grid_rows_ = rows;
	setSize(WIDTH, getDesiredHeight());
	resized();
	repaint();
	if (onHeightChanged)
	{
		onHeightChanged();
	}
}

void FxProView::mouseEnter(const MouseEvent& mouse_event)
{
	FxView::mouseEnter(mouse_event);

	if (endpoint_list_.getError() && output_grid_.isMouseOver(true))
	{
		showErrorNotification(true);
	}
}

void FxProView::mouseExit(const MouseEvent& mouse_event)
{
	FxView::mouseEnter(mouse_event);
}