/*
FxSound
Copyright (C) 2026  FxSound LLC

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

#include "FxController.h"
#include "FxOutputPreference.h"

namespace
{
    // Nickname entry shown in a call-out next to a device row. Saving an empty name removes the nickname.
    class NicknamePrompt : public Component
    {
    public:
        NicknamePrompt(const String& device_name, const String& current_alias, std::function<void(const String&)> on_submit)
            : current_alias_(current_alias), on_submit_(std::move(on_submit))
        {
            auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

            title_.setText(TRANS("Device nickname"), NotificationType::dontSendNotification);
            title_.setFont(theme.getNormalFont());
            title_.setColour(Label::textColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
            addAndMakeVisible(title_);

            editor_.setFont(theme.getNormalFont());
            editor_.setIndents(8, 6);
            editor_.setInputRestrictions(64);
            editor_.setColour(TextEditor::backgroundColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
            editor_.setColour(TextEditor::outlineColourId, Colour(FXCOLOR(MenuBackground)).withAlpha(1.0f));
            editor_.setColour(TextEditor::focusedOutlineColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
            editor_.setTextToShowWhenEmpty(device_name, Colour(FXCOLOR(HintText)).withAlpha(1.0f));
            editor_.setText(current_alias, false);
            editor_.selectAll();
            editor_.onTextChange = [this]() { validate(); };
            editor_.onReturnKey = [this]() { submit(); };
            editor_.onEscapeKey = [this]() { close(); };
            addAndMakeVisible(editor_);

            save_.setButtonText(TRANS("Save"));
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
            setSize(300, 112);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced(12, 10);
            title_.setBounds(area.removeFromTop(22));
            area.removeFromTop(4);
            editor_.setBounds(area.removeFromTop(30));
            area.removeFromTop(8);
            auto buttons = area.removeFromTop(28);
            save_.setBounds(buttons.removeFromRight(90));
            buttons.removeFromRight(8);
            cancel_.setBounds(buttons.removeFromRight(90));
        }

        void parentHierarchyChanged() override
        {
            if (isShowing())
                editor_.grabKeyboardFocus();
        }

    private:
        String getAlias() const { return editor_.getText().trim(); }

        void validate()
        {
            auto changed = getAlias() != current_alias_;
            save_.setEnabled(changed);
            save_.setAlpha(changed ? 1.0f : 0.45f);
        }

        void submit()
        {
            if (!save_.isEnabled())
                return;
            auto alias = getAlias();
            auto callback = on_submit_;
            close();
            callback(alias);
        }

        void close()
        {
            if (auto* box = findParentComponentOfClass<CallOutBox>())
                box->dismiss();
        }

        String current_alias_;
        std::function<void(const String&)> on_submit_;
        Label title_;
        TextEditor editor_;
        TextButton save_;
        TextButton cancel_;
    };

    int textWidth(const Font& font, const String& text)
    {
#if JUCE_MAJOR_VERSION >= 8
        return static_cast<int>(std::ceil(GlyphArrangement::getStringWidth(font, text)));
#else
        return font.getStringWidth(text);
#endif
    }
}

//==============================================================================
FxOutputPreferenceListModel::FxOutputPreferenceListModel()
{
    // Device changes are reported from an audio thread: onModelChanged only schedules work for the
    // message thread (FxOutputPreference triggers an AsyncUpdater, which is thread safe).
    DeviceConfig::onDeviceConfigsUpdate = [this]() {
        if (onModelChanged)
            onModelChanged();
    };

    FxModel::getModel().addListener(this);

    reload();
}

FxOutputPreferenceListModel::~FxOutputPreferenceListModel()
{
    DeviceConfig::onDeviceConfigsUpdate = nullptr;

    FxModel::getModel().removeListener(this);
}

void FxOutputPreferenceListModel::reload()
{
    device_configs_ = FxController::getInstance().getDeviceConfigs();
}

void FxOutputPreferenceListModel::moveRow(int from, int to)
{
    if (from < 0 || from >= device_configs_.size() || to < 0 || to >= device_configs_.size() || from == to)
        return;

    device_configs_.move(from, to);
    persist();
}

void FxOutputPreferenceListModel::deleteRow(int index)
{
    if (index < 0 || index >= device_configs_.size())
        return;

    device_configs_.remove(index);
    persist();

    if (onModelChanged)
        onModelChanged();
}

void FxOutputPreferenceListModel::modelChanged(FxModel::Event event)
{
    if (event == FxModel::Event::OutputListUpdated || event == FxModel::Event::PresetListUpdated)
    {
        if (onModelChanged)
            onModelChanged();
    }
}

void FxOutputPreferenceListModel::updateDeviceConfig(const DeviceConfig& device_config)
{
    for (auto i = 0; i < device_configs_.size(); i++)
    {
        if (device_configs_[i].device_name == device_config.device_name)
        {
            device_configs_.getReference(i).preset = device_config.preset;
            break;
        }
    }

    persist();
}

void FxOutputPreferenceListModel::persist()
{
    FxController::getInstance().saveDeviceConfigs(device_configs_);
}

//==============================================================================
FxOutputDeviceRow::FxOutputDeviceRow(FxOutputPreference& owner) : owner_(owner), remove_button_("remove", DrawableButton::ImageFitted)
{
    setMouseCursor(MouseCursor::DraggingHandCursor);
    setRepaintsOnMouseActivity(true);

    remove_image_ = Drawable::createFromImageData(FXIMAGE(RemoveButton), FXIMAGESIZE(RemoveButton));
    remove_button_.setMouseCursor(MouseCursor::PointingHandCursor);
    remove_button_.setImages(remove_image_.get(), remove_image_.get());
    remove_button_.setTooltip(TRANS("Remove this device from the list"));
    remove_button_.setWantsKeyboardFocus(true);
    remove_button_.onClick = [this]() {
        owner_.getModel().deleteRow(index_);
    };

    // Theme colours: a filled box without an outline
    preset_list_.setWantsKeyboardFocus(true);
    preset_list_.setJustificationType(Justification::centredLeft);
    preset_list_.setTextWhenNothingSelected(TRANS("Select preset"));
    preset_list_.onChange = [this]() {
        auto index = preset_list_.getSelectedItemIndex();
        if (index >= 0)
        {
            auto preset = preset_list_.getItemText(index);
            device_config_.preset = preset;
            owner_.getModel().updateDeviceConfig(device_config_);
            if (device_config_.device_name == FxController::getInstance().getOutputName())
            {
                FxController::getInstance().setPreset(preset);
            }
        }
    };

    addAndMakeVisible(preset_list_);
    addChildComponent(remove_button_);
}

void FxOutputDeviceRow::update(int index, bool selected, const DeviceConfig& device_config)
{
    index_ = index;
    selected_ = selected;
    device_config_ = device_config;

    auto& controller = FxController::getInstance();
    connected_ = controller.isOutputDeviceConnected(device_config.device_name);
    // The name may be shortened to one line
    setTooltip(device_config.alias.isNotEmpty() ? device_config.alias + " (" + device_config.device_name + ")" : device_config.device_name);
    remove_button_.setVisible(!controller.isOutputDevicePresent(device_config.device_name));
    setTitle(device_config.getDisplayName());

    refreshPresetItems();
    int selected_id = 0;
    for (auto i = 0; i < preset_list_.getNumItems(); i++)
    {
        if (preset_list_.getItemText(i) == device_config.preset)
        {
            selected_id = preset_list_.getItemId(i);
            break;
        }
    }
    // Always set (even id 0, which clears the selection): the row may have shown another device
    preset_list_.setSelectedId(selected_id, NotificationType::dontSendNotification);

    resized();
    repaint();
}

void FxOutputDeviceRow::refreshPresetItems()
{
    auto& model = FxModel::getModel();
    StringArray names;
    for (auto i = 0; i < model.getPresetCount(); i++)
        names.add(model.getPreset(i).name);

    StringArray current;
    for (auto i = 0; i < preset_list_.getNumItems(); i++)
        current.add(preset_list_.getItemText(i));

    if (names != current) // Presets were added, renamed or deleted
    {
        preset_list_.clear(NotificationType::dontSendNotification);
        for (auto i = 0; i < names.size(); i++)
            preset_list_.addItem(names[i], i + 1);
    }
}

void FxOutputDeviceRow::setLifted(bool lifted)
{
    if (lifted_ != lifted)
    {
        lifted_ = lifted;
        repaint();
    }
}

void FxOutputDeviceRow::resized()
{
    auto right = getWidth() - MARGIN;
    if (remove_button_.isVisible())
    {
        remove_button_.setBounds(right - BUTTON_WIDTH, (getHeight() - BUTTON_WIDTH) / 2, BUTTON_WIDTH, BUTTON_WIDTH);
        right = remove_button_.getX() - 6;
    }

    preset_list_.setBounds(right - PRESET_LIST_WIDTH, 6, PRESET_LIST_WIDTH, getHeight() - 12);
    name_area_ = juce::Rectangle<int>(GRIP_WIDTH, 0, jmax(0, preset_list_.getX() - 8 - GRIP_WIDTH), getHeight());
}

void FxOutputDeviceRow::paint(Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto accent = Colour(FXCOLOR(ImageButton)).withAlpha(1.0f);
    auto hover = isMouseOver(true);

    g.setColour(Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
    g.fillRoundedRectangle(bounds, 8.0f);
    if (lifted_ || selected_)
    {
        g.setColour(accent.withAlpha(lifted_ ? 0.2f : 0.13f));
        g.fillRoundedRectangle(bounds, 8.0f);
    }
    else if (hover)
    {
        g.setColour(Colour(FXCOLOR(HighlightedText)).withAlpha(0.04f));
        g.fillRoundedRectangle(bounds, 8.0f);
    }

    // Name on one line, shortened with an ellipsis; dimmed while the device is not connected.
    // With a nickname, the real name sits beneath it in small text.
    auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());
    auto name_font = theme.getNormalFont().withHeight(14.0f);
    auto prefix = String::formatted("%d. ", index_ + 1);
    g.setFont(name_font);
    g.setColour(Colour(FXCOLOR(HighlightedText)).withAlpha(connected_ ? 1.0f : 0.5f));
    if (device_config_.alias.isEmpty())
    {
        g.drawText(prefix + device_config_.device_name, name_area_, Justification::centredLeft, true);
    }
    else
    {
        auto top = name_area_.withTrimmedTop(4).withHeight(19);
        g.drawText(prefix + device_config_.alias, top, Justification::centredLeft, true);

        auto indent = textWidth(name_font, prefix);
        auto bottom = name_area_.withTrimmedTop(22).withHeight(14).withTrimmedLeft(indent);
        g.setFont(theme.getSmallFont());
        g.setColour(Colour(FXCOLOR(DefaultText)).withAlpha(connected_ ? 0.9f : 0.5f));
        g.drawText(device_config_.device_name, bottom, Justification::centredLeft, true);
    }

    // Grip: two columns of three dots
    g.setColour(Colour(FXCOLOR(DefaultText)).withAlpha(hover || lifted_ ? 0.9f : 0.5f));
    auto centre_y = bounds.getCentreY();
    for (auto column : { 9.5f, 14.5f })
    {
        for (auto row : { -5.0f, 0.0f, 5.0f })
        {
            g.fillEllipse(column - 1.3f, centre_y + row - 1.3f, 2.6f, 2.6f);
        }
    }
}

void FxOutputDeviceRow::mouseDown(const MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showMenu();
    else
        owner_.rowPressed(*this, e);
}

void FxOutputDeviceRow::showMenu()
{
    Component::SafePointer<FxOutputDeviceRow> safe_this(this);
    auto device_name = device_config_.device_name;
    auto has_alias = device_config_.alias.isNotEmpty();

    PopupMenu menu;
    menu.addItem(has_alias ? TRANS("Edit nickname...") : TRANS("Set nickname..."), [safe_this]() {
        if (safe_this != nullptr)
            safe_this->promptNickname();
    });
    if (has_alias)
    {
        menu.addItem(TRANS("Remove nickname"), [device_name]() {
            FxController::getInstance().setOutputAlias(device_name, {});
        });
    }
    menu.showMenuAsync(PopupMenu::Options());
}

void FxOutputDeviceRow::promptNickname()
{
    auto* host = getTopLevelComponent();
    if (host == nullptr)
        return;

    auto device_name = device_config_.device_name;
    auto prompt = std::make_unique<NicknamePrompt>(device_name, device_config_.alias, [device_name](const String& alias) {
        FxController::getInstance().setOutputAlias(device_name, alias);
    });
    CallOutBox::launchAsynchronously(std::move(prompt), host->getLocalArea(this, getLocalBounds()), host);
}

void FxOutputDeviceRow::mouseDrag(const MouseEvent& e)
{
    owner_.rowDragged(*this, e);
}

void FxOutputDeviceRow::mouseUp(const MouseEvent&)
{
    owner_.rowReleased(*this);
}

//==============================================================================
void FxOutputPreference::Rows::paint(Graphics& g)
{
    // Shadow under the lifted row
    if (auto* row = owner_.drag_row_; row != nullptr && (owner_.dragging_ || owner_.isTimerRunning()))
    {
        Path shape;
        shape.addRoundedRectangle(row->getBounds().toFloat(), 8.0f);
        DropShadow(Colours::black.withAlpha(0.35f), 12, { 0, 3 }).drawForPath(g, shape);
    }
}

FxOutputPreference::FxOutputPreference() : rows_component_(*this)
{
    model_.onModelChanged = [this]() { triggerAsyncUpdate(); };

    viewport_.setViewedComponent(&rows_component_, false);
    viewport_.setScrollBarsShown(true, false);
    viewport_.setScrollBarThickness(6);
    viewport_.setScrollOnDragMode(Viewport::ScrollOnDragMode::never); // Dragging reorders
    addAndMakeVisible(viewport_);

    setWantsKeyboardFocus(true);
    setTitle(TRANS("Output Device Preference"));

    syncRows();
}

FxOutputPreference::~FxOutputPreference()
{
    stopTimer();
    model_.onModelChanged = nullptr;
    cancelPendingUpdate();
}

void FxOutputPreference::update()
{
    if (dragging_)
    {
        pending_sync_ = true;
        return;
    }

    model_.reload();
    syncRows();
}

void FxOutputPreference::handleAsyncUpdate()
{
    update();
}

void FxOutputPreference::syncRows()
{
    auto count = model_.getNumRows();
    if (drag_row_ != nullptr && rows_.indexOf(drag_row_) >= count)
        drag_row_ = nullptr;

    while (rows_.size() < count)
        rows_component_.addAndMakeVisible(rows_.add(new FxOutputDeviceRow(*this)));
    while (rows_.size() > count)
        rows_.removeLast();

    if (selected_ >= count)
        selected_ = -1;

    for (auto i = 0; i < count; i++)
        rows_[i]->update(i, i == selected_, model_.getConfig(i));

    layoutRows(false);
}

float FxOutputPreference::targetY(int index) const
{
    if (!dragging_)
        return (float)(index * PITCH);

    // The other rows close the dragged row's old place and open one where it would land
    auto slot = index > drag_from_ ? index - 1 : index;
    if (slot >= drag_to_)
        slot++;
    return (float)(slot * PITCH);
}

void FxOutputPreference::layoutRows(bool animate)
{
    auto count = rows_.size();
    auto height = jmax(0, count * PITCH - ROW_GAP);
    auto width = viewport_.getWidth() - (height > viewport_.getHeight() ? 10 : 0);
    rows_component_.setSize(width, height);

    for (auto i = 0; i < count; i++)
    {
        auto* row = rows_[i];
        if (row == drag_row_ && dragging_)
            continue;
        if (!animate)
            row->current_y = targetY(i);
        row->setBounds(0, roundToInt(row->current_y), width, ROW_HEIGHT);
    }

    if (animate)
        startTimerHz(60);
}

void FxOutputPreference::select(int index)
{
    selected_ = index;
    for (auto i = 0; i < rows_.size(); i++)
        rows_[i]->update(i, i == selected_, model_.getConfig(i));

    if (index >= 0 && index < rows_.size())
    {
        // Keep the selected row in view
        auto top = index * PITCH;
        auto view = viewport_.getViewPositionY();
        if (top < view)
            viewport_.setViewPosition(0, top);
        else if (top + ROW_HEIGHT > view + viewport_.getHeight())
            viewport_.setViewPosition(0, top + ROW_HEIGHT - viewport_.getHeight());
    }
}

void FxOutputPreference::moveRow(int from, int to)
{
    if (from < 0 || from >= rows_.size() || to < 0 || to >= rows_.size() || from == to)
        return;

    model_.moveRow(from, to);
    rows_.move(from, to);
    select(to);
    layoutRows(true); // The rows glide to their new places from where they are
}

void FxOutputPreference::rowPressed(FxOutputDeviceRow& row, const MouseEvent& e)
{
    grabKeyboardFocus();
    select(row.getIndex());

    drag_row_ = &row;
    dragging_ = false;
    drag_cancelled_ = false;
    last_mouse_screen_ = e.getScreenPosition();
    drag_grab_y_ = (float)e.getEventRelativeTo(&row).getPosition().y;
}

void FxOutputPreference::rowDragged(FxOutputDeviceRow& row, const MouseEvent& e)
{
    if (&row != drag_row_ || drag_cancelled_)
        return;

    if (!dragging_)
    {
        if (e.getDistanceFromDragStart() < DRAG_THRESHOLD)
            return;

        dragging_ = true;
        drag_from_ = drag_to_ = rows_.indexOf(&row);
        row.setLifted(true);
        row.toFront(false);
        startTimerHz(60);
    }

    last_mouse_screen_ = e.getScreenPosition();
    updateDragPosition();
}

void FxOutputPreference::rowReleased(FxOutputDeviceRow& row)
{
    if (&row != drag_row_)
        return;

    if (dragging_)
        endDrag(false);
    else if (!isTimerRunning())
        drag_row_ = nullptr;
}

void FxOutputPreference::updateDragPosition()
{
    if (drag_row_ == nullptr)
        return;

    auto position = rows_component_.getLocalPoint(nullptr, last_mouse_screen_);
    auto max_y = (float)((rows_.size() - 1) * PITCH);
    auto y = jlimit(0.0f, jmax(0.0f, max_y), (float)position.y - drag_grab_y_);
    drag_row_->current_y = y;
    drag_row_->setTopLeftPosition(0, roundToInt(y));

    // It lands where its middle is
    auto to = jlimit(0, rows_.size() - 1, roundToInt(y / (float)PITCH));
    if (to != drag_to_)
    {
        drag_to_ = to;
        startTimerHz(60);
    }
    rows_component_.repaint();
}

void FxOutputPreference::endDrag(bool cancel)
{
    auto from = drag_from_;
    auto to = cancel ? drag_from_ : drag_to_;
    dragging_ = false;
    drag_cancelled_ = cancel;

    if (to != from)
    {
        model_.moveRow(from, to);
        rows_.move(from, to);
        select(to);
    }

    // The released row glides into its slot; the timer settles it and drops the shadow
    startTimerHz(60);

    if (pending_sync_)
    {
        pending_sync_ = false;
        update();
    }
}

void FxOutputPreference::timerCallback()
{
    if (dragging_)
    {
        // Scroll when the dragged row is held near the top or bottom edge
        auto in_viewport = viewport_.getLocalPoint(nullptr, last_mouse_screen_);
        if (viewport_.autoScroll(in_viewport.x, in_viewport.y, 24, 6))
            updateDragPosition();
    }

    auto moving = false;
    for (auto i = 0; i < rows_.size(); i++)
    {
        auto* row = rows_[i];
        if (row == drag_row_ && dragging_)
            continue;

        auto target = targetY(i);
        auto distance = target - row->current_y;
        if (std::abs(distance) > 0.5f)
        {
            row->current_y += distance * 0.3f; // Eases out over about 150 ms
            moving = true;
        }
        else
        {
            row->current_y = target;
        }
        row->setTopLeftPosition(0, roundToInt(row->current_y));
    }

    if (!moving && !dragging_)
    {
        stopTimer();
        if (drag_row_ != nullptr)
        {
            drag_row_->setLifted(false);
            if (!drag_row_->isMouseButtonDown())
                drag_row_ = nullptr;
        }
    }
    rows_component_.repaint();
}

bool FxOutputPreference::keyPressed(const KeyPress& key)
{
    if (key == KeyPress::escapeKey && dragging_)
    {
        endDrag(true);
        return true;
    }

    if (selected_ < 0 || dragging_)
        return false;

    if (key == KeyPress::F2Key && selected_ < rows_.size())
    {
        rows_[selected_]->promptNickname();
        return true;
    }

    if (key == KeyPress(KeyPress::upKey, ModifierKeys::shiftModifier, 0))
    {
        moveRow(selected_, selected_ - 1);
        return true;
    }
    if (key == KeyPress(KeyPress::downKey, ModifierKeys::shiftModifier, 0))
    {
        moveRow(selected_, selected_ + 1);
        return true;
    }
    if (key == KeyPress::upKey && selected_ > 0)
    {
        select(selected_ - 1);
        return true;
    }
    if (key == KeyPress::downKey && selected_ < rows_.size() - 1)
    {
        select(selected_ + 1);
        return true;
    }

    return false;
}

void FxOutputPreference::resized()
{
    viewport_.setBounds(getLocalBounds());
    layoutRows(false);
}
