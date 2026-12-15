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
#include "FxMainWindow.h"
#include "FxController.h"
#include "FxSettingsDialog.h"

//==============================================================================
FxMainWindow::FxMainWindow() : power_button_(L"powerButton"), resize_button_(L"resizeButton", DrawableButton::ButtonStyle::ImageFitted), settings_button_(L"settingsButton", DrawableButton::ButtonStyle::ImageFitted), device_preset_button_(L"devicePresetsButton", DrawableButton::ButtonStyle::ImageFitted), minimize_button_(L"minimizeButton", DrawableButton::ButtonStyle::ImageFitted)
{
	setName("FxSound");
	setOpaque(false);
    enableShadow(false);

	setWantsKeyboardFocus(true);

	FxModel::getModel().addListener(this);

	power_button_.setPowerState(FxModel::getModel().getPowerState());

	power_button_.setMouseCursor(MouseCursor::PointingHandCursor);
	power_button_.setSize(BUTTON_WIDTH, BUTTON_WIDTH);
	power_button_.setImageWidth(BUTTON_WIDTH);
	power_button_.setHelpText(TRANS("Power Button"));
	power_button_.setWantsKeyboardFocus(true);
	power_button_.addListener(this);

	resize_button_.setMouseCursor(MouseCursor::PointingHandCursor);	
	resize_button_.setHelpText(TRANS("Resize Button"));
	resize_button_.setWantsKeyboardFocus(true);
	resize_button_.addListener(this);	

	settings_button_.setMouseCursor(MouseCursor::PointingHandCursor);
	settings_button_.setSize(BUTTON_WIDTH, BUTTON_WIDTH);
	settings_button_.setEdgeIndent(0); // DrawableButton insets its image by 3 px by default; the gear should fill the button like the power icon
	settings_button_.setColour(DrawableButton::backgroundOnColourId, Colours::transparentBlack); // Accent while settings is open, no fill
	settings_button_.setHelpText(TRANS("Settings"));
	settings_button_.setTooltip(TRANS("Settings"));
	settings_button_.setWantsKeyboardFocus(true);
	settings_button_.addListener(this);

	minimize_button_.setMouseCursor(MouseCursor::PointingHandCursor);
	minimize_button_.setSize(BUTTON_WIDTH + 2, BUTTON_WIDTH + 6);
	minimize_button_.setHelpText(TRANS("Minimize Button"));
	minimize_button_.setWantsKeyboardFocus(true);
	minimize_button_.addListener(this);

	help_bubble_.addToDesktop(0);
	FxController::getInstance().setRenderingEngine(help_bubble_);
	help_bubble_.setAlwaysOnTop(true);

	setLookAndFeel();

	addToolbarButton(&minimize_button_);
	addToolbarButton(&resize_button_);
	addToolbarButton(&power_button_);
	device_preset_button_.setMouseCursor(MouseCursor::PointingHandCursor);
	device_preset_button_.setSize(BUTTON_WIDTH, BUTTON_WIDTH);
	device_preset_button_.setEdgeIndent(0);
	device_preset_button_.setColour(DrawableButton::backgroundOnColourId, Colours::transparentBlack); // The look and feel fills toggled-on buttons
	device_preset_button_.setTitle(TRANS("Device presets"));
	device_preset_button_.setWantsKeyboardFocus(true);
	device_preset_button_.addListener(this);
	updateDevicePresetButton();
	addToolbarButton(&device_preset_button_);
	addToolbarButton(&settings_button_);

	// The title bar's lower edge is empty below its buttons: let the main panel start there
	setContentOverlap(4);
}

namespace
{
	// Chain link for the device presets toggle: two links joined when on, pulled apart with break
	// marks when off. Drawn along the diagonal in a fixed BUTTON_WIDTH frame, so both states scale alike.
	std::unique_ptr<Drawable> createLinkImage(bool on, Colour colour, float size)
	{
		auto to_frame = AffineTransform::rotation(-MathConstants<float>::pi / 4.0f).translated(size / 2.0f, size / 2.0f);
		// Joined (on) links are a little larger, so both states span about the same length
		auto link_length = on ? 10.4f : 8.6f;
		auto link_height = on ? 6.8f : 6.0f;
		auto offset = on ? 3.7f : 5.5f; // Off: a 2 px gap, ends kept inside the button

		Path links;
		links.addRoundedRectangle(-offset - link_length / 2.0f, -link_height / 2.0f, link_length, link_height, link_height / 2.0f);
		links.addRoundedRectangle(offset - link_length / 2.0f, -link_height / 2.0f, link_length, link_height, link_height / 2.0f);

		Path shape;
		PathStrokeType(1.7f, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath(shape, links, to_frame);
		if (!on)
		{
			Path marks, stroked_marks;
			marks.startNewSubPath(0.0f, -4.6f);
			marks.lineTo(0.0f, -6.8f);
			marks.startNewSubPath(0.0f, 4.6f);
			marks.lineTo(0.0f, 6.8f);
			PathStrokeType(1.4f, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath(stroked_marks, marks, to_frame);
			shape.addPath(stroked_marks);
		}

		auto path = std::make_unique<DrawablePath>();
		path->setPath(shape);
		path->setFill(colour);

		// Transparent frame: DrawableButton fits the union of the children, so this fixes the scale
		auto frame = std::make_unique<DrawableRectangle>();
		frame->setRectangle(Parallelogram<float>(juce::Rectangle<float>(0.0f, 0.0f, size, size)));
		frame->setFill(Colours::transparentBlack);
		frame->setStrokeThickness(0.0f);

		auto image = std::make_unique<DrawableComposite>();
		image->addChild(std::move(frame));
		image->addChild(std::move(path));
		return image;
	}
}

void FxMainWindow::updateDevicePresetButton()
{
	auto on = FxController::getInstance().isDevicePresetsEnabled();
	device_preset_button_.setToggleState(on, NotificationType::dontSendNotification);
	device_preset_button_.setTooltip(on ? TRANS("Device presets: on. Each output device keeps its own preset, and switching devices loads it. Click to turn off.")
		: TRANS("Device presets: off. Switching devices keeps the current preset. Click to turn on."));
}

FxMainWindow::~FxMainWindow()
{
	settings_dialog_.reset(); // Its window is owned by this one
	help_bubble_.removeFromDesktop();
	FxModel::getModel().removeListener(this);
}

void FxMainWindow::show()
{
	if (!isVisible())
	{
		setVisible(true);
	}

	addToDesktop(ComponentPeer::windowAppearsOnTaskbar);
	toFront(true);

	// Bring window to the top
	auto* peer = getPeer();
	if (peer)
	{
		HWND hwnd = (HWND)peer->getNativeHandle();
		if (IsIconic(hwnd)) // If minimized, restore first
			ShowWindow(hwnd, SW_RESTORE);

		SetForegroundWindow(hwnd); // Bring to front
		SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
	}
}

void FxMainWindow::showLiteView()
{
	setContent(&lite_view_);
    setResizeImage();
	setAlwaysOnTop(FxController::getInstance().isAlwaysOnTop());

	auto bounds = getBounds();
	auto pos = FxController::getInstance().getSystemTrayWindowPosition(bounds.getWidth(), bounds.getHeight());
	bounds.setPosition(pos);
	setBounds(bounds);
}

void FxMainWindow::showProView()
{
	pro_view_.onHeightChanged = [this]() {
		if (pro_view_.getParentComponent() == this)
		{
			setContent(&pro_view_); // Same content: refits the window to its new height
		}
	};

    pro_view_.update();
	setContent(&pro_view_);
    setResizeImage();
	setAlwaysOnTop(FxController::getInstance().isAlwaysOnTop());
	
	int x = 0;
	int y = 0;

	auto bounds = getBounds();
	auto desktop_bounds = Desktop::getInstance().getDisplays().getTotalBounds(true);

	FxController::getInstance().getWindowPosition(x, y);
	if (x == 0 && y == 0)
	{
		centreWithSize(getWidth(), getHeight());		
	}
	else 
	{
		bounds.setPosition(Point<int>(x, y));
		if (desktop_bounds.contains(bounds))
		{
			setBounds(bounds);
		}
		else
		{
			centreWithSize(getWidth(), getHeight());
		}
	}	
}

void FxMainWindow::update()
{
	pro_view_.update();
}

void FxMainWindow::startVisualizer()
{
    pro_view_.startVisualizer();
}

void FxMainWindow::pauseVisualizer()
{
    pro_view_.pauseVisualizer();
}

void FxMainWindow::setLookAndFeel()
{
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	// Gear from the bundled grey settings icon, recoloured like the other title bar buttons:
	// plain text colour normally, accent on hover.
	const Colour icon_grey(0xff7e7e7e);
	settings_image_ = Drawable::createFromImageData(BinaryData::settings_svg, BinaryData::settings_svgSize);
	settings_image_->replaceColour(icon_grey, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	settings_hover_image_ = Drawable::createFromImageData(BinaryData::settings_svg, BinaryData::settings_svgSize);
	settings_hover_image_->replaceColour(icon_grey, Colour(FXCOLOR(ImageButton)).withAlpha(1.0f));
	// Accent while the settings panel is open
	settings_button_.setImages(settings_image_.get(), settings_hover_image_.get(), settings_hover_image_.get(), nullptr,
		settings_hover_image_.get(), settings_hover_image_.get(), settings_hover_image_.get(), nullptr);

	// Device presets link: text colour when off, accent when on; brighter on hover like the gear
	const auto link_off = Colour(FXCOLOR(DefaultText)).withAlpha(0.8f);
	const auto link_on = Colour(FXCOLOR(ImageButton)).withAlpha(1.0f);
	link_off_image_ = createLinkImage(false, link_off, BUTTON_WIDTH);
	link_off_hover_image_ = createLinkImage(false, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f), BUTTON_WIDTH);
	link_on_image_ = createLinkImage(true, link_on, BUTTON_WIDTH);
	link_on_hover_image_ = createLinkImage(true, link_on.brighter(0.25f), BUTTON_WIDTH);
	device_preset_button_.setImages(link_off_image_.get(), link_off_hover_image_.get(), link_off_hover_image_.get(), nullptr,
		link_on_image_.get(), link_on_hover_image_.get(), link_on_hover_image_.get(), nullptr);

	minimize_image_ = Drawable::createFromImageData(FXIMAGE(MinimizeWindowButton), FXIMAGESIZE(MinimizeWindowButton));
	minimize_hover_image_ = Drawable::createFromImageData(FXIMAGE(MinimizeWindowButtonHover), FXIMAGESIZE(MinimizeWindowButtonHover));
	minimize_button_.setImages(minimize_image_.get(), minimize_hover_image_.get());

	help_bubble_.setColour(BubbleComponent::ColourIds::backgroundColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	help_bubble_.setColour(BubbleComponent::ColourIds::outlineColourId, theme.findColour(TextEditor::textColourId));

	pro_view_.setLookAndFeel();

	setResizeImage();
}

void FxMainWindow::setResizeImage()
{
	if (FxController::getInstance().getCurrentView() == ViewType::Pro)
	{
		resize_image_ = Drawable::createFromImageData(FXIMAGE(MinimizeButton), FXIMAGESIZE(MinimizeButton));
		resize_hover_image_ = Drawable::createFromImageData(FXIMAGE(MinimizeButtonHover), FXIMAGESIZE(MinimizeButtonHover));
		resize_button_.setSize(BUTTON_WIDTH+2, BUTTON_WIDTH+2);
	}
	else
	{
		resize_image_ = Drawable::createFromImageData(FXIMAGE(MaximizeButton), FXIMAGESIZE(MaximizeButton));
		resize_hover_image_ = Drawable::createFromImageData(FXIMAGE(MaximizeButtonHover), FXIMAGESIZE(MaximizeButtonHover));
		resize_button_.setSize(BUTTON_WIDTH, BUTTON_WIDTH); 	
	}

	resize_button_.setImages(resize_image_.get(), resize_hover_image_.get());
}

void FxMainWindow::setIcon(bool power, bool processing)
{
	HINSTANCE hInst = GetModuleHandle(NULL);
	HWND hWnd = (HWND)getWindowHandle();

	HICON curr_icon = (HICON)SendMessage(hWnd, WM_GETICON, ICON_SMALL, 0);
	HICON icon = NULL;

	if (power)
	{
		if (processing)
		{
			if (FxTheme::getThemeMode() == FxThemeMode::Dark)
				icon = LoadIcon(hInst, L"IDI_LOGO_RED");
			else
				icon = LoadIcon(hInst, L"IDI_LOGO_BLUE");
		}
		else
		{
			icon = LoadIcon(hInst, L"IDI_LOGO_WHITE");
		}
	}
	else
	{
		icon = LoadIcon(hInst, L"IDI_LOGO_GRAY");
	}

	if (icon != NULL)
	{
		SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
	}

	if (curr_icon != NULL)
	{
		DestroyIcon(curr_icon);
	}
}

void FxMainWindow::enablePowerButton(bool enable)
{
	if (power_button_.isEnabled() != enable)
	{
		power_button_.setEnabled(enable);

		if (!enable)
		{
			power_button_.setTooltip(TRANS("Audio enhancements are not available over Remote Desktop"));
		}
		else
		{
			power_button_.setTooltip("");
		}
	}
}

bool FxMainWindow::keyPressed(const KeyPress& key)
{
	if (key.getModifiers().isAltDown() && key.getKeyCode() == juce::KeyPress::returnKey)
	{
		toggleSettings();
		return true;
	}

	return Component::keyPressed(key);
}

void FxMainWindow::visibilityChanged()
{
	auto* peer = getPeer();
	if (peer)
	{
		HWND hwnd = (HWND)peer->getNativeHandle();
		LONG style = GetWindowLong(hwnd, GWL_STYLE);
		if ((style & WS_MINIMIZEBOX) == 0)
		{
			SetWindowLong(hwnd, GWL_STYLE, style | WS_MINIMIZEBOX);
		}
	}

	// Hidden to the tray: the settings panel goes with it
	if (!isVisible())
	{
		hideSettings();
	}
}

void FxMainWindow::showSettings(FxSettingsDialog::Page page)
{
	FxController::getInstance().setMenuClicked(true); // The first-run tip points here; stop showing it
	help_bubble_.setVisible(false);

	if (settings_dialog_ == nullptr)
	{
		settings_dialog_ = std::make_unique<FxSettingsDialog>(*this);
		settings_dialog_->onOpenChanged = [this]() {
			settings_button_.setToggleState(settings_dialog_ != nullptr && settings_dialog_->isOpen(), NotificationType::dontSendNotification);
		};
	}
	settings_dialog_->open(page);
}

void FxMainWindow::toggleSettings()
{
	if (settings_dialog_ != nullptr && settings_dialog_->isOpen())
		hideSettings();
	else
		showSettings();
}

void FxMainWindow::hideSettings()
{
	if (settings_dialog_ != nullptr)
		settings_dialog_->close();
}

void FxMainWindow::buttonClicked(Button* button)
{
	if (button == &power_button_)
	{
		auto power_state = !FxModel::getModel().getPowerState();

		FxController::getInstance().setPowerState(power_state);

		power_button_.setPowerState(FxModel::getModel().getPowerState());

		repaint();
	}
	else if (button == &settings_button_)
	{
		toggleSettings();
	}
	else if (button == &device_preset_button_)
	{
		auto& controller = FxController::getInstance();
		controller.setDevicePresetsEnabled(!controller.isDevicePresetsEnabled());
		updateDevicePresetButton();
	}
	else if (button == &resize_button_)
	{
		FxController::getInstance().switchView();
		setResizeImage();
	}
	else if (button == &minimize_button_)
	{
		if (isOnDesktop())
		{
			ShowWindow((HWND)getWindowHandle(), SW_MINIMIZE);
		}
	}
}

void FxMainWindow::mouseEnter(const MouseEvent&)
{
	if (settings_button_.isMouseOver(true) && !FxModel::getModel().isMenuClicked())
	{
		auto& theme = dynamic_cast<FxTheme&>(getLookAndFeel());

		AttributedString text(TRANS("Click here to manage presets and change settings, theme and accent colour."));
		text.setColour(theme.findColour(TextEditor::textColourId));
		text.setJustification(Justification::centred);
		text.setFont(theme.getSmallFont());

		help_bubble_.showAt(&settings_button_, text, 0, true, false);
	}
}

void FxMainWindow::modelChanged(FxModel::Event)
{
	power_button_.setPowerState(FxModel::getModel().getPowerState());
}

void FxMainWindow::userTriedToCloseWindow()
{
	FxController::getInstance().hideMainWindow();
}

void FxMainWindow::closeButtonPressed()
{
	FxController::getInstance().hideMainWindow();
}

void FxMainWindow::moved()
{
	if (FxController::getInstance().getCurrentView() == ViewType::Pro)
	{
		auto bounds = getBounds();
		auto desktop_bounds = Desktop::getInstance().getDisplays().getTotalBounds(true);
		if (desktop_bounds.contains(bounds))
		{
			// Save window position only if the whole window is visible on the desktop
			FxController::getInstance().saveWindowPosition(bounds.getX(), bounds.getY());
		}		
	}

	if (settings_dialog_ != nullptr)
		settings_dialog_->dock();
}

void FxMainWindow::resized()
{
	FxWindow::resized();

	// The Pro view's height follows its grids, and the Lite view is smaller: the panel follows
	if (settings_dialog_ != nullptr)
		settings_dialog_->dock();
}

void FxMainWindow::lookAndFeelChanged()
{
	setLookAndFeel();
	repaint();
}