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
constexpr auto kronosVerifyUrl = "https://t00wywm2tl.execute-api.us-east-1.amazonaws.com/v1/native/kronos/verify";
std::atomic<juce::int64> verifiedKronosBetaUntil { 0 };

struct KronosVerification
{
    juce::int64 expiresAt = 0;
    juce::String message;
};

KronosVerification verifyKronosBetaKey(const juce::String& code)
{
    juce::var body(new juce::DynamicObject());
    body.getDynamicObject()->setProperty("key", code);
    int status = 0;
    const auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
                             .withHttpRequestCmd("POST")
                             .withExtraHeaders("Content-Type: application/json")
                             .withConnectionTimeoutMs(4500)
                             .withNumRedirectsToFollow(0)
                             .withStatusCode(&status);
    auto response = juce::URL(kronosVerifyUrl).withPOSTData(juce::JSON::toString(body, true)).createInputStream(options);
    if (status == 403)
        return { 0, "This beta key could not be verified. Check your Jack.Lion Library." };
    if (!response || status != 200)
        return { 0, "Verification is unavailable. You can try again later." };

    juce::MemoryOutputStream content;
    const auto length = content.writeFromInputStream(*response, 1025);
    auto payload = juce::JSON::parse(content.toString());
    auto* data = payload.getDynamicObject();
    if (length <= 0 || length > 1024 || data == nullptr || data->getProperties().size() != 3
        || data->getProperty("product").toString() != "kronos"
        || data->getProperty("status").toString() != "verified")
        return { 0, "Verification returned an unexpected response." };

    const auto expiry = data->getProperty("expiresAt");
    const auto now = juce::Time::currentTimeMillis();
    if (!expiry.isInt64() || static_cast<juce::int64>(expiry) <= now
        || static_cast<juce::int64>(expiry) > now + 30 * juce::int64(24 * 60 * 60 * 1000))
        return { 0, "Verification returned an unexpected expiry." };
    return { static_cast<juce::int64>(expiry), "Official Kronos beta access verified." };
}

class ActivationSheet final : public KronosSheet
{
public:
    ActivationSheet()
    {
        key.setName("Licence key");
        key.setTitle("Licence key");
        key.setTextToShowWhenEmpty("Enter your key", juce::Colour(0xff929894));
        key.setInputRestrictions(128);
        key.setPasswordCharacter(juce::juce_wchar(0x2022));
        key.onTextChange = [this]
        {
            verify.setEnabled(!verifying && key.getText().isNotEmpty());
            message.setText({}, juce::dontSendNotification);
        };
        key.onReturnKey = [this] { if (verify.isEnabled()) verifyKey(); };
        key.onEscapeKey = [this] { cancelOrClose(); };
        skip.onActivated = [this] { cancelOrClose(); };
        verify.onActivated = [this] { verifyKey(); };
        verify.setEnabled(false);
        key.setExplicitFocusOrder(1);
        verify.setExplicitFocusOrder(2);
        skip.setExplicitFocusOrder(3);
        message.setTitle("Activation status");
        message.setFont(KronosLookAndFeel::font(KronosLookAndFeel::Face::sansRegular, 13.0f));
        addAndMakeVisible(key);
        addAndMakeVisible(message);
        addAndMakeVisible(skip);
        addAndMakeVisible(verify);
        if (verifiedKronosBetaUntil.load() > juce::Time::currentTimeMillis())
            message.setText("Official Kronos beta access verified.", juce::dontSendNotification);
    }

    juce::String getKicker() const override { return "JACK.LION AUDIO"; }
    juce::String getSheetTitle() const override { return "Activate Kronos"; }
    int getPreferredHeight() const override { return 205; }
    void focusDefaultControl() override { key.grabKeyboardFocus(); }

    void lookAndFeelChanged() override
    {
        using Theme = KronosLookAndFeel;
        key.setColour(juce::TextEditor::backgroundColourId, findColour(Theme::groundColourId));
        key.setColour(juce::TextEditor::textColourId, findColour(Theme::textColourId));
        key.setColour(juce::TextEditor::outlineColourId, findColour(Theme::lineColourId));
        key.setColour(juce::TextEditor::focusedOutlineColourId, findColour(Theme::accentColourId));
        key.setFont(Theme::font(Theme::Face::monoRegular, 15.0f));
        message.setColour(juce::Label::textColourId, findColour(Theme::mutedColourId));
    }

    void paint(juce::Graphics& g) override
    {
        using Theme = KronosLookAndFeel;
        g.setColour(findColour(Theme::textColourId));
        g.setFont(Theme::font(Theme::Face::sansBold, 23.0f));
        g.drawText(getSheetTitle(), 0, 0, getWidth(), 29, juce::Justification::centredLeft);
        drawParagraph(g, "Enter the key from your Jack.Lion Library. You can also set it up later in the Kronos menu.",
                      Theme::font(Theme::Face::sansRegular, 14.0f), findColour(Theme::mutedColourId),
                      { 0, 34, static_cast<float>(getWidth()), 45 });
        g.setColour(findColour(Theme::mutedColourId));
        g.setFont(Theme::font(Theme::Face::monoMedium, 10.0f, 0.12f));
        g.drawText("LICENCE KEY", 0, 85, getWidth(), 17, juce::Justification::centredLeft);
    }

    void resized() override
    {
        key.setBounds(0, 105, getWidth(), 37);
        message.setBounds(0, 145, getWidth(), 19);
        auto actions = getLocalBounds().removeFromBottom(36);
        verify.setBounds(actions.removeFromRight(116));
        actions.removeFromRight(8);
        skip.setBounds(actions.removeFromRight(92));
    }

private:
    void verifyKey()
    {
        auto code = key.getText().trim();
        if (code.isEmpty() || verifying)
            return;

        verifying = true;
        key.clear();
        key.setEnabled(false);
        verify.setEnabled(false);
        message.setText("Checking your Kronos beta key…", juce::dontSendNotification);
        auto safe = juce::Component::SafePointer<ActivationSheet>(this);
        if (!juce::Thread::launch([safe, code = std::move(code)]
        {
            const auto result = verifyKronosBetaKey(code);
            juce::MessageManager::callAsync([safe, result]
            {
                if (safe != nullptr)
                    safe->finishVerification(result);
            });
        }))
            finishVerification({ 0, "Could not start verification. You can try again." });
    }

    void finishVerification(const KronosVerification& result)
    {
        verifying = false;
        key.setEnabled(true);
        verify.setEnabled(key.getText().isNotEmpty());
        if (result.expiresAt > 0)
            verifiedKronosBetaUntil.store(result.expiresAt);
        message.setText(result.message, juce::dontSendNotification);
    }

    bool verifying = false;
    juce::TextEditor key;
    juce::Label message;
    KronosButton skip { "Not now", KronosButton::Style::secondary };
    KronosButton verify { "Verify key", KronosButton::Style::primary };
};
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
    menu.setBounds(baseWidth - 16 - 176, 48, 176, 200 + MenuPanel::extraHeight);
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
    menu.activationItem.onActivated = [this] { openSheet(Sheet::activation); };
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

    if (juce::JUCEApplicationBase::isStandaloneApp()
        && juce::JUCEApplicationBase::getCommandLineParameterArray().contains("--activate"))
    {
        static bool setupOpened = false;
        if (! setupOpened)
        {
            setupOpened = true;
            juce::MessageManager::callAsync([editor = juce::Component::SafePointer<KronosAudioProcessorEditor>(this)]
            {
                if (editor != nullptr)
                    editor->openSheet(Sheet::activation, false);
            });
        }
    }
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
        menu.activationItem.setButtonText(verifiedKronosBetaUntil.load() > juce::Time::currentTimeMillis()
                                         ? "Kronos beta verified" : "Activate official copy");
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
        case Sheet::activation: sheetHost.open(std::make_unique<ActivationSheet>(), animate && motionEnabled); break;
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
