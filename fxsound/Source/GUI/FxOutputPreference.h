/*
FxSound
Copyright (C) 2026  FxSound LLC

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

#pragma once

#include <JuceHeader.h>

class FxOutputPreference;

// The saved output device order and per-device presets (setting "device_configs")
class FxOutputPreferenceListModel : public FxModel::Listener
{
public:
    FxOutputPreferenceListModel();
    ~FxOutputPreferenceListModel();

    int getNumRows() const { return device_configs_.size(); }
    const DeviceConfig& getConfig(int index) const { return device_configs_.getReference(index); }

    void reload();
    void moveRow(int from, int to);
    void deleteRow(int index);
    void updateDeviceConfig(const DeviceConfig& device_config);

    void modelChanged(FxModel::Event event) override;

    // Called on the message thread when the configs or the preset list change
    std::function<void()> onModelChanged;

private:
    void persist();

    juce::Array<DeviceConfig> device_configs_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxOutputPreferenceListModel)
};

// One device: drag handle, name (its nickname with the real name beneath, when it has one), its preset
// and, for a device no longer present, a remove button.
// The whole row is a drag handle except the preset list and the remove button.
class FxOutputDeviceRow : public Component, public SettableTooltipClient
{
public:
    explicit FxOutputDeviceRow(FxOutputPreference& owner);
    void update(int index, bool selected, const DeviceConfig& device_config);

    int getIndex() const { return index_; }
    void setLifted(bool lifted);
    void promptNickname(); // Call-out to set, edit or clear the device's nickname
    void showMenu();       // Right-click menu: set, edit or remove the nickname

    float current_y = 0.0f; // Animated position in the list

private:
    static constexpr int BUTTON_WIDTH = 18;
    static constexpr int MARGIN = 8;
    static constexpr int GRIP_WIDTH = 22;
    static constexpr int PRESET_LIST_WIDTH = 150;

    void paint(Graphics& g) override;
    void resized() override;
    void mouseEnter(const MouseEvent&) override { repaint(); }
    void mouseExit(const MouseEvent&) override { repaint(); }
    void mouseDown(const MouseEvent& e) override;
    void mouseDrag(const MouseEvent& e) override;
    void mouseUp(const MouseEvent& e) override;
    void refreshPresetItems();

    FxOutputPreference& owner_;

    std::unique_ptr<Drawable> remove_image_;
    DrawableButton remove_button_;
    ComboBox preset_list_;

    int index_ = -1;
    bool selected_ = false;
    bool lifted_ = false;
    bool connected_ = true;
    juce::Rectangle<int> name_area_;
    DeviceConfig device_config_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxOutputDeviceRow)
};

// Output device priority list. Rows are reordered by dragging: the dragged row follows the pointer
// and the others slide aside as it passes them (a 5 px threshold keeps clicks as clicks); the order
// is saved on release and Esc cancels. Shift+Up and Shift+Down move the selected row; F2 edits its nickname.
class FxOutputPreference : public Component, private Timer, private AsyncUpdater
{
public:
    FxOutputPreference();
    ~FxOutputPreference();

    void update();

    // From the rows
    void rowPressed(FxOutputDeviceRow& row, const MouseEvent& e);
    void rowDragged(FxOutputDeviceRow& row, const MouseEvent& e);
    void rowReleased(FxOutputDeviceRow& row);
    FxOutputPreferenceListModel& getModel() { return model_; }

private:
    static constexpr int ROW_HEIGHT = 40;
    static constexpr int ROW_GAP = 6;
    static constexpr int PITCH = ROW_HEIGHT + ROW_GAP;
    static constexpr int DRAG_THRESHOLD = 5;

    // Paints the lifted row's shadow beneath the rows
    class Rows : public Component
    {
    public:
        explicit Rows(FxOutputPreference& owner) : owner_(owner) {}
        void paint(Graphics& g) override;
    private:
        FxOutputPreference& owner_;
    };

    void resized() override;
    bool keyPressed(const KeyPress& key) override;
    void timerCallback() override;
    void handleAsyncUpdate() override;

    void syncRows();
    void moveRow(int from, int to);
    float targetY(int index) const;
    void updateDragPosition();
    void endDrag(bool cancel);
    void select(int index);
    void layoutRows(bool animate);

    Rows rows_component_;
    Viewport viewport_; // Destroyed first: it shows rows_component_
    OwnedArray<FxOutputDeviceRow> rows_; // In list order
    FxOutputPreferenceListModel model_;

    int selected_ = -1;
    FxOutputDeviceRow* drag_row_ = nullptr;
    bool dragging_ = false;
    int drag_from_ = -1;
    int drag_to_ = -1;
    float drag_grab_y_ = 0.0f; // Where the row was grabbed, from its top
    Point<int> last_mouse_screen_;
    bool pending_sync_ = false;
    bool drag_cancelled_ = false; // Esc pressed: ignore the rest of this mouse drag

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxOutputPreference)
};
