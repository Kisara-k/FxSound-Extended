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

#include <JuceHeader.h>
#include "FxSettingsDialog.h"
#include "FxMainWindow.h"
#include "FxMessage.h"
#include "FxPresetExportDialog.h"
#include "FxPresetImportDialog.h"
#include "../Utils/SysInfo/SysInfo.h"

namespace
{
	// Sidebar icons for the fork's new pages, in the style of the bundled 24 px grey icons.
	const char PRESETS_ICON_SVG[] =
		R"(<svg width="24" height="24" viewBox="0 0 24 24" fill="none" xmlns="http://www.w3.org/2000/svg">)"
		R"(<line x1="3" y1="7" x2="13.5" y2="7" stroke="#7E7E7E" stroke-width="2" stroke-linecap="round"/>)"
		R"(<line x1="18.5" y1="7" x2="21" y2="7" stroke="#7E7E7E" stroke-width="2" stroke-linecap="round"/>)"
		R"(<circle cx="16" cy="7" r="2.5" fill="#7E7E7E"/>)"
		R"(<line x1="3" y1="12" x2="9.5" y2="12" stroke="#7E7E7E" stroke-width="2" stroke-linecap="round"/>)"
		R"(<line x1="14.5" y1="12" x2="21" y2="12" stroke="#7E7E7E" stroke-width="2" stroke-linecap="round"/>)"
		R"(<circle cx="12" cy="12" r="2.5" fill="#7E7E7E"/>)"
		R"(<line x1="3" y1="17" x2="6.5" y2="17" stroke="#7E7E7E" stroke-width="2" stroke-linecap="round"/>)"
		R"(<line x1="11.5" y1="17" x2="21" y2="17" stroke="#7E7E7E" stroke-width="2" stroke-linecap="round"/>)"
		R"(<circle cx="9" cy="17" r="2.5" fill="#7E7E7E"/></svg>)";

	const char APPEARANCE_ICON_SVG[] =
		R"(<svg width="24" height="24" viewBox="0 0 24 24" fill="none" xmlns="http://www.w3.org/2000/svg">)"
		R"(<path d="M12 3C7 3 3 6.8 3 11.6C3 16.3 6.7 20.5 11.2 20.5C12.4 20.5 13.1 19.7 13.1 18.7C13.1 18.1 12.8 17.7 12.5 17.3C12.2 16.9 12 16.5 12 16C12 15.1 12.7 14.4 13.6 14.4H15.7C18.7 14.4 21 12.1 21 9.3C21 5.8 17 3 12 3Z" stroke="#7E7E7E" stroke-width="1.8" stroke-linejoin="round"/>)"
		R"(<circle cx="7.6" cy="11.4" r="1.4" fill="#7E7E7E"/>)"
		R"(<circle cx="9.8" cy="7.3" r="1.4" fill="#7E7E7E"/>)"
		R"(<circle cx="14.6" cy="7.1" r="1.4" fill="#7E7E7E"/></svg>)";

	struct AccentPreset
	{
		const char* name;
		float hue_degrees;
	};

	const AccentPreset ACCENT_PRESETS[] = {
		{ "Red", 350.0f }, { "Orange", 24.0f }, { "Amber", 42.0f }, { "Green", 140.0f }, { "Teal", 172.0f },
		{ "Blue", 205.0f }, { "Indigo", 232.0f }, { "Violet", 268.0f }, { "Pink", 322.0f } };

	Colour presetColour(const AccentPreset& preset)
	{
		return Colour::fromHSV(preset.hue_degrees / 360.0f, 1.0f, 1.0f, 1.0f);
	}

	bool isPresetAccent(Colour accent)
	{
		for (auto& preset : ACCENT_PRESETS)
		{
			if (presetColour(preset) == accent)
				return true;
		}
		return false;
	}

	// Colour picker shown in a call-out from the custom swatch. Changes are applied live, debounced
	// so dragging across the colour space does not restyle the app on every mouse move.
	class AccentPicker : public Component, private ChangeListener, private Timer
	{
	public:
		AccentPicker(Colour initial)
			: selector_(ColourSelector::showColourAtTop | ColourSelector::showColourspace | ColourSelector::editableColour)
		{
			selector_.setColour(ColourSelector::backgroundColourId, Colour(FXCOLOR(WindowBackground)).withAlpha(1.0f));
			selector_.setColour(ColourSelector::labelTextColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
			selector_.setCurrentColour(initial, NotificationType::dontSendNotification);
			selector_.addChangeListener(this);
			addAndMakeVisible(selector_);
			setSize(260, 280);
		}

		~AccentPicker() override
		{
			selector_.removeChangeListener(this);
			if (pending_)
			{
				apply();
			}
		}

		void resized() override
		{
			selector_.setBounds(getLocalBounds());
		}

	private:
		void changeListenerCallback(ChangeBroadcaster*) override
		{
			pending_ = true;
			startTimer(150);
		}

		void timerCallback() override
		{
			stopTimer();
			apply();
		}

		void apply()
		{
			pending_ = false;
			FxController::getInstance().setAccentColour(selector_.getCurrentColour().withAlpha(1.0f));
		}

		ColourSelector selector_;
		bool pending_ = false;
	};
}

//==============================================================================
void FxSettingsDialog::show(Page page)
{
	auto& controller = FxController::getInstance();
	controller.showMainWindow();
	if (auto* main_window = dynamic_cast<FxMainWindow*>(controller.getMainWindow()))
	{
		main_window->showSettings(page);
	}
}

FxSettingsDialog::FxSettingsDialog(FxWindow& main_window) : FxWindow("Settings"), main_window_(main_window), tooltip_window_(this)
{
	built_theme_mode_ = FxTheme::getThemeMode();
	built_language_ = FxController::getInstance().getLanguage();
	attached_ = FxController::getInstance().getSettings().getBool("settings_attached", true);

	setWantsKeyboardFocus(true);
	enableShadow(false); // Like the main window
	settings_content_ = std::make_unique<SettingsComponent>(Page::Presets);
	setContent(settings_content_.get());
}

FxSettingsDialog::~FxSettingsDialog()
{
	cancelPendingUpdate();
}

bool FxSettingsDialog::isOpen() const
{
	return isOnDesktop() && isVisible();
}

void FxSettingsDialog::open(Page page)
{
	settings_content_->showPage(page);

	if (!isOnDesktop())
	{
		if (!attached_)
		{
			// First detached opening: next to the main window
			setTopLeftPosition(main_window_.getRight() + DOCK_GAP, main_window_.getY());
		}
		// A tool window of the main window: no taskbar button, kept above it and minimized with it
#if FX_JUCE_HAS_CREATE_DESKTOP_WINDOW
		addToDesktop(DesktopWindowOptions().withStyleFlags(0).withAssociatedComponent(&main_window_));
#else
		addToDesktop(0);
#endif
	}
	setVisible(true);
	dock();
	toFront(true);

	if (onOpenChanged)
		onOpenChanged();
}

void FxSettingsDialog::close()
{
	if (!isOnDesktop())
		return;

	// Removed rather than hidden: the next opening associates it with the main window's current peer
	removeFromDesktop();
	setVisible(false);
	FxController::getInstance().refreshOutputList(); // As the modal dialog did when it closed

	if (onOpenChanged)
		onOpenChanged();
}

void FxSettingsDialog::setAttached(bool attached)
{
	if (attached_ == attached)
		return;

	attached_ = attached;
	FxController::getInstance().getSettings().setBool("settings_attached", attached);

	dock(); // Detaching leaves it where it is
}

void FxSettingsDialog::setContentHeight(int height)
{
	settings_content_->setSize(SettingsComponent::WIDTH, jmax(200, height));
	setContent(settings_content_.get()); // Same content: refits the window
}

void FxSettingsDialog::dock()
{
	if (!isOpen())
		return;

	auto main_bounds = main_window_.getBounds();
	auto* display = Desktop::getInstance().getDisplays().getDisplayForRect(main_bounds);
#if JUCE_MAJOR_VERSION >= 9
	auto screen = display != nullptr ? display->userBounds.toNearestInt() : main_bounds;
#else
	auto screen = display != nullptr ? display->userArea : main_bounds;
#endif

	// Same height as the main window: the window adds the title bar and the bottom corner radius
	auto chrome = getHeight() - settings_content_->getHeight();
	auto content_height = main_bounds.getHeight() - chrome;
	if (content_height != settings_content_->getHeight())
		setContentHeight(content_height);

	if (!attached_)
		return;

	auto right_fits = main_bounds.getRight() + DOCK_GAP + getWidth() <= screen.getRight();
	auto left_fits = main_bounds.getX() - DOCK_GAP - getWidth() >= screen.getX();
	auto on_right = right_fits || !left_fits;

	setTopLeftPosition(on_right ? main_bounds.getRight() + DOCK_GAP : main_bounds.getX() - DOCK_GAP - getWidth(), main_bounds.getY());
	setAlwaysOnTop(main_window_.isAlwaysOnTop());
}

Component* FxSettingsDialog::getDragTarget()
{
	// Attached, dragging its title bar moves the main window, which carries the panel along
	return attached_ ? static_cast<Component*>(&main_window_) : this;
}

void FxSettingsDialog::closeButtonPressed()
{
	close();
}

void FxSettingsDialog::lookAndFeelChanged()
{
	if (settings_content_ == nullptr)
	{
		return;
	}

	// Accent colours are read at paint time, so an accent change only needs a repaint. A theme or
	// language change also alters colours and fonts that controls copied when they were built.
	if (FxTheme::getThemeMode() != built_theme_mode_ || FxController::getInstance().getLanguage() != built_language_)
	{
		triggerAsyncUpdate(); // Not now: the change may come from a control inside the content
	}
	else
	{
		repaint();
	}
}

void FxSettingsDialog::handleAsyncUpdate()
{
	auto page = settings_content_ != nullptr ? settings_content_->getPage() : Page::Presets;
	auto height = settings_content_ != nullptr ? settings_content_->getHeight() : SettingsComponent::HEIGHT;

	built_theme_mode_ = FxTheme::getThemeMode();
	built_language_ = FxController::getInstance().getLanguage();

	auto content = std::make_unique<SettingsComponent>(page);
	content->setSize(SettingsComponent::WIDTH, height);
	setContent(content.get());
	settings_content_ = std::move(content);
	dock();
	repaint();
}

void FxSettingsDialog::paint(Graphics& g)
{
	FxWindow::paint(g);
}

void FxSettingsDialog::SettingsButton::paintButton(Graphics& g, bool highlighted, bool)
{
	auto bounds = getLocalBounds().toFloat();
	auto selected = getToggleState();
	auto accent = Colour(FXCOLOR(ImageButton)).withAlpha(1.0f);

	// Soft pill behind the open page and under the pointer; no outlines
	if (selected)
	{
		g.setColour(accent.withAlpha(0.14f));
		g.fillRoundedRectangle(bounds, 9.0f);
	}
	else if (highlighted)
	{
		g.setColour(Colour(FXCOLOR(HighlightedText)).withAlpha(0.05f));
		g.fillRoundedRectangle(bounds, 9.0f);
	}

	if (image_ != nullptr)
	{
		auto icon = image_->createCopy();
		if (selected)
			icon->replaceColour(Colour(0xff7e7e7e), accent);
		icon->drawWithin(g, juce::Rectangle<float>(12.0f, (bounds.getHeight() - 18.0f) / 2.0f, 18.0f, 18.0f), RectanglePlacement::centred, 1.0f);
	}

	g.setColour(selected ? Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f) : Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
	auto& theme = dynamic_cast<FxTheme&>(getLookAndFeel());
	g.setFont(theme.getNormalFont().withHeight(14.5f));
	g.drawText(TRANS(getName()), bounds.withLeft(40.0f).toNearestInt(), Justification::centredLeft, true);
}

bool FxSettingsDialog::keyPressed(const KeyPress& key)
{
	if (key == KeyPress::escapeKey)
	{
		close();
		return true;
	}

	return Component::keyPressed(key);
}

//==============================================================================
FxSettingsDialog::SettingsComponent::SettingsComponent(Page page) : page_(page)
{
	struct PageInfo { const char* name; const char* icon; int icon_size; };
	const PageInfo pages[] = {
		{ "Presets", PRESETS_ICON_SVG, static_cast<int>(sizeof(PRESETS_ICON_SVG) - 1) },
		{ "Audio", BinaryData::speaker_svg, BinaryData::speaker_svgSize },
		{ "Appearance", APPEARANCE_ICON_SVG, static_cast<int>(sizeof(APPEARANCE_ICON_SVG) - 1) },
		{ "General", BinaryData::settings_svg, BinaryData::settings_svgSize },
		{ "About", BinaryData::question_svg, BinaryData::question_svgSize } };

	for (auto& info : pages)
	{
		auto* button = new SettingsButton(info.name);
		button->setImage(Drawable::createFromImageData(info.icon, static_cast<size_t>(info.icon_size)).get());
		button->addListener(this);
		page_buttons_.add(button);
		addAndMakeVisible(button);
	}

	panes_.add(new PresetsSettingsPane());
	panes_.add(new AudioSettingsPane());
	panes_.add(new AppearanceSettingsPane());
	panes_.add(new GeneralSettingsPane());
	panes_.add(new AboutSettingsPane());

	page_viewport_.setScrollBarsShown(true, false);
	page_viewport_.setScrollBarThickness(6);
	page_viewport_.setScrollOnDragMode(Viewport::ScrollOnDragMode::never);
	addAndMakeVisible(page_viewport_);

    setSize(WIDTH, HEIGHT);
	showPage(page);
}

void FxSettingsDialog::SettingsComponent::showPage(Page page)
{
	page_ = page;
	for (int i = 0; i < page_buttons_.size(); i++)
	{
		auto selected = i == static_cast<int>(page);
		page_buttons_[i]->setToggleState(selected, NotificationType::dontSendNotification);
		panes_[i]->setVisible(selected);
	}

	auto* pane = panes_[static_cast<int>(page)];
	if (page_viewport_.getViewedComponent() != pane)
	{
		page_viewport_.setViewedComponent(pane, false); // The panes are owned by panes_
		page_viewport_.setViewPosition(0, 0);
	}
	layoutPage();
}

void FxSettingsDialog::SettingsComponent::layoutPage()
{
	auto* pane = page_viewport_.getViewedComponent();
	if (pane == nullptr)
		return;

	// Lay the page out at its full height, then make it at least as tall as the view
	auto width = page_viewport_.getWidth() - 8;
	if (auto* settings_pane = dynamic_cast<SettingsPane*>(pane); settings_pane != nullptr && settings_pane->fillsPageHeight())
	{
		pane->setSize(width, jmax(page_viewport_.getHeight(), settings_pane->getMinimumHeight()));
		return;
	}

	pane->setSize(width, 2000);
	auto bottom = 0;
	for (auto* child : pane->getChildren())
	{
		if (child->isVisible())
			bottom = jmax(bottom, child->getBottom());
	}
	pane->setSize(width, jmax(page_viewport_.getHeight(), bottom + 16));
}

void FxSettingsDialog::SettingsComponent::resized()
{
	for (int i = 0; i < page_buttons_.size(); i++)
	{
		page_buttons_[i]->setBounds(BUTTON_X, BUTTON_Y + i * (BUTTON_HEIGHT + BUTTON_GAP), BUTTON_WIDTH, BUTTON_HEIGHT);
	}

	page_viewport_.setBounds(SIDEBAR_WIDTH, 0, getWidth() - SIDEBAR_WIDTH, getHeight());
	layoutPage();
}

void  FxSettingsDialog::SettingsComponent::buttonClicked(Button* button)
{
	auto index = page_buttons_.indexOf(dynamic_cast<SettingsButton*>(button));
	if (index >= 0)
	{
		showPage(static_cast<Page>(index));
	}
}

//==============================================================================
FxSettingsDialog::SettingsPane::SettingsPane(String name)
{
	name_ = name;
	auto& theme = dynamic_cast<FxTheme&>(getLookAndFeel());

    title_.setFont(theme.getTitleFont());
	title_.setText(TRANS(name_), NotificationType::dontSendNotification);
	title_.setColour(Label::ColourIds::textColourId, getLookAndFeel().findColour(TextButton::textColourOnId));
	title_.setJustificationType(Justification::centredLeft);
	addAndMakeVisible(title_);
}

void FxSettingsDialog::SettingsPane::paint(Graphics&)
{
    auto& theme = dynamic_cast<FxTheme&>(getLookAndFeel());

    title_.setFont(theme.getTitleFont());
    title_.setText(TRANS(name_), NotificationType::dontSendNotification);
}

void FxSettingsDialog::SettingsPane::styleSectionTitle(Label& label)
{
	label.setColour(Label::ColourIds::textColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	label.setJustificationType(Justification::centredLeft);
}

void FxSettingsDialog::SettingsPane::styleHint(Label& label)
{
	label.setColour(Label::ColourIds::textColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
	label.setJustificationType(Justification::topLeft);
}

void FxSettingsDialog::SettingsPane::styleToggle(ToggleButton& toggle)
{
	toggle.setMouseCursor(MouseCursor::PointingHandCursor);
	toggle.getProperties().set(FxTheme::SWITCH_PROPERTY, true); // Drawn as a switch, not a check box
	toggle.setColour(ToggleButton::ColourIds::tickColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	toggle.setColour(ToggleButton::ColourIds::textColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	toggle.setWantsKeyboardFocus(true);
}

void FxSettingsDialog::SettingsPane::stylePrimaryButton(TextButton& button)
{
	// Accent fill comes from the look and feel, so it follows accent changes without a rebuild.
	button.setMouseCursor(MouseCursor::PointingHandCursor);
	button.setWantsKeyboardFocus(true);
}

void FxSettingsDialog::SettingsPane::styleSecondaryButton(TextButton& button)
{
	button.setMouseCursor(MouseCursor::PointingHandCursor);
	button.setWantsKeyboardFocus(true);
	button.setColour(TextButton::ColourIds::buttonColourId, Colour(FXCOLOR(MenuBackground)).withAlpha(1.0f));
	button.setColour(TextButton::ColourIds::textColourOffId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
}

void FxSettingsDialog::SettingsPane::styleTextEditor(TextEditor& editor)
{
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	editor.setFont(theme.getNormalFont());
	editor.setIndents(8, 6);
	editor.setColour(TextEditor::ColourIds::backgroundColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	editor.setColour(TextEditor::ColourIds::outlineColourId, Colours::transparentBlack);
	editor.setColour(TextEditor::ColourIds::focusedOutlineColourId, Colour(FXCOLOR(ImageButton)).withAlpha(0.6f));
	editor.setInputRestrictions(64);
}

//==============================================================================
FxSettingsDialog::PresetsSettingsPane::PresetsSettingsPane() : SettingsPane("Presets"), list_("presetList", this)
{
	setFocusContainerType(FocusContainerType::keyboardFocusContainer);

	styleSectionTitle(list_title_);
	styleHint(list_hint_);

	list_.setRowHeight(ROW_HEIGHT);
	list_.setMultipleSelectionEnabled(true);
	// Standard list selection: click selects one, Ctrl-click adds or removes, Shift-click selects a range, Ctrl+A all
	// The pane paints a rounded card behind the list; the list itself has no fill or outline
	list_.setColour(ListBox::backgroundColourId, Colours::transparentBlack);
	list_.setOutlineThickness(0);
	list_.getViewport()->setScrollBarThickness(6);
	list_.setTitle(TRANS("Presets"));

	for (auto* button : { &hide_button_, &show_button_, &delete_button_ })
	{
		styleSecondaryButton(*button);
	}
	hide_button_.onClick = [this]() { FxController::getInstance().setPresetsHidden(getSelectedNames(), true); };
	show_button_.onClick = [this]() { FxController::getInstance().setPresetsHidden(getSelectedNames(), false); };
	delete_button_.onClick = [this]() { deleteSelected(); };

	styleSectionTitle(current_title_);
	styleSecondaryButton(overwrite_button_);
	styleSecondaryButton(undo_button_);
	overwrite_button_.onClick = []() { FxController::getInstance().savePreset(); };
	undo_button_.onClick = []() { FxController::getInstance().undoPreset(); };

	styleTextEditor(name_editor_);
	name_editor_.setInputFilter(&name_filter_, false);
	name_editor_.onTextChange = [this]() { refresh(); };
	name_editor_.onReturnKey = [this]() {
		if (save_button_.isEnabled())
			saveNewPreset();
		else if (rename_button_.isEnabled())
			renamePreset();
	};
	stylePrimaryButton(save_button_);
	save_button_.onClick = [this]() { saveNewPreset(); };
	stylePrimaryButton(rename_button_);
	rename_button_.onClick = [this]() { renamePreset(); };
	styleHint(name_error_);
	name_error_.setColour(Label::ColourIds::textColourId, Colour(FXCOLOR(InvalidTextBorder)).withAlpha(1.0f));

	styleSectionTitle(share_title_);
	for (auto* button : { &import_button_, &export_button_, &reset_button_ })
	{
		styleSecondaryButton(*button);
	}
	import_button_.onClick = []() {
		auto* preset_import_dialog = new FxPresetImportDialog();
		preset_import_dialog->enterModalState(true, nullptr, true);
	};
	export_button_.onClick = []() {
		auto* preset_export_dialog = new FxPresetExportDialog();
		preset_export_dialog->enterModalState(true, nullptr, true);
	};
	reset_button_.onClick = []() {
		FxConfirmationMessage::showMessage(TRANS("Reset presets to factory defaults? This deletes your own presets and undoes changes to the built-in ones."),
			FxConfirmationMessage::Style::YesNo,
			[](bool yes)
			{
				if (yes)
				{
					FxController::getInstance().resetPresets();
				}
			},
			TRANS("Reset"), TRANS("Cancel"));
	};
	download_link_.setURL(URL(L"https://www.fxsound.com/presets"));
	download_link_.setJustificationType(Justification::topLeft);

	styleHint(power_hint_);

	for (Component* child : std::initializer_list<Component*>{ &list_title_, &list_hint_, &list_, &hide_button_, &show_button_, &delete_button_,
		&current_title_, &overwrite_button_, &undo_button_, &name_editor_, &save_button_, &rename_button_, &name_error_,
		&share_title_, &import_button_, &export_button_, &reset_button_, &download_link_ })
	{
		addAndMakeVisible(child);
	}
	addChildComponent(power_hint_);

	setText();
	refresh();

	FxModel::getModel().addListener(this);
}

FxSettingsDialog::PresetsSettingsPane::~PresetsSettingsPane()
{
	FxModel::getModel().removeListener(this);
}

void FxSettingsDialog::PresetsSettingsPane::modelChanged(FxModel::Event)
{
	refresh();
}

int FxSettingsDialog::PresetsSettingsPane::getNumRows()
{
	return presets_.size();
}

String FxSettingsDialog::PresetsSettingsPane::getNameForRow(int row)
{
	if (row < 0 || row >= presets_.size())
		return {};

	auto& preset = presets_.getReference(row);
	auto name = preset.name;
	if (preset.hidden)
		name += String(", ") + TRANS("hidden");
	return name;
}

void FxSettingsDialog::PresetsSettingsPane::paintListBoxItem(int row, Graphics& g, int width, int height, bool selected)
{
	if (row < 0 || row >= presets_.size())
		return;

	auto& preset = presets_.getReference(row);
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());
	auto accent = Colour(FXCOLOR(ImageButton)).withAlpha(1.0f);
	auto text = Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f);
	auto dim = Colour(FXCOLOR(DefaultText)).withAlpha(1.0f);

	if (selected)
	{
		// Soft rounded highlight with a short accent pill at the left
		g.setColour(accent.withAlpha(0.16f));
		g.fillRoundedRectangle(juce::Rectangle<float>(0.0f, 1.0f, (float)width, (float)height - 2.0f), 6.0f);
		g.setColour(accent);
		g.fillRoundedRectangle(juce::Rectangle<float>(3.0f, 7.0f, 3.0f, (float)height - 14.0f), 1.5f);
	}

	// Tags on the right: hidden, modified, own preset
	StringArray tags;
	if (preset.hidden)
		tags.add(TRANS("Hidden"));
	if (preset.modified)
		tags.add(TRANS("Modified"));
	tags.add(preset.type == FxModel::PresetType::UserPreset ? TRANS("Custom") : TRANS("Built-in"));
	auto tag_text = tags.joinIntoString("  ");

	g.setFont(theme.getSmallFont());
	g.setColour(dim);
	g.drawText(tag_text, juce::Rectangle<int>(0, 0, width - 10, height), Justification::centredRight);

	g.setFont(theme.getNormalFont().withHeight(14.0f));
	g.setColour(preset.hidden ? dim.withAlpha(0.7f) : text);
	g.drawText(preset.name, juce::Rectangle<int>(14, 0, width - 14 - 150, height), Justification::centredLeft, true);
}

void FxSettingsDialog::PresetsSettingsPane::selectedRowsChanged(int)
{
	refreshListButtons();
}

void FxSettingsDialog::PresetsSettingsPane::deleteKeyPressed(int)
{
	// Delete key works like the Delete button (it asks first)
	if (delete_button_.isEnabled())
		delete_button_.triggerClick();
}

void FxSettingsDialog::PresetsSettingsPane::backgroundClicked(const MouseEvent&)
{
	list_.deselectAllRows();
}

StringArray FxSettingsDialog::PresetsSettingsPane::getSelectedNames(bool user_presets_only) const
{
	StringArray names;
	auto rows = list_.getSelectedRows();
	for (auto i = 0; i < rows.size(); i++)
	{
		auto row = rows[i];
		if (row < 0 || row >= presets_.size())
			continue;
		auto& preset = presets_.getReference(row);
		if (!user_presets_only || preset.type == FxModel::PresetType::UserPreset)
			names.add(preset.name);
	}
	return names;
}

void FxSettingsDialog::PresetsSettingsPane::deleteSelected()
{
	auto names = getSelectedNames(true);
	if (names.isEmpty())
		return;

	auto message = names.size() == 1
		? TRANS("Delete preset %s?").replace("%s", names[0])
		: TRANS("Delete %d presets? This can't be undone.").replace("%d", String(names.size()));
	FxConfirmationMessage::showMessage(message, FxConfirmationMessage::Style::YesNo,
		[names](bool yes)
		{
			if (yes)
			{
				FxController::getInstance().deletePresets(names);
			}
		},
		TRANS("Delete"), TRANS("Cancel"));
}

void FxSettingsDialog::PresetsSettingsPane::refreshListButtons()
{
	auto any_hidden = false;
	auto any_shown = false;
	auto any_user = false;
	auto rows = list_.getSelectedRows();
	for (auto i = 0; i < rows.size(); i++)
	{
		auto row = rows[i];
		if (row < 0 || row >= presets_.size())
			continue;
		auto& preset = presets_.getReference(row);
		any_hidden = any_hidden || preset.hidden;
		any_shown = any_shown || !preset.hidden;
		any_user = any_user || preset.type == FxModel::PresetType::UserPreset;
	}

	hide_button_.setEnabled(any_shown);
	show_button_.setEnabled(any_hidden);
	delete_button_.setEnabled(any_user);
}

bool FxSettingsDialog::PresetsSettingsPane::isNewNameUsable(const String& name) const
{
	return name.isNotEmpty() && FxModel::getModel().isPresetNameValid(name);
}

void FxSettingsDialog::PresetsSettingsPane::refresh()
{
	auto& model = FxModel::getModel();

	// List snapshot, keeping the selection by name across reloads
	auto selected_names = getSelectedNames();
	presets_.clearQuick();
	for (auto i = 0; i < model.getPresetCount(); i++)
	{
		presets_.add(model.getPreset(i));
	}
	list_.updateContent();
	SparseSet<int> rows;
	for (auto i = 0; i < presets_.size(); i++)
	{
		if (selected_names.contains(presets_[i].name))
			rows.addRange({ i, i + 1 });
	}
	list_.setSelectedRows(rows, NotificationType::dontSendNotification);
	list_.repaint();
	refreshListButtons();

	auto power = model.getPowerState();
	auto preset = model.getPreset(model.getSelectedPreset());
	auto user_preset = preset.type == FxModel::PresetType::UserPreset;
	auto modified = model.isPresetModified();

	String details = user_preset ? TRANS("your preset") : TRANS("built-in preset");
	if (modified)
	{
		details += String(", ") + TRANS("modified");
	}
	current_title_.setText(TRANS("Current preset") + ": " + preset.name + "  (" + details + ")", NotificationType::dontSendNotification);

	// Same conditions as the menu these actions came from; no limit on the number of own presets
	overwrite_button_.setEnabled(modified && user_preset && power);
	undo_button_.setEnabled(modified && power);

	auto can_save_new = modified && power;
	auto can_rename = !modified && user_preset && power;
	name_editor_.setEnabled(can_save_new || can_rename);
	String hint;
	if (!power)
		hint = TRANS("Turn on FxSound to save or rename presets");
	else if (can_save_new)
		hint = TRANS("Name for a new preset");
	else if (can_rename)
		hint = TRANS("New name for this preset");
	else
		hint = TRANS("Adjust the preset to save it as a new one");
	name_editor_.setTextToShowWhenEmpty(hint, Colour(FXCOLOR(HintText)).withAlpha(1.0f));

	auto name = name_editor_.getText().trim();
	save_button_.setEnabled(can_save_new && isNewNameUsable(name));
	rename_button_.setEnabled(can_rename && isNewNameUsable(name));
	save_button_.setAlpha(save_button_.isEnabled() ? 1.0f : 0.45f); // The accent fill alone does not read as disabled
	rename_button_.setAlpha(rename_button_.isEnabled() ? 1.0f : 0.45f);
	name_error_.setText(name.isNotEmpty() && !model.isPresetNameValid(name) ? TRANS("A preset with this name already exists") : String(),
		NotificationType::dontSendNotification);

	import_button_.setEnabled(!modified && power);
	export_button_.setEnabled(!modified && power);

	auto any_modified = false;
	for (auto i = 0; i < model.getPresetCount(); i++)
	{
		if (model.isPresetModified(i))
		{
			any_modified = true;
			break;
		}
	}
	reset_button_.setEnabled(model.getUserPresetCount() > 0 || any_modified);

	power_hint_.setVisible(!power);

	name_editor_.repaint();
}

void FxSettingsDialog::PresetsSettingsPane::saveNewPreset()
{
	if (!save_button_.isEnabled())
	{
		return;
	}

	auto name = name_editor_.getText().trim();
	name_editor_.clear();
	FxController::getInstance().savePreset(name);
	refresh();
}

void FxSettingsDialog::PresetsSettingsPane::renamePreset()
{
	if (!rename_button_.isEnabled())
	{
		return;
	}

	auto name = name_editor_.getText().trim();
	name_editor_.clear();
	FxController::getInstance().renamePreset(name);
	refresh();
}

void FxSettingsDialog::PresetsSettingsPane::resized()
{
	title_.setBounds(getLocalBounds().withLeft(X_MARGIN).withTop(Y_MARGIN).withHeight(TITLE_HEIGHT));

	auto width = getWidth() - X_MARGIN * 2 - 10;
	auto third = (width - BUTTON_GAP * 2) / 3;
	auto y = CONTENT_Y;

	list_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = list_title_.getBottom();
	list_hint_.setBounds(X_MARGIN, y, width, 30); // Two lines
	y = list_hint_.getBottom() + 2;
	list_.setBounds(X_MARGIN + 4, y + 4, width - 8, ROW_HEIGHT * LIST_ROWS);
	y = list_.getBottom() + 4 + 10;
	hide_button_.setBounds(X_MARGIN, y, third, BUTTON_HEIGHT);
	show_button_.setBounds(hide_button_.getRight() + BUTTON_GAP, y, third, BUTTON_HEIGHT);
	delete_button_.setBounds(show_button_.getRight() + BUTTON_GAP, y, third, BUTTON_HEIGHT);
	y = delete_button_.getBottom() + SECTION_GAP - 4;

	current_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = current_title_.getBottom() + 6;
	overwrite_button_.setBounds(X_MARGIN, y, third, BUTTON_HEIGHT);
	undo_button_.setBounds(overwrite_button_.getRight() + BUTTON_GAP, y, third, BUTTON_HEIGHT);
	y = undo_button_.getBottom() + 8;
	auto action_width = 100;
	name_editor_.setBounds(X_MARGIN, y, width - (action_width + BUTTON_GAP) * 2, BUTTON_HEIGHT);
	save_button_.setBounds(name_editor_.getRight() + BUTTON_GAP, y, action_width, BUTTON_HEIGHT);
	rename_button_.setBounds(save_button_.getRight() + BUTTON_GAP, y, action_width, BUTTON_HEIGHT);
	name_error_.setBounds(X_MARGIN, name_editor_.getBottom() + 2, width, 16);
	y = name_error_.getBottom() + 6;

	share_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = share_title_.getBottom() + 6;
	import_button_.setBounds(X_MARGIN, y, third, BUTTON_HEIGHT);
	export_button_.setBounds(import_button_.getRight() + BUTTON_GAP, y, third, BUTTON_HEIGHT);
	reset_button_.setBounds(export_button_.getRight() + BUTTON_GAP, y, third, BUTTON_HEIGHT);
	download_link_.setBounds(X_MARGIN + 5, import_button_.getBottom() + 6, width, 20);

	power_hint_.setBounds(X_MARGIN, download_link_.getBottom() + 6, width, 18);
}

void FxSettingsDialog::PresetsSettingsPane::paint(Graphics& g)
{
	g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));

	g.setColour(Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	g.fillRoundedRectangle(getListCard(), 10.0f);

	setText();

	SettingsPane::paint(g);
}

void FxSettingsDialog::PresetsSettingsPane::setText()
{
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	for (auto* label : { &list_title_, &current_title_, &share_title_ })
	{
		label->setFont(theme.getNormalFont());
	}
	for (auto* label : { &list_hint_, &power_hint_, &name_error_ })
	{
		label->setFont(theme.getSmallFont());
	}

	list_title_.setText(TRANS("All presets"), NotificationType::dontSendNotification);
	list_hint_.setText(TRANS("Ctrl-click or Shift-click to select several. Hidden presets stay out of the main window and tray menu."), NotificationType::dontSendNotification);
	hide_button_.setButtonText(TRANS("Hide"));
	show_button_.setButtonText(TRANS("Show"));
	delete_button_.setButtonText(TRANS("Delete"));

	overwrite_button_.setButtonText(TRANS("Save changes"));
	undo_button_.setButtonText(TRANS("Undo changes"));
	save_button_.setButtonText(TRANS("Save as new"));
	rename_button_.setButtonText(TRANS("Rename"));

	share_title_.setText(TRANS("Files"), NotificationType::dontSendNotification);
	import_button_.setButtonText(TRANS("Import Presets"));
	export_button_.setButtonText(TRANS("Export Presets"));
	reset_button_.setButtonText(TRANS("Factory reset"));
	download_link_.setButtonText(TRANS("Download Bonus Presets"));

	power_hint_.setText(TRANS("Turn on FxSound to change presets."), NotificationType::dontSendNotification);
}

//==============================================================================
FxSettingsDialog::AudioSettingsPane::AudioSettingsPane() :
	SettingsPane("Audio"),
	prioritize_new_output_toggle_(TRANS("Prioritize new output devices"))
{
	setFocusContainerType(FocusContainerType::keyboardFocusContainer);

	styleSectionTitle(output_preference_title_);
	styleHint(output_preference_hint_);

	styleToggle(prioritize_new_output_toggle_);

	prioritize_new_output_toggle_.setToggleState(FxController::getInstance().isNewOutputPrioritized(), NotificationType::dontSendNotification);
	prioritize_new_output_toggle_.onClick = [this]() { FxController::getInstance().setNewOutputPrioritized(prioritize_new_output_toggle_.getToggleState()); };

	setText();

	addAndMakeVisible(&output_preference_title_);
	addAndMakeVisible(&output_preference_hint_);
	addAndMakeVisible(&output_preference_);
	addAndMakeVisible(&prioritize_new_output_toggle_);
}

FxSettingsDialog::AudioSettingsPane::~AudioSettingsPane()
{
}

void FxSettingsDialog::AudioSettingsPane::resized()
{
	auto bounds = getLocalBounds().withLeft(X_MARGIN).withTop(Y_MARGIN).withHeight(TITLE_HEIGHT);
	title_.setBounds(bounds);

	auto width = getWidth() - X_MARGIN * 2 - 10;
	output_preference_title_.setBounds(X_MARGIN, CONTENT_Y, width, SECTION_TITLE_HEIGHT);
	output_preference_hint_.setBounds(X_MARGIN, output_preference_title_.getBottom(), width, HINT_HEIGHT);
	int y = output_preference_hint_.getBottom() + 4;
	// The list takes the height the toggle and the bottom margin leave
	auto list_height = jmax(MIN_LIST_HEIGHT, getHeight() - y - 10 - TOGGLE_BUTTON_HEIGHT - BOTTOM_MARGIN);
	output_preference_.setBounds(X_MARGIN, y, width, list_height);

    y = output_preference_.getBottom() + 10;
    prioritize_new_output_toggle_.setBounds(X_MARGIN, y, width, TOGGLE_BUTTON_HEIGHT);
}

void FxSettingsDialog::AudioSettingsPane::paint(Graphics& g)
{
	g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));

	setText();

	SettingsPane::paint(g);
}

void FxSettingsDialog::AudioSettingsPane::setText()
{
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	output_preference_title_.setFont(theme.getNormalFont());
	output_preference_title_.setText(TRANS("Output Device Preference"), NotificationType::dontSendNotification);
	output_preference_hint_.setFont(theme.getSmallFont());
	output_preference_hint_.setText(TRANS("Drag a device to change its priority, or select it and press Shift+Up or Shift+Down. Each device can have its own preset. Right-click a device to give it a nickname."), NotificationType::dontSendNotification);

	prioritize_new_output_toggle_.setButtonText(TRANS("Prioritize new output devices"));
}

void FxSettingsDialog::AudioSettingsPane::visibilityChanged()
{
	if (isVisible())
	{
		output_preference_.update();
    }
}

//==============================================================================
FxSettingsDialog::AccentSwatch::AccentSwatch(String name, Colour accent, bool custom)
	: Button(name), accent_(accent), custom_(custom)
{
	setMouseCursor(MouseCursor::PointingHandCursor);
	setWantsKeyboardFocus(true);
	setTooltip(TRANS(name));
	setTitle(TRANS(name));
}

bool FxSettingsDialog::AccentSwatch::isSelected() const
{
	auto current = FxTheme::getAccentColour();
	if (custom_)
	{
		return !current.isTransparent() && !isPresetAccent(current);
	}
	return current == accent_;
}

void FxSettingsDialog::AccentSwatch::paintButton(Graphics& g, bool highlighted, bool)
{
	auto bounds = getLocalBounds().toFloat().reduced(4.0f);
	auto selected = isSelected();

	if (custom_ && !selected)
	{
		// Colour wheel: "pick any colour"
		constexpr int segments = 12;
		for (int k = 0; k < segments; k++)
		{
			Path segment;
			segment.addPieSegment(bounds, k * MathConstants<float>::twoPi / segments,
				(k + 1) * MathConstants<float>::twoPi / segments, 0.0f);
			g.setColour(Colour::fromHSV((float)k / segments, 0.75f, 0.95f, 1.0f));
			g.fillPath(segment);
		}
	}
	else
	{
		g.setColour(FxTheme::previewAccent(custom_ ? FxTheme::getAccentColour() : accent_));
		g.fillEllipse(bounds);
	}

	auto ring = Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f);
	if (selected)
	{
		g.setColour(ring);
		g.drawEllipse(getLocalBounds().toFloat().reduced(1.0f), 2.0f);
	}
	else if (highlighted || hasKeyboardFocus(false))
	{
		g.setColour(ring.withAlpha(0.4f));
		g.drawEllipse(getLocalBounds().toFloat().reduced(1.0f), 1.5f);
	}
}

FxSettingsDialog::AppearanceSettingsPane::AppearanceSettingsPane() : SettingsPane("Appearance")
{
	setFocusContainerType(FocusContainerType::keyboardFocusContainer);

	styleSectionTitle(theme_title_);
	for (auto* button : { &dark_button_, &light_button_ })
	{
		styleSecondaryButton(*button);
		button->setClickingTogglesState(true);
		button->setRadioGroupId(1);
	}
	dark_button_.setConnectedEdges(Button::ConnectedOnRight);
	light_button_.setConnectedEdges(Button::ConnectedOnLeft);
	dark_button_.setToggleState(FxTheme::getThemeMode() == FxThemeMode::Dark, NotificationType::dontSendNotification);
	light_button_.setToggleState(FxTheme::getThemeMode() == FxThemeMode::Light, NotificationType::dontSendNotification);
	dark_button_.onClick = []() { FxController::getInstance().setThemeMode(FxThemeMode::Dark); };
	light_button_.onClick = []() { FxController::getInstance().setThemeMode(FxThemeMode::Light); };

	styleSectionTitle(accent_title_);
	styleHint(accent_hint_);

	swatches_.add(new AccentSwatch("Theme default", Colours::transparentBlack));
	for (auto& preset : ACCENT_PRESETS)
	{
		swatches_.add(new AccentSwatch(preset.name, presetColour(preset)));
	}
	swatches_.add(new AccentSwatch("Custom colour", Colours::transparentBlack, true));

	for (auto* swatch : swatches_)
	{
		swatch->onClick = [this, swatch]() {
			if (swatch->isCustom())
			{
				showCustomPicker();
			}
			else
			{
				FxController::getInstance().setAccentColour(swatch->getAccent());
			}
			repaint();
		};
		addAndMakeVisible(swatch);
	}

	styleSectionTitle(window_title_);
	styleToggle(always_on_top_toggle_);
	always_on_top_toggle_.setToggleState(FxController::getInstance().isAlwaysOnTop(), NotificationType::dontSendNotification);
	always_on_top_toggle_.onClick = [this]() { FxController::getInstance().setAlwaysOnTop(always_on_top_toggle_.getToggleState()); };

	styleToggle(attach_settings_toggle_);
	attach_settings_toggle_.setToggleState(FxController::getInstance().getSettings().getBool("settings_attached", true), NotificationType::dontSendNotification);
	attach_settings_toggle_.onClick = [this]() {
		if (auto* dialog = findParentComponentOfClass<FxSettingsDialog>())
			dialog->setAttached(attach_settings_toggle_.getToggleState());
	};

	addAndMakeVisible(theme_title_);
	addAndMakeVisible(dark_button_);
	addAndMakeVisible(light_button_);
	addAndMakeVisible(accent_title_);
	addAndMakeVisible(accent_hint_);
	addAndMakeVisible(window_title_);
	addAndMakeVisible(always_on_top_toggle_);
	addAndMakeVisible(attach_settings_toggle_);

	setText();
}

void FxSettingsDialog::AppearanceSettingsPane::visibilityChanged()
{
	if (isVisible())
	{
		always_on_top_toggle_.setToggleState(FxController::getInstance().isAlwaysOnTop(), NotificationType::dontSendNotification);
		dark_button_.setToggleState(FxTheme::getThemeMode() == FxThemeMode::Dark, NotificationType::dontSendNotification);
		light_button_.setToggleState(FxTheme::getThemeMode() == FxThemeMode::Light, NotificationType::dontSendNotification);
	}
}

void FxSettingsDialog::AppearanceSettingsPane::showCustomPicker()
{
	auto current = FxTheme::getAccentColour();
	auto initial = current.isTransparent() ? FxTheme::previewAccent(current) : current;

	auto* custom = swatches_.getLast();
	// Hosted inside the settings panel, so it stays with it
	auto* host = custom->getTopLevelComponent();
	CallOutBox::launchAsynchronously(std::make_unique<AccentPicker>(initial), host->getLocalArea(custom, custom->getLocalBounds()), host);
}

void FxSettingsDialog::AppearanceSettingsPane::resized()
{
	title_.setBounds(getLocalBounds().withLeft(X_MARGIN).withTop(Y_MARGIN).withHeight(TITLE_HEIGHT));

	auto width = getWidth() - X_MARGIN * 2 - 10;
	auto y = CONTENT_Y;

	theme_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = theme_title_.getBottom() + 6;
	dark_button_.setBounds(X_MARGIN, y, THEME_BUTTON_WIDTH, BUTTON_HEIGHT);
	light_button_.setBounds(dark_button_.getRight(), y, THEME_BUTTON_WIDTH, BUTTON_HEIGHT);
	y = dark_button_.getBottom() + SECTION_GAP;

	accent_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = accent_title_.getBottom() + 2;
	accent_hint_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = accent_hint_.getBottom() + 6;
	auto x = X_MARGIN - 2;
	for (auto* swatch : swatches_)
	{
		swatch->setBounds(x, y, SWATCH_SIZE, SWATCH_SIZE);
		x += SWATCH_SIZE + SWATCH_GAP;
	}
	y += SWATCH_SIZE + SECTION_GAP;

	window_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	y = window_title_.getBottom() + 2;
	always_on_top_toggle_.setBounds(X_MARGIN, y, width, TOGGLE_BUTTON_HEIGHT);
	attach_settings_toggle_.setBounds(X_MARGIN, always_on_top_toggle_.getBottom() + 4, width, TOGGLE_BUTTON_HEIGHT);
}

void FxSettingsDialog::AppearanceSettingsPane::paint(Graphics& g)
{
	g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));

	setText();

	SettingsPane::paint(g);
}

void FxSettingsDialog::AppearanceSettingsPane::setText()
{
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	for (auto* label : { &theme_title_, &accent_title_, &window_title_ })
	{
		label->setFont(theme.getNormalFont());
	}
	accent_hint_.setFont(theme.getSmallFont());

	theme_title_.setText(TRANS("Theme"), NotificationType::dontSendNotification);
	dark_button_.setButtonText(TRANS("Dark"));
	light_button_.setButtonText(TRANS("Light"));

	accent_title_.setText(TRANS("Accent colour"), NotificationType::dontSendNotification);
	accent_hint_.setText(TRANS("Used for buttons, sliders, icons and the visualizer."), NotificationType::dontSendNotification);

	window_title_.setText(TRANS("Window"), NotificationType::dontSendNotification);
	always_on_top_toggle_.setButtonText(TRANS("Always On Top"));
	attach_settings_toggle_.setButtonText(TRANS("Attach settings to the main window"));
}

//==============================================================================
FxSettingsDialog::GeneralSettingsPane::GeneralSettingsPane() :
	SettingsPane("General Preferences"),
	launch_toggle_(TRANS("Launch on system startup")),
	hide_help_tips_toggle_(TRANS("Hide help tips for audio controls")),
	hide_notifications_toggle_(TRANS("Hide notifications")),
	gpu_render_toggle_(TRANS("Use hardware-accelerated graphics")),
	hotkeys_toggle_(TRANS("Disable keyboard shortcuts"))
{
	StringArray hotKeySettingsKeys = { FxController::HK_CMD_ON_OFF, FxController::HK_CMD_OPEN_CLOSE, FxController::HK_CMD_NEXT_PRESET, FxController::HK_CMD_PREVIOUS_PRESET, FxController::HK_CMD_NEXT_OUTPUT };
	StringArray hotkey_names = { "Turn FxSound On/Off", "Open/Close FxSound",
								   "Use Next Preset", "Use Previous Preset", "Change Playback Device"};

	setFocusContainerType(FocusContainerType::keyboardFocusContainer);

	styleToggle(launch_toggle_);
	styleToggle(hide_help_tips_toggle_);
	styleToggle(hide_notifications_toggle_);
	styleToggle(gpu_render_toggle_);
	styleToggle(hotkeys_toggle_);

	bool hotkey_enabled = FxModel::getModel().getHotkeySupport();
	for (int i=0; i<hotkey_names.size(); i++)
	{
		auto label = new FxHotkeyLabel(hotkey_names[i], hotKeySettingsKeys[i]);
		label->setEnabled(hotkey_enabled);
		hotkey_labels_.add(label);
		addAndMakeVisible(label);
	}

    if (SysInfo::canSupportHotkeys())
    {
        hotkeys_toggle_.setToggleState(!FxModel::getModel().getHotkeySupport(), NotificationType::dontSendNotification);
    }
    else
    {
        hotkeys_toggle_.setToggleState(true, NotificationType::dontSendNotification);
        hotkeys_toggle_.setEnabled(false);
    }
	hotkeys_toggle_.onClick = [this]()  {
											FxController::getInstance().enableHotkeys(!hotkeys_toggle_.getToggleState());
											bool enabled = FxModel::getModel().getHotkeySupport();
											for (auto& hotkey_label : hotkey_labels_)
											{
												hotkey_label->setEnabled(enabled);
											}
										};

	launch_toggle_.setToggleState(FxController::getInstance().isLaunchOnStartup(), NotificationType::dontSendNotification);
	launch_toggle_.onClick = [this]() { FxController::getInstance().setLaunchOnStartup(launch_toggle_.getToggleState()); };

    hide_help_tips_toggle_.setToggleState(FxController::getInstance().isHelpTooltipsHidden(), NotificationType::dontSendNotification);
    hide_help_tips_toggle_.onClick = [this]() { FxController::getInstance().setHelpTooltipsHidden(hide_help_tips_toggle_.getToggleState()); };

	hide_notifications_toggle_.setToggleState(FxController::getInstance().isNotificationsHidden(), NotificationType::dontSendNotification);
	hide_notifications_toggle_.onClick = [this]() { FxController::getInstance().setNotificationsHidden(hide_notifications_toggle_.getToggleState()); };

	gpu_render_toggle_.setToggleState(FxController::getInstance().isGpuRenderingEnabled(), NotificationType::dontSendNotification);
	gpu_render_toggle_.onClick = [this]() { onGpuRenderToggled(); };

	language_switch_.setSelectedLanguage(FxController::getInstance().getLanguage());
	language_switch_.onLanguageChanged = [](String language_code) { FxController::getInstance().setLanguage(language_code); };

	auto os = SystemStats::getOperatingSystemType();
	if (os == SystemStats::OperatingSystemType::Windows7)
	{
		addAndMakeVisible(&launch_toggle_);
	}

	addAndMakeVisible(&hide_help_tips_toggle_);
	addAndMakeVisible(&hide_notifications_toggle_);
	if (FxController::canSupportGpuRendering())
	{
		addAndMakeVisible(&gpu_render_toggle_);
	}
	addAndMakeVisible(&hotkeys_toggle_);
	addAndMakeVisible(&language_switch_);

	setText();
}

FxSettingsDialog::GeneralSettingsPane::~GeneralSettingsPane()
{
}

void FxSettingsDialog::GeneralSettingsPane::resized()
{
	auto bounds = getLocalBounds().withLeft(X_MARGIN).withTop(Y_MARGIN).withHeight(TITLE_HEIGHT);
	title_.setBounds(bounds);

    language_switch_.setBounds(X_MARGIN, LANGUAGE_SWITCH_Y, FxLanguage::WIDTH, FxLanguage::HEIGHT);

    int y = language_switch_.getBottom() + 20;
	if (launch_toggle_.isVisible())
	{
		launch_toggle_.setBounds(X_MARGIN, y, getWidth() - X_MARGIN, TOGGLE_BUTTON_HEIGHT);
		y = launch_toggle_.getBottom() + 20;
	}

    hide_help_tips_toggle_.setBounds(X_MARGIN, y, getWidth() - X_MARGIN, TOGGLE_BUTTON_HEIGHT);

	y = hide_help_tips_toggle_.getBottom() + 10;
	hide_notifications_toggle_.setBounds(X_MARGIN, y, getWidth() - X_MARGIN, TOGGLE_BUTTON_HEIGHT);

    y = hide_notifications_toggle_.getBottom() + 10;
	if (gpu_render_toggle_.isVisible())
	{
		gpu_render_toggle_.setBounds(X_MARGIN, y, getWidth() - X_MARGIN, TOGGLE_BUTTON_HEIGHT);
		y = gpu_render_toggle_.getBottom() + 10;
	}

	hotkeys_toggle_.setBounds(X_MARGIN, y, getWidth()-X_MARGIN, TOGGLE_BUTTON_HEIGHT);

	y = hotkeys_toggle_.getBottom() + 5;
	for (auto hotkey_label : hotkey_labels_)
	{
		hotkey_label->setBounds(HOTKEY_LABEL_X, y, getWidth()-HOTKEY_LABEL_X, HOTKEY_LABEL_HEIGHT);
		y += HOTKEY_LABEL_HEIGHT + 10;
	}
}

void FxSettingsDialog::GeneralSettingsPane::paint(Graphics& g)
{
	g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));

    setText();

	SettingsPane::paint(g);
}

void FxSettingsDialog::GeneralSettingsPane::setText()
{
    launch_toggle_.setButtonText(TRANS("Launch on system startup"));
    hide_help_tips_toggle_.setButtonText(TRANS("Hide help tips for audio controls"));
	hide_notifications_toggle_.setButtonText(TRANS("Hide notifications"));
	gpu_render_toggle_.setButtonText(TRANS("Use hardware-accelerated graphics"));

    hotkeys_toggle_.setButtonText(TRANS("Disable keyboard shortcuts"));
}

void FxSettingsDialog::GeneralSettingsPane::onGpuRenderToggled()
{
	auto& controller = FxController::getInstance();
	bool enable = gpu_render_toggle_.getToggleState();

	controller.setGpuRenderingEnabled(enable);

	// Switching back to the engine already running needs no restart.
	if (enable == controller.isGpuRenderingActive())
	{
		return;
	}

	FxConfirmationMessage::showMessage(TRANS("FxSound needs to restart to apply this change. Restart now?"), FxConfirmationMessage::Style::YesNo,
		[](bool restart)
		{
            if (restart)
            {
                FxController::getInstance().restartApplication();
            }
		},
		TRANS("Restart now"), TRANS("Later"));
}

//==============================================================================
FxSettingsDialog::AboutSettingsPane::AboutSettingsPane() : SettingsPane("About"), auto_updates_toggle_(TRANS("Automatic updates"))
{
	setFocusContainerType(FocusContainerType::keyboardFocusContainer);

	styleSectionTitle(version_title_);
	version_text_.setColour(Label::ColourIds::textColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
	version_text_.setJustificationType(Justification::centredLeft);
	changelog_link_.setURL(URL(L"https://www.fxsound.com/changelog"));
	changelog_link_.setJustificationType(Justification::topLeft);

	styleSectionTitle(support_title_);
	helpcenter_link_.setURL(URL(L"https://www.fxsound.com/learning-center"));
	helpcenter_link_.setJustificationType(Justification::topLeft);

	styleSectionTitle(updates_title_);
	styleToggle(auto_updates_toggle_);
	auto_updates_toggle_.setToggleState(FxController::getInstance().getAutoUpdates(), NotificationType::dontSendNotification);
	auto_updates_toggle_.onClick = [this]() {
		FxController::getInstance().setAutoUpdates(auto_updates_toggle_.getToggleState());
	};
	styleSecondaryButton(check_updates_button_);
	check_updates_button_.onClick = []() {
		ChildProcess child_process;
		child_process.start("updater.exe /checknow");
	};

	styleSectionTitle(donate_title_);
	styleHint(donate_text_);
	stylePrimaryButton(donate_button_);
	donate_button_.onClick = []() {
		URL url("https://www.paypal.com/donate/?hosted_button_id=JVNQGYXCQ2GPG");
		url.launchInDefaultBrowser();
	};

    setText();

	addAndMakeVisible(version_title_);
	addAndMakeVisible(version_text_);
	addAndMakeVisible(changelog_link_);
	addAndMakeVisible(support_title_);
	addAndMakeVisible(helpcenter_link_);
	addAndMakeVisible(updates_title_);
	addAndMakeVisible(auto_updates_toggle_);
	addAndMakeVisible(check_updates_button_);
	addAndMakeVisible(donate_title_);
	addAndMakeVisible(donate_text_);
	addAndMakeVisible(donate_button_);
}

void FxSettingsDialog::AboutSettingsPane::resized()
{
	title_.setBounds(getLocalBounds().withLeft(X_MARGIN).withTop(Y_MARGIN).withHeight(TITLE_HEIGHT));

	auto width = getWidth() - X_MARGIN * 2 - 10;
	auto y = CONTENT_Y;

	version_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	version_text_.setBounds(X_MARGIN, version_title_.getBottom() + 2, width, TEXT_HEIGHT);
	changelog_link_.setBounds(X_MARGIN + 5, version_text_.getBottom() + 4, width, HYPERLINK_HEIGHT);
	y = changelog_link_.getBottom() + SECTION_GAP;

	support_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	helpcenter_link_.setBounds(X_MARGIN + 5, support_title_.getBottom() + 4, width, HYPERLINK_HEIGHT);
	y = helpcenter_link_.getBottom() + SECTION_GAP;

	updates_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	auto_updates_toggle_.setBounds(X_MARGIN, updates_title_.getBottom() + 2, width, TOGGLE_BUTTON_HEIGHT);
	auto button_width = jmax(170, check_updates_button_.getBestWidthForHeight(BUTTON_HEIGHT) + 24);
	check_updates_button_.setBounds(X_MARGIN, auto_updates_toggle_.getBottom() + 6, button_width, BUTTON_HEIGHT);
	y = check_updates_button_.getBottom() + SECTION_GAP;

	donate_title_.setBounds(X_MARGIN, y, width, SECTION_TITLE_HEIGHT);
	donate_text_.setBounds(X_MARGIN, donate_title_.getBottom() + 2, width, TEXT_HEIGHT * 2);
	donate_button_.setBounds(X_MARGIN, donate_text_.getBottom() + 6, button_width, BUTTON_HEIGHT);
}

void FxSettingsDialog::AboutSettingsPane::paint(Graphics& g)
{
	g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));

    setText();

	SettingsPane::paint(g);
}

void FxSettingsDialog::AboutSettingsPane::setText()
{
    auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	for (auto* label : { &version_title_, &support_title_, &updates_title_, &donate_title_ })
	{
		label->setFont(theme.getNormalFont());
	}
	version_text_.setFont(theme.getSmallFont());
	donate_text_.setFont(theme.getSmallFont());

    version_title_.setText(TRANS("Version"), NotificationType::dontSendNotification);
    version_text_.setText(L"v" + JUCEApplication::getInstance()->getApplicationVersion(), NotificationType::dontSendNotification);
    changelog_link_.setButtonText(TRANS("Changelog"));

    support_title_.setText(TRANS("Support"), NotificationType::dontSendNotification);
    helpcenter_link_.setButtonText(TRANS("Help center"));

	updates_title_.setText(TRANS("Updates"), NotificationType::dontSendNotification);
	auto_updates_toggle_.setButtonText(TRANS("Automatic updates"));
	check_updates_button_.setButtonText(TRANS("Check for updates"));

	donate_title_.setText(TRANS("Support FxSound"), NotificationType::dontSendNotification);
	donate_text_.setText(TRANS("FxSound is free. Donations help keep it free and in development."), NotificationType::dontSendNotification);
	donate_button_.setButtonText(TRANS("Donate"));
}
