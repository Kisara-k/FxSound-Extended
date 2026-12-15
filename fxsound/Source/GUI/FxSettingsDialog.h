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
#include "FxWindow.h"
#include "FxHyperlink.h"
#include "FxController.h"
#include "FxModel.h"
#include "FxTheme.h"
#include "FxHotkeyLabel.h"
#include "FxLanguage.h"
#include "FxAudioSlider.h"
#include "FxBalanceSlider.h"
#include "FxOutputPreference.h"
#include "FxPresetNameEditor.h"

//==============================================================================
/*
	The settings panel (fork: toggled by the title bar's gear button).
	Pages: Presets, Audio, Appearance, General, About.
	The main window owns one instance. It is not modal: the main window stays usable while it is
	open. Attached (the default), it sits beside the main window with a small gap, on its right or on its left
	when the screen has no room, with the same height; it is a window owned by the main window, so
	Windows keeps it above, minimizes it and moves it with the main window. Detached, it is the same
	panel at the same height, but stays where it is put.
	It rebuilds its content when the theme mode or the language changes, so every control picks up
	the new colours and text.
*/

class FxSettingsDialog : public FxWindow, private AsyncUpdater
{
public:
	enum class Page { Presets = 0, Audio, Appearance, General, About, NumPages };

	// Shows the main window and opens its settings panel on the given page (tray menu, shortcuts).
	static void show(Page page = Page::Presets);

    explicit FxSettingsDialog(FxWindow& main_window);
    ~FxSettingsDialog();

	void open(Page page);
	void close();
	bool isOpen() const;

	// Follows the main window's height, and its position while attached. Call after it moves or resizes.
	void dock();

	bool isAttached() const { return attached_; }
	void setAttached(bool attached);

	std::function<void()> onOpenChanged;

	void closeButtonPressed() override;

	void paint(Graphics& g) override;

	bool keyPressed(const KeyPress& key) override;

private:
	static constexpr int SIDEBAR_WIDTH = 156;
	static constexpr int DOCK_GAP = 10; // Attached, it still reads as its own panel

	Component* getDragTarget() override;
	void lookAndFeelChanged() override;
	void handleAsyncUpdate() override;
	void setContentHeight(int height);

	class SettingsButton : public Button
	{
	public:
		SettingsButton(String button_name) : Button(button_name)
		{
			setMouseCursor(MouseCursor::PointingHandCursor);
		}
		~SettingsButton() = default;

		void setImage(const Drawable* image)
		{
			image_ = image->createCopy();
		}

		void paintButton(Graphics& g, bool highlighted, bool down) override;

	private:
		std::unique_ptr<Drawable> image_;
	};

	class SettingsPane : public Component
	{
	public:
		SettingsPane(String name);
		~SettingsPane() = default;

		// A pane that is as tall as the page area (its own list scrolls) instead of as tall as its content;
		// it is never shorter than getMinimumHeight().
		virtual bool fillsPageHeight() const { return false; }
		virtual int getMinimumHeight() const { return 0; }

	protected:
        void paint(Graphics& g) override;

		static constexpr int X_MARGIN = 20;
		static constexpr int Y_MARGIN = 8;
		static constexpr int TITLE_HEIGHT = 24;
		static constexpr int CONTENT_Y = 46;
		static constexpr int SECTION_TITLE_HEIGHT = 20;
		static constexpr int SECTION_GAP = 22;
		static constexpr int BUTTON_HEIGHT = 28;
		static constexpr int BUTTON_GAP = 8;
		static constexpr int TOGGLE_BUTTON_HEIGHT = 30;

		// Styling shared by the fork's pages.
		static void styleSectionTitle(Label& label);
		static void styleHint(Label& label);
		static void styleToggle(ToggleButton& toggle);
		static void stylePrimaryButton(TextButton& button);
		static void styleSecondaryButton(TextButton& button);
		static void styleTextEditor(TextEditor& editor);

        Label title_;

		String name_;
	};

	class PresetsSettingsPane : public SettingsPane, public FxModel::Listener, private ListBoxModel
	{
	public:
		PresetsSettingsPane();
		~PresetsSettingsPane();

		void resized() override;
		void paint(Graphics& g) override;

	private:
		static constexpr int ROW_HEIGHT = 26;
		static constexpr int LIST_ROWS = 6;

		void modelChanged(FxModel::Event model_event) override;

		int getNumRows() override;
		void paintListBoxItem(int row, Graphics& g, int width, int height, bool selected) override;
		void selectedRowsChanged(int last_row_selected) override;
		void deleteKeyPressed(int last_row_selected) override;
		void backgroundClicked(const MouseEvent&) override;
		String getNameForRow(int row) override;

		void refresh();
		void refreshListButtons();
		juce::Rectangle<float> getListCard() const { return list_.getBounds().toFloat().expanded(4.0f); }
		void setText();
		StringArray getSelectedNames(bool user_presets_only = false) const;
		void deleteSelected();
		void saveNewPreset();
		void renamePreset();
		bool isNewNameUsable(const String& name) const;

		Label list_title_;
		Label list_hint_;
		ListBox list_;
		TextButton hide_button_;
		TextButton show_button_;
		TextButton delete_button_;

		Label current_title_;
		TextButton overwrite_button_;
		TextButton undo_button_;
		TextEditor name_editor_;
		TextButton save_button_;
		TextButton rename_button_;
		Label name_error_;

		Label share_title_;
		TextButton import_button_;
		TextButton export_button_;
		TextButton reset_button_;
		FxHyperlink download_link_;

		Label power_hint_;

		PresetNameInputFilter name_filter_;
		Array<FxModel::Preset> presets_; // Snapshot shown in the list, in model order
	};

	class AudioSettingsPane : public SettingsPane
	{
	public:
		AudioSettingsPane();
		~AudioSettingsPane();

		void resized() override;
		void paint(Graphics& g) override;

		bool fillsPageHeight() const override { return true; }
		int getMinimumHeight() const override { return CONTENT_Y + SECTION_TITLE_HEIGHT + HINT_HEIGHT + 4 + MIN_LIST_HEIGHT + 10 + TOGGLE_BUTTON_HEIGHT + BOTTOM_MARGIN; }

	private:
		static constexpr int MIN_LIST_HEIGHT = 130; // About three rows, then the list scrolls
		static constexpr int BOTTOM_MARGIN = 16;
		static constexpr int HINT_HEIGHT = 48; // Three lines of hint text

		void setText();

		void visibilityChanged() override;

		Label output_preference_title_;
		Label output_preference_hint_;
		FxOutputPreference output_preference_;
		ToggleButton prioritize_new_output_toggle_;
	};

	// One round colour swatch in the Appearance page. The custom swatch shows the custom accent
	// when one is in use, otherwise a colour wheel, and opens the colour picker.
	class AccentSwatch : public Button
	{
	public:
		AccentSwatch(String name, Colour accent, bool custom = false);
		~AccentSwatch() = default;

		Colour getAccent() const { return accent_; }
		bool isCustom() const { return custom_; }
		bool isSelected() const;

	private:
		void paintButton(Graphics& g, bool highlighted, bool down) override;

		Colour accent_;
		bool custom_;
	};

	class AppearanceSettingsPane : public SettingsPane
	{
	public:
		AppearanceSettingsPane();
		~AppearanceSettingsPane() = default;

		void resized() override;
		void paint(Graphics& g) override;

	private:
		static constexpr int SWATCH_SIZE = 28;
		static constexpr int SWATCH_GAP = 9;
		static constexpr int THEME_BUTTON_WIDTH = 110;

		void setText();
		void showCustomPicker();
		void visibilityChanged() override; // Settings also changed from the tray menu

		Label theme_title_;
		TextButton dark_button_;
		TextButton light_button_;

		Label accent_title_;
		Label accent_hint_;
		OwnedArray<AccentSwatch> swatches_;

		Label window_title_;
		ToggleButton always_on_top_toggle_;
		ToggleButton attach_settings_toggle_;
	};

	class GeneralSettingsPane : public SettingsPane
	{
	public:
		GeneralSettingsPane();
		~GeneralSettingsPane();

		void resized() override;
		void paint(Graphics& g) override;

	private:
		static constexpr int LANGUAGE_SWITCH_Y = CONTENT_Y;
		static constexpr int HOTKEY_LABEL_X = X_MARGIN + 25;
		static constexpr int HOTKEY_LABEL_HEIGHT = 20;
		static constexpr int LANGUAGE_LABEL_HEIGHT = 24;
		static constexpr int LANGUAGE_LIST_WIDTH = 120;
		static constexpr int LANGUAGE_LIST_HEIGHT = 30;

        void setText();
		void onGpuRenderToggled();

        ToggleButton launch_toggle_;
        ToggleButton hide_help_tips_toggle_;
		ToggleButton hide_notifications_toggle_;
		ToggleButton gpu_render_toggle_;
		ToggleButton hotkeys_toggle_;
		OwnedArray<FxHotkeyLabel> hotkey_labels_;
		FxLanguage language_switch_;
	};

	class AboutSettingsPane : public SettingsPane
	{
	public:
		AboutSettingsPane();
		~AboutSettingsPane() = default;

		void resized() override;
		void paint(Graphics& g) override;

	private:
		static constexpr int TEXT_HEIGHT = 20;
		static constexpr int HYPERLINK_HEIGHT = 24;

        void setText();

		Label version_title_;
		Label version_text_;
		FxHyperlink changelog_link_;

		Label support_title_;
		FxHyperlink helpcenter_link_;

		Label updates_title_;
		ToggleButton auto_updates_toggle_;
		TextButton check_updates_button_;

		Label donate_title_;
		Label donate_text_;
		TextButton donate_button_;
	};

	// Sidebar of pages plus the open page, which scrolls when the panel is shorter than the page
	class SettingsComponent : public Component, public Button::Listener
	{
	public:
        static constexpr int WIDTH = 600;
        static constexpr int HEIGHT = 590; // Until it first takes the main window's height

		SettingsComponent(Page page);
        ~SettingsComponent() = default;

		Page getPage() const { return page_; }
		void showPage(Page page);

		void resized() override;

		void buttonClicked(Button* button) override;

	private:
		static constexpr int BUTTON_X = 12;
		static constexpr int BUTTON_Y = 10;
		static constexpr int BUTTON_WIDTH = SIDEBAR_WIDTH - 24;
		static constexpr int BUTTON_HEIGHT = 38;
		static constexpr int BUTTON_GAP = 4;

		void layoutPage();

		OwnedArray<SettingsButton> page_buttons_;
		OwnedArray<Component> panes_;
		Viewport page_viewport_;
		Page page_;
	};

	FxWindow& main_window_;
	bool attached_;
	std::unique_ptr<SettingsComponent> settings_content_;
	TooltipWindow tooltip_window_;

	// What the content was built for, to rebuild it only when the theme mode or language changes.
	FxThemeMode built_theme_mode_;
	String built_language_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxSettingsDialog)
};
