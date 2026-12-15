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
#include "FxMessage.h"
#include "FxPresetNameEditor.h"

namespace
{
	constexpr int NEW_PRESET_TILE_ID = -1;

	// Name entry shown in a call-out next to a preset tile: new preset or rename
	class PresetNamePrompt : public Component
	{
	public:
		PresetNamePrompt(bool rename, std::function<void(const String&)> on_submit)
			: rename_(rename), on_submit_(std::move(on_submit))
		{
			auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());
			auto& model = FxModel::getModel();
			current_name_ = model.getPreset(model.getSelectedPreset()).name;

			title_.setText(rename ? TRANS("Rename preset") : TRANS("New preset from current sound"), NotificationType::dontSendNotification);
			title_.setFont(theme.getNormalFont());
			title_.setColour(Label::textColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
			addAndMakeVisible(title_);

			editor_.setFont(theme.getNormalFont());
			editor_.setIndents(8, 6);
			editor_.setInputRestrictions(64);
			editor_.setInputFilter(&filter_, false);
			editor_.setColour(TextEditor::backgroundColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
			editor_.setColour(TextEditor::outlineColourId, Colour(FXCOLOR(MenuBackground)).withAlpha(1.0f));
			editor_.setColour(TextEditor::focusedOutlineColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
			editor_.setTextToShowWhenEmpty(TRANS("Preset name"), Colour(FXCOLOR(HintText)).withAlpha(1.0f));
			if (rename)
			{
				editor_.setText(current_name_, false);
				editor_.selectAll();
			}
			editor_.onTextChange = [this]() { validate(); };
			editor_.onReturnKey = [this]() { submit(); };
			editor_.onEscapeKey = [this]() { close(); };
			addAndMakeVisible(editor_);

			error_.setFont(theme.getSmallFont());
			error_.setColour(Label::textColourId, Colour(FXCOLOR(InvalidTextBorder)).withAlpha(1.0f));
			addAndMakeVisible(error_);

			save_.setButtonText(rename ? TRANS("Rename") : TRANS("Save"));
			save_.setMouseCursor(MouseCursor::PointingHandCursor);
			save_.onClick = [this]() { submit(); };
			addAndMakeVisible(save_);

			cancel_.setButtonText(TRANS("Cancel"));
			cancel_.setMouseCursor(MouseCursor::PointingHandCursor);
			cancel_.setColour(TextButton::buttonColourId, Colour(FXCOLOR(MenuBackground)).withAlpha(1.0f));
			cancel_.setColour(TextButton::textColourOffId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
			cancel_.onClick = [this]() { close(); };
			addAndMakeVisible(cancel_);

			validate();
			setSize(300, 132);
		}

		void resized() override
		{
			auto area = getLocalBounds().reduced(12, 10);
			title_.setBounds(area.removeFromTop(22));
			area.removeFromTop(4);
			editor_.setBounds(area.removeFromTop(30));
			error_.setBounds(area.removeFromTop(18));
			auto buttons = area.removeFromBottom(28);
			save_.setBounds(buttons.removeFromRight(90));
			buttons.removeFromRight(8);
			cancel_.setBounds(buttons.removeFromRight(90));
		}

		void parentHierarchyChanged() override
		{
			if (isShowing())
			{
				editor_.grabKeyboardFocus();
			}
		}

	private:
		String getName() const { return editor_.getText().trim(); }

		void validate()
		{
			auto name = getName();
			auto taken = name.isNotEmpty() && !FxModel::getModel().isPresetNameValid(name) && !(rename_ && name == current_name_);
			error_.setText(taken ? TRANS("A preset with this name already exists") : String(), NotificationType::dontSendNotification);
			auto usable = name.isNotEmpty() && !taken && !(rename_ && name == current_name_);
			save_.setEnabled(usable);
			save_.setAlpha(usable ? 1.0f : 0.45f);
		}

		void submit()
		{
			if (!save_.isEnabled())
				return;
			auto name = getName();
			auto callback = on_submit_;
			close();
			callback(name);
		}

		void close()
		{
			if (auto* box = findParentComponentOfClass<CallOutBox>())
				box->dismiss();
		}

		bool rename_;
		String current_name_;
		std::function<void(const String&)> on_submit_;
		Label title_;
		TextEditor editor_;
		PresetNameInputFilter filter_;
		Label error_;
		TextButton save_;
		TextButton cancel_;
	};
}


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

	preset_grid_.onSelect = [this](int index) {
		if (index == NEW_PRESET_TILE_ID)
		{
			if (auto* tile = preset_grid_.getTileComponent(NEW_PRESET_TILE_ID))
				promptPresetName(false, getTopLevelComponent()->getLocalArea(tile, tile->getLocalBounds()));
			return;
		}
		FxController::getInstance().setPreset(index);
	};
	preset_grid_.onContextMenu = [this](int index, Component& tile) { showPresetMenu(index, tile); };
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

	g.setFillType(FillType(theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::windowBackground)));
	g.fillAll();

	g.setFillType(FillType(Colour(FXCOLOR(PanelBackground)).withAlpha(0.2f)));
	g.fillRoundedRectangle(static_cast<float>(PANEL_X), static_cast<float>(PANEL_Y), static_cast<float>(WIDTH - PANEL_X * 2), static_cast<float>(getPanelHeight()), 8.0f);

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

	FxTileGrid::Tile add_tile;
	add_tile.id = NEW_PRESET_TILE_ID;
	add_tile.text = "+";
	add_tile.action = true;
	add_tile.tooltip = TRANS("New preset from the current sound");
	tiles.add(add_tile);

	preset_grid_.setTiles(tiles);
	updateGridRows();
}

void FxProView::updateOutputGrid()
{
	auto& model = FxModel::getModel();
	auto selected = model.getSelectedOutputIndex();
	auto selected_unavailable = endpoint_list_.getError();

	auto device_configs = FxController::getInstance().getDeviceConfigs();

	Array<FxTileGrid::Tile> tiles;
	auto index = 0;
	for (auto& device : model.getOutputDevices())
	{
		FxTileGrid::Tile tile;
		tile.id = index;
		tile.text = device.deviceFriendlyName.c_str();
		for (auto& device_config : device_configs)
		{
			if (device_config.device_name == tile.text && device_config.alias.isNotEmpty())
			{
				tile.tooltip = device_config.alias + " (" + tile.text + ")"; // The tile shows the nickname
				tile.text = device_config.alias;
				break;
			}
		}
		tile.selected = index == selected;
		tile.available = device.deviceNumChannel >= 2 && !(tile.selected && selected_unavailable);
		tiles.add(tile);
		index++;
	}

	output_grid_.setTiles(tiles);
	updateGridRows();
}

void FxProView::showPresetMenu(int preset_index, Component& tile)
{
	auto& model = FxModel::getModel();
	auto preset = model.getPreset(preset_index);
	if (preset.name.isEmpty())
		return;

	auto user_preset = preset.type == FxModel::PresetType::UserPreset;
	auto anchor = getTopLevelComponent()->getLocalArea(&tile, tile.getLocalBounds());
	auto name = preset.name;

	// Actions on the selected preset; select this one first when it isn't
	auto select = [preset_index]() {
		if (FxModel::getModel().getSelectedPreset() != preset_index)
			FxController::getInstance().setPreset(preset_index, false);
	};

	PopupMenu menu;
	if (user_preset)
	{
		menu.addItem(TRANS("Save changes"), preset.modified, false, [select]() {
			select();
			FxController::getInstance().savePreset();
		});
	}
	menu.addItem(TRANS("Save as new preset..."), true, false, [this, select, anchor]() {
		select();
		promptPresetName(false, anchor);
	});
	menu.addItem(TRANS("Undo changes"), preset.modified, false, [preset_index]() {
		FxController::getInstance().undoPreset(preset_index);
	});
	menu.addSeparator();
	menu.addItem(user_preset && preset.modified ? TRANS("Rename (save or undo first)") : TRANS("Rename..."),
		user_preset && !preset.modified, false, [this, select, anchor]() {
		select();
		promptPresetName(true, anchor);
	});
	menu.addItem(TRANS("Hide"), true, false, [name]() {
		FxController::getInstance().setPresetsHidden({ name }, true);
	});
	if (user_preset)
	{
		menu.addItem(TRANS("Delete..."), true, false, [name]() {
			FxConfirmationMessage::showMessage(TRANS("Delete preset %s?").replace("%s", name), FxConfirmationMessage::Style::YesNo,
				[name](bool yes)
				{
					if (yes)
						FxController::getInstance().deletePresets({ name });
				},
				TRANS("Delete"), TRANS("Cancel"));
		});
	}

	menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&tile));
}

void FxProView::promptPresetName(bool rename, juce::Rectangle<int> anchor)
{
	auto* host = getTopLevelComponent();
	auto prompt = std::make_unique<PresetNamePrompt>(rename, [rename](const String& name) {
		if (rename)
			FxController::getInstance().renamePreset(name);
		else
			FxController::getInstance().savePreset(name);
	});
	CallOutBox::launchAsynchronously(std::move(prompt), anchor, host);
}

int FxProView::getGridHeight() const
{
	return FxTileGrid::heightForRows(grid_rows_);
}

int FxProView::getDesiredHeight() const
{
	// Same gap below the panel as at its sides; the window adds its corner radius below the content
	return jmax(0, PANEL_Y + getPanelHeight() + PANEL_X - FxTheme::WINDOW_CORNER_RADIUS);
}

int FxProView::getPanelHeight() const
{
	auto visualizer_offset = visualizer_.isVisible() ? visualizer_.getHeight() + 20 : 0;
	return BASE_HEIGHT + getGridHeight() - 144 + visualizer_offset;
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