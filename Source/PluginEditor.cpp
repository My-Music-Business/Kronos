/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <JuceHeader.h>
#include "AboutComponent.h"
#include "BackupComponent.h"
#include "RestoreComponent.h"
#if KRONOS_BETA_DIAGNOSTICS
 #include "Beta/KronosBetaSheet.h"
#endif

namespace
{
constexpr int baseWidth = 600, baseHeight = 450;
constexpr int ambientFrameRate = 30, restingFrameRate = 1;
}

//==============================================================================
KronosAudioProcessorEditor::KronosAudioProcessorEditor (KronosAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), sessions (p)
{
    customLookAndFeel.setDarkMode(audioProcessor.isDarkMode());
    setLookAndFeel(&customLookAndFeel);

    setOpaque(true);
    setResizable(true, true); // First true enables resizing, second true enables fixed aspect ratio
    setResizeLimits(400, 300, 1200, 900); // Min and max sizes
    getConstrainer()->setFixedAspectRatio(static_cast<double>(baseWidth) / baseHeight);

    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    addAndMakeVisible(content);

    content.addAndMakeVisible(background);
    content.addAndMakeVisible(header);
    content.addAndMakeVisible(readout);
    content.addAndMakeVisible(sessions);
    content.addChildComponent(menuDismiss);
    content.addChildComponent(menu);
    content.addChildComponent(sheetHost);

    content.setBounds(0, 0, baseWidth, baseHeight);
    background.setBounds(content.getLocalBounds());
    header.setBounds(16, 10, 568, 36);
    readout.setBounds(16, 56, 568, 188);
    sessions.setBounds(16, 256, 568, 178);
    menuDismiss.setBounds(content.getLocalBounds());
    menu.setBounds(baseWidth - 16 - 176, 48, 176, 166 + MenuPanel::extraHeight);
    sheetHost.setBounds(content.getLocalBounds());

    readout.dial.playButton.onActivated = [this]
    {
        if (audioProcessor.isTracking())
            audioProcessor.stopTracking();
        else
            audioProcessor.startTracking();

        refreshNow();
    };

    header.themeButton.onActivated = [this] { audioProcessor.chooseDarkMode(!audioProcessor.isDarkMode()); };
    header.menuButton.onActivated = [this] { setMenuOpen(!menu.isVisible()); };

    using TrackingMode = KronosAudioProcessor::TrackingMode;
    menu.manualButton.onActivated = [this] { audioProcessor.setTrackingMode(TrackingMode::Manual); };
    menu.autoButton.onActivated = [this] { audioProcessor.setTrackingMode(TrackingMode::Auto); };
    menu.backupItem.onActivated = [this] { openSheet(Sheet::backup); };
    menu.restoreItem.onActivated = [this] { openSheet(Sheet::restore); };
    menu.aboutItem.onActivated = [this] { openSheet(Sheet::about); };
   #if KRONOS_BETA_DIAGNOSTICS
    menu.reportItem.onActivated = [this] { openSheet(Sheet::report); };
   #endif
    menu.onDismiss = [this]
    {
        setMenuOpen(false);

        if (menuOpenedByKeyboard)
            header.menuButton.grabKeyboardFocus();
    };
    menuDismiss.onDismiss = [this] { setMenuOpen(false); };

    sheetHost.onClosed = [this]
    {
        refreshNow();

        // A mouse user keeps their host's keyboard focus, so Space stays with the transport
        if (menuOpenedByKeyboard)
            header.menuButton.grabKeyboardFocus();
    };

    using SortMode = KronosAudioProcessor::DateSortMode;
    sessions.recentButton.onActivated = [this] { audioProcessor.setDateSortMode(SortMode::MostRecent); };
    sessions.longestButton.onActivated = [this] { audioProcessor.setDateSortMode(SortMode::MostTime); };

    themeFade.jumpTo(0.0f);
    themeFade.onChange = [this]
    {
        if (themeFade.get() <= 0.0f)
            themeFadeImage = {};

        repaint();
    };

    header.setDark(audioProcessor.isDarkMode());
    menu.setAutoMode(audioProcessor.getTrackingMode() == TrackingMode::Auto);
    wasTracking = audioProcessor.isTracking();
    wasCounting = audioProcessor.isCounting();
    header.setTracking(wasCounting, false, false);
    sessions.showSortMode(false);
    refreshNow();

    // Add parameter listeners
    audioProcessor.parameters->addParameterListener("tracking", this);
    audioProcessor.parameters->addParameterListener("darkMode", this);
    audioProcessor.parameters->addParameterListener("dateSortMode", this);
    audioProcessor.parameters->addParameterListener("trackingMode", this);

    setSize(baseWidth, baseHeight);
    lastTickTime = juce::Time::getMillisecondCounterHiRes();
    updateFrameRate();
    KRONOS_BETA_NOTE(audioProcessor, juce::String("editor opened, ") + (audioProcessor.isDarkMode() ? "dark" : "light") + " theme");
}

KronosAudioProcessorEditor::~KronosAudioProcessorEditor()
{
    stopTimer();
    KRONOS_BETA_NOTE(audioProcessor, "editor closed at " + juce::String(getWidth()) + " x " + juce::String(getHeight()));

    // Remove parameter listeners
    audioProcessor.parameters->removeParameterListener("tracking", this);
    audioProcessor.parameters->removeParameterListener("darkMode", this);
    audioProcessor.parameters->removeParameterListener("dateSortMode", this);
    audioProcessor.parameters->removeParameterListener("trackingMode", this);

    setLookAndFeel(nullptr);
}

void KronosAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(findColour(KronosLookAndFeel::groundColourId));
}

void KronosAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    if (themeFadeImage.isValid())
    {
        g.setOpacity(themeFade.get());
        g.drawImage(themeFadeImage, getLocalBounds().toFloat());
    }
}

void KronosAudioProcessorEditor::resized()
{
    content.setTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / baseWidth));
}

void KronosAudioProcessorEditor::visibilityChanged()
{
    updateFrameRate();
}

void KronosAudioProcessorEditor::parentHierarchyChanged()
{
    updateFrameRate();
}

bool KronosAudioProcessorEditor::shouldAnimate() const
{
    return audioProcessor.isCounting() && isShowing();
}

void KronosAudioProcessorEditor::updateFrameRate()
{
    const auto rate = shouldAnimate() ? ambientFrameRate : restingFrameRate;

    if (rate != currentFrameRate)
    {
        currentFrameRate = rate;
        lastTickTime = juce::Time::getMillisecondCounterHiRes();
        startTimerHz(rate);
    }
}

void KronosAudioProcessorEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounterHiRes();
    const auto elapsed = juce::jmin(0.25, (now - lastTickTime) / 1000.0);
    lastTickTime = now;

    updateFrameRate();

    if (shouldAnimate())
    {
        readout.dial.advance(elapsed);
        header.advance(elapsed);
    }

    // The numbers only change once a second, whatever the frame rate is
    if (currentFrameRate == restingFrameRate || ++ticksSinceRefresh >= ambientFrameRate / 3)
    {
        ticksSinceRefresh = 0;

        // Auto mode goes idle and comes back without any parameter changing
        if (audioProcessor.isCounting() != wasCounting)
            refreshNow();
        else
            updateReadouts();
    }
}

void KronosAudioProcessorEditor::updateReadouts()
{
    ReadoutPanel::Values values;
    values.total = audioProcessor.getTotalTimeInSeconds();
    values.run = audioProcessor.getCurrentRunSeconds();
    values.today = audioProcessor.getTodaySeconds();
    values.average = audioProcessor.getDailyAverageSeconds();
    values.longest = audioProcessor.getLongestDaySeconds();
    values.tracking = audioProcessor.isTracking();
    values.counting = audioProcessor.isCounting();

    readout.setValues(values);
    sessions.refresh(false);

    // Open sheets show the live total
    if (values.total != lastSheetTotal)
    {
        lastSheetTotal = values.total;

        if (auto* sheet = sheetHost.getSheet())
            sheet->repaint();
    }
}

void KronosAudioProcessorEditor::refreshNow()
{
    const auto tracking = audioProcessor.isTracking();
    const auto counting = audioProcessor.isCounting();

    header.setIdle(tracking && !counting);
    header.setTracking(counting, motionEnabled && isShowing(), motionEnabled && tracking && !wasTracking);
    wasTracking = tracking;
    wasCounting = counting;

    updateReadouts();
    sessions.refresh(true);
    updateFrameRate();
}

juce::Button& KronosAudioProcessorEditor::getControl(Control control)
{
    switch (control)
    {
        case Control::play:        return readout.dial.playButton;
        case Control::theme:       return header.themeButton;
        case Control::menu:        return header.menuButton;
        case Control::sortRecent:  return sessions.recentButton;
        case Control::sortLongest: return sessions.longestButton;
        case Control::modeManual:  return menu.manualButton;
        case Control::modeAuto:    return menu.autoButton;
        case Control::backupItem:  return menu.backupItem;
        case Control::restoreItem: return menu.restoreItem;
        case Control::aboutItem:   return menu.aboutItem;
       #if KRONOS_BETA_DIAGNOSTICS
        case Control::reportItem:  return menu.reportItem;
       #endif
    }

    return header.menuButton;
}

void KronosAudioProcessorEditor::setMenuOpen(bool shouldBeOpen)
{
    menuDismiss.setVisible(shouldBeOpen);
    menu.setVisible(shouldBeOpen);
    header.setMenuOpen(shouldBeOpen);

    if (shouldBeOpen)
    {
        menuDismiss.toFront(false);
        menu.toFront(false);

        menuOpenedByKeyboard = header.menuButton.hasKeyboardFocus(false);

        if (menuOpenedByKeyboard)
            menu.focusFirstItem();
        else
            menu.grabKeyboardFocus(); // so Escape still closes it
    }
}

void KronosAudioProcessorEditor::openSheet(Sheet sheet, bool animate)
{
    setMenuOpen(false);

    switch (sheet)
    {
        case Sheet::backup:  sheetHost.open(std::make_unique<BackupComponent>(audioProcessor), animate && motionEnabled); break;
        case Sheet::restore: sheetHost.open(std::make_unique<RestoreComponent>(audioProcessor), animate && motionEnabled); break;
        case Sheet::about:   sheetHost.open(std::make_unique<AboutComponent>(), animate && motionEnabled); break;
       #if KRONOS_BETA_DIAGNOSTICS
        case Sheet::report:  sheetHost.open(std::make_unique<kronos::beta::ReportSheet>(audioProcessor.betaSession), animate && motionEnabled); break;
       #endif
    }

    KRONOS_BETA_NOTE(audioProcessor, juce::String("sheet opened: ") + (sheet == Sheet::backup ? "backup" : sheet == Sheet::restore ? "restore" : sheet == Sheet::about ? "about" : "report"));
}

void KronosAudioProcessorEditor::applyTheme(bool isDark)
{
    // Cross-fade from a snapshot of the old theme
    if (isShowing() && motionEnabled)
    {
        themeFadeImage = content.createComponentSnapshot(content.getLocalBounds(), true,
                                                         static_cast<float>(getWidth()) / baseWidth);
        themeFade.jumpTo(1.0f);
        themeFade.animateTo(0.0f, 340);
    }

    customLookAndFeel.setDarkMode(isDark);
    sendLookAndFeelChange();
    header.setDark(isDark);
    repaint();
}

void KronosAudioProcessorEditor::applyParameterChange(const juce::String& parameterID)
{
    if (parameterID == "tracking")
        refreshNow();
    else if (parameterID == "darkMode")
    {
        applyTheme(audioProcessor.isDarkMode());
        KRONOS_BETA_NOTE(audioProcessor, juce::String("theme: ") + (audioProcessor.isDarkMode() ? "dark" : "light"));
    }
    else if (parameterID == "dateSortMode")
    {
        sessions.showSortMode(motionEnabled && isShowing());
        KRONOS_BETA_NOTE(audioProcessor, juce::String("sessions sorted by ")
                                             + (audioProcessor.getDateSortMode() == KronosAudioProcessor::DateSortMode::MostTime ? "longest day" : "most recent"));
    }
    else if (parameterID == "trackingMode")
    {
        menu.setAutoMode(audioProcessor.getTrackingMode() == KronosAudioProcessor::TrackingMode::Auto);
        refreshNow();
    }
}

void KronosAudioProcessorEditor::parameterChanged(const juce::String& parameterID, float)
{
    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
    {
        applyParameterChange(parameterID);
        return;
    }

    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<KronosAudioProcessorEditor>(this),
                                     parameterID]() {
        if (safeThis != nullptr)
            safeThis->applyParameterChange(parameterID);
    });
}

#if KRONOS_BETA_DIAGNOSTICS
 // Beta testers' builds only: the report sheet and its tests. Not project files, so a regular build
 // compiles none of it.
 #include "Beta/KronosBetaSheet.cpp"
 #if JUCE_UNIT_TESTS
  #include "Beta/KronosBetaTests.cpp"
 #endif
#endif
