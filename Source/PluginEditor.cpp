/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "KronosSignedLicence.h"
#include "KronosUpdateAnswer.h"
#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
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
constexpr auto libraryUrl = "https://plugins.jacklionaudio.com";
std::atomic<bool> activationInProgress { false };

struct KronosVerification
{
    enum class Outcome { verified, rejected, unavailable };
    Outcome outcome = Outcome::unavailable;
    juce::String certificate;
    juce::int64 expiresAt = 0;
    juce::String message;
};

bool looksLikeKronosKey(const juce::String& code)
{
    return code.length() == 39 && code.startsWith("KRONOS-")
        && code.substring(7).containsOnly("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-");
}

// Asks the Plugins service whether this key is a current Kronos licence. Runs off the message thread.
KronosVerification verifyKronosKey(const juce::String& code)
{
    using Outcome = KronosVerification::Outcome;
    const auto machine = kronos::signedLicence::machineID();
    if (machine.isEmpty()) return { Outcome::unavailable, {}, 0, "This computer could not be identified." };
    juce::var body(new juce::DynamicObject());
    body.getDynamicObject()->setProperty("key", code);
    body.getDynamicObject()->setProperty("request", kronos::signedLicence::activationRequest(machine));
    const auto reply=kronos::transport::post(kronos::transport::Operation::activate,body);
    if (reply.complete && reply.status==403) return { Outcome::rejected, {}, 0, "That key was not accepted. Check your Library." };
    if (reply.complete && reply.status==409) return { Outcome::rejected, {}, 0, "Check your computer slots in the Library and try again." };
    if (!reply.complete || reply.status!=200) return { Outcome::unavailable, {}, 0, "Kronos could not reach the licence server. Try again." };
    const auto envelope=reply.body;
    const auto verdict=kronos::signedLicence::verifyCertificate(envelope,machine,juce::Time::currentTimeMillis()/1000);
    if (!verdict.valid) return { Outcome::unavailable, {}, 0, "Kronos could not verify the server's signed licence." };
    return { Outcome::verified, envelope, verdict.expiresAt, {} };
}

class UpdateSheet final : public KronosSheet
{
public:
    explicit UpdateSheet(KronosAudioProcessor::UpdateNotice info) : notice(std::move(info))
    {
        for (auto* control : { &download, &skip, &dismiss }) addAndMakeVisible(control);
        download.setButtonText("Download"); skip.setButtonText("Skip this version"); dismiss.setButtonText("Dismiss");
        download.onActivated = [this] { juce::URL("https://plugins.jacklionaudio.com/library/downloads").launchInDefaultBrowser(); cancelOrClose(); };
        skip.onActivated = [this] { KronosAudioProcessor::dismissUpdate(notice.version,true); if (onClose) onClose(); };
        dismiss.onActivated = [this] { cancelOrClose(); };
    }
    juce::String getKicker() const override { return "JACK.LION AUDIO / KRONOS"; }
    juce::String getSheetTitle() const override { return "Update available"; }
    int getPreferredHeight() const override { return actionsY() + 50; }
    void focusDefaultControl() override { download.grabKeyboardFocus(); }
    void cancelOrClose() override { KronosAudioProcessor::dismissUpdate(notice.version,false); if (onClose) onClose(); }
    void resized() override
    {
        const auto y=actionsY();
        download.setBounds(0,y,110,36); skip.setBounds(120,y,130,36); dismiss.setBounds(getWidth()-104,y,104,36);
    }
    void paint(juce::Graphics& g) override
    {
        using KLF=KronosLookAndFeel;
        g.setColour(findColour(KLF::textColourId));
        g.setFont(KLF::font(KLF::Face::sansBold,24.0f));
        g.drawText(getSheetTitle(),0,0,getWidth(),27,juce::Justification::centredLeft,false);
        g.setFont(KLF::font(KLF::Face::monoRegular,16.0f));
        g.drawText(notice.version,0,30,getWidth(),22,juce::Justification::centredLeft,false);
        const auto layout=noteLayout(findColour(KLF::mutedColourId));
        layout.draw(g,{0.0f,57.0f,390.0f,layout.getHeight()});
    }
private:
    juce::TextLayout noteLayout(juce::Colour colour) const
    {
        using KLF=KronosLookAndFeel;
        juce::AttributedString notes;
        const auto font=KLF::font(KLF::Face::sansRegular,15.0f);
        notes.append(notice.notes,font,colour);
        notes.setJustification(juce::Justification::topLeft);
        notes.setLineSpacing(2.0f);
        auto words=juce::StringArray::fromTokens(notice.notes," ","");
        const auto longWord=std::any_of(words.begin(),words.end(),[&](const auto& word) {
            return juce::GlyphArrangement::getStringWidth(font,word)>390.0f;
        });
        notes.setWordWrap(longWord?juce::AttributedString::byChar:juce::AttributedString::byWord);
        juce::TextLayout layout;
        layout.createLayout(notes,390.0f);
        return layout;
    }
    int actionsY() const { return 57+juce::jmax(42,juce::roundToInt(std::ceil(noteLayout(juce::Colours::white).getHeight())))+14; }
    KronosAudioProcessor::UpdateNotice notice;
    KronosButton download { "Download the update from the Library", KronosButton::Style::primary };
    KronosButton skip { "Skip this version", KronosButton::Style::secondary };
    KronosButton dismiss { "Dismiss", KronosButton::Style::secondary };
};

// Activate Kronos, or see and remove the licence on this computer. Kronos counts nothing until a
// key is accepted, so this sheet has no "later": closing it leaves Kronos locked.
class ActivationSheet final : public KronosSheet
{
public:
    explicit ActivationSheet(std::function<void()> whenLicenceChanges)
        : onLicenceChanged(std::move(whenLicenceChanges))
    {
        key.setName("Licence key");
        key.setTitle("Licence key");
        key.setTextToShowWhenEmpty("KRONOS-...", juce::Colour(0xff929894));
        key.setInputRestrictions(128);
        key.onTextChange = [this]
        {
            activate.setEnabled(!busy && key.getText().trim().isNotEmpty());
            message.setText({}, juce::dontSendNotification);
        };
        key.onReturnKey = [this] { if (activate.isEnabled()) activateKey(); };
        key.onEscapeKey = [this] { cancelOrClose(); };
        activate.onActivated = [this] { activateKey(); };
        getKey.onActivated = [] { juce::URL(libraryUrl).launchInDefaultBrowser(); };
        remove.onActivated = [this]
        {
            if (!KronosAudioProcessor::removeLicence()) {
                message.setText("Could not remove the saved licence. Try again.",juce::dontSendNotification); return;
            }
            message.setText("Removed locally. Manage your computer slots in the Library.", juce::dontSendNotification);
            showState();
            if (onLicenceChanged)
                onLicenceChanged();
        };
        done.onActivated = [this] { cancelOrClose(); };
        activate.setEnabled(false);
        key.setExplicitFocusOrder(1);
        activate.setExplicitFocusOrder(2);
        getKey.setExplicitFocusOrder(3);
        message.setTitle("Licence status");
        message.setFont(KronosLookAndFeel::font(KronosLookAndFeel::Face::sansRegular, 13.0f));

        for (auto* c : std::initializer_list<juce::Component*> { &key, &message, &getKey, &activate, &remove, &done })
            addChildComponent(c);

        showState();
    }

    juce::String getKicker() const override { return "JACK.LION AUDIO"; }
    juce::String getSheetTitle() const override { return licensed ? "Kronos is activated" : "Activate Kronos"; }
    int getPreferredHeight() const override { return licensed ? 160 : 205; }
    void focusDefaultControl() override
    {
        if (licensed)
            done.grabKeyboardFocus();
        else
            key.grabKeyboardFocus();
    }

    void parentHierarchyChanged() override { lookAndFeelChanged(); }

    void lookAndFeelChanged() override
    {
        using Theme = KronosLookAndFeel;
        // A sheet that is detached or closing has no Kronos colours to read
        if (!getLookAndFeel().isColourSpecified(Theme::textColourId))
            return;

        key.setColour(juce::TextEditor::backgroundColourId, findColour(Theme::groundColourId));
        key.setColour(juce::TextEditor::textColourId, findColour(Theme::textColourId));
        key.setColour(juce::TextEditor::outlineColourId, findColour(Theme::lineColourId));
        key.setColour(juce::TextEditor::focusedOutlineColourId, findColour(Theme::accentColourId));
        key.setFont(Theme::font(Theme::Face::monoRegular, 13.0f));
        message.setColour(juce::Label::textColourId, findColour(Theme::mutedColourId));
    }

    void paint(juce::Graphics& g) override
    {
        using Theme = KronosLookAndFeel;
        g.setColour(findColour(Theme::textColourId));
        g.setFont(Theme::font(Theme::Face::sansBold, 23.0f));
        g.drawText(getSheetTitle(), 0, 0, getWidth(), 29, juce::Justification::centredLeft);

        const auto text = licensed
            ? "This computer is activated for every project. Your licence runs until "
                  + juce::Time(KronosAudioProcessor::getLicence().expiresAt).formatted("%e %B %Y").trim() + "."
            : juce::String("Kronos needs a licence key before it counts time. Copy yours from your Library at plugins.jacklionaudio.com.");
        drawParagraph(g, text, Theme::font(Theme::Face::sansRegular, 14.0f), findColour(Theme::mutedColourId),
                      { 0, 34, static_cast<float>(getWidth()), 45 });

        if (!licensed)
        {
            g.setColour(findColour(Theme::mutedColourId));
            g.setFont(Theme::font(Theme::Face::monoMedium, 10.0f, 0.12f));
            g.drawText("LICENCE KEY", 0, 85, getWidth(), 17, juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        key.setBounds(0, 105, getWidth(), 37);
        message.setBounds(0, licensed ? 92 : 145, getWidth(), 19);
        auto actions = getLocalBounds().removeFromBottom(36);
        auto left = actions;
        activate.setBounds(left.removeFromRight(116));
        left.removeFromRight(8);
        getKey.setBounds(left.removeFromRight(104));
        done.setBounds(actions.removeFromRight(96));
        actions.removeFromRight(8);
        remove.setBounds(actions.removeFromRight(204));
    }

private:
    void showState()
    {
        licensed = KronosAudioProcessor::isLicensed();
        key.setVisible(!licensed);
        activate.setVisible(!licensed);
        getKey.setVisible(!licensed);
        remove.setVisible(licensed);
        done.setVisible(licensed);
        message.setVisible(true);
        if (auto* host = findParentComponentOfClass<KronosSheetHost>())
            host->resized(); // the activated sheet is shorter
        resized();
        repaint();
    }

    void activateKey()
    {
        auto code = key.getText().trim();
        if (code.isEmpty() || busy)
            return;

        if (!looksLikeKronosKey(code))
        {
            message.setText("Kronos keys start with KRONOS- and have 39 characters. Copy it from your Library.", juce::dontSendNotification);
            return;
        }

        if (activationInProgress.exchange(true)) {
            message.setText("An activation is already running in another Kronos window.",juce::dontSendNotification); return;
        }
        busy = true;
        key.setEnabled(false);
        activate.setEnabled(false);
        message.setText(juce::String::fromUTF8("Checking your key\xe2\x80\xa6"), juce::dontSendNotification);
        auto safe = juce::Component::SafePointer<ActivationSheet>(this);

        if (!juce::Thread::launch([safe, code]
        {
            auto result = verifyKronosKey(code);
            juce::MessageManager::callAsync([safe, result]() mutable
            {
                if (result.outcome == KronosVerification::Outcome::verified
                    && !KronosAudioProcessor::saveLicence({result.certificate,result.expiresAt})) {
                    result.outcome=KronosVerification::Outcome::unavailable;
                    result.message="Could not save the signed licence. Activate again on this computer.";
                }
                activationInProgress=false;
                if (safe != nullptr) safe->finishActivation(result);
            });
        })) {
            activationInProgress=false;
            finishActivation({ KronosVerification::Outcome::unavailable, {}, 0, "Kronos could not start the check. Try again." });
        }
    }

    void finishActivation(const KronosVerification& result)
    {
        busy = false;
        key.setEnabled(true);

        if (result.outcome == KronosVerification::Outcome::verified)
        {
            key.clear();
            message.setText("Activated. Kronos is ready to count.", juce::dontSendNotification);
            showState();
            done.grabKeyboardFocus();

            if (onLicenceChanged)
                onLicenceChanged();
        }
        else
        {
            activate.setEnabled(key.getText().trim().isNotEmpty());
            message.setText(result.message, juce::dontSendNotification);
        }
    }

    std::function<void()> onLicenceChanged;
    bool licensed = false, busy = false;
    juce::TextEditor key;
    juce::Label message;
    KronosButton getKey { "Get a key", KronosButton::Style::secondary };
    KronosButton activate { "Activate", KronosButton::Style::primary };
    KronosButton remove { "Remove from this computer", KronosButton::Style::secondary };
    KronosButton done { "Done", KronosButton::Style::primary };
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
        // Locked until activated: Start opens the licence sheet instead
        if (!KronosAudioProcessor::isLicensed())
        {
            openSheet(Sheet::activation);
            return;
        }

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
    menu.updatesItem.onActivated = [this] {
        KronosAudioProcessor::setUpdatesEnabled(!KronosAudioProcessor::updatesEnabled());
        refreshUpdateMark();
        checkForUpdate();
    };
    header.updateButton.onActivated = [this] { openSheet(Sheet::update); };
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
        refreshUpdateMark();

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
    if (!KronosAudioProcessor::isLicensed())
    {
        juce::MessageManager::callAsync([editor = juce::Component::SafePointer<KronosAudioProcessorEditor>(this)]
        {
            if (editor != nullptr && editor->getOpenSheet() == nullptr && !KronosAudioProcessor::isLicensed())
                editor->openSheet(Sheet::activation, false);
        });
    }
    else
    {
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
    if (isShowing()) { refreshUpdateMark(); checkForUpdate(); }
}

void KronosAudioProcessorEditor::parentHierarchyChanged()
{
    updateFrameRate();
    if (isShowing()) { refreshUpdateMark(); checkForUpdate(); }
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

        // Auto mode goes idle and comes back without any parameter changing; a licence can
        // arrive or lapse in another instance
        if (audioProcessor.isCounting() != wasCounting || KronosAudioProcessor::isLicensed() != wasLicensed)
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

void KronosAudioProcessorEditor::licenceChanged()
{
    KRONOS_BETA_NOTE(audioProcessor, KronosAudioProcessor::isLicensed() ? "licence activated" : "licence removed");
    audioProcessor.applyLicence();
    refreshNow();
    refreshUpdateMark();
    checkForUpdate();
}

#if JUCE_UNIT_TESTS
void KronosAudioProcessorEditor::showUpdatePreviewForTests(bool openSheet, bool longNote)
{
    if (!openSheet) sheetHost.close();
    header.setUpdateAvailable(true);
    if (openSheet) {
        const auto notes=longNote ? juce::String::repeatedString("W",200) : "Improved activation and stability for private beta testers.";
        sheetHost.open(std::make_unique<UpdateSheet>(KronosAudioProcessor::UpdateNotice { "2.1.0-beta.2",notes }),false);
    }
}
#endif

void KronosAudioProcessorEditor::refreshUpdateMark()
{
    menu.setUpdatesEnabled(KronosAudioProcessor::updatesEnabled());
    header.setUpdateAvailable(KronosAudioProcessor::updateNotice().version.isNotEmpty());
}

void KronosAudioProcessorEditor::checkForUpdate()
{
    if (!isShowing() || audioProcessor.isNonRealtime() || !KronosAudioProcessor::claimUpdateCheck()) return;
    refreshUpdateMark();
    auto safe=juce::Component::SafePointer<KronosAudioProcessorEditor>(this);
    juce::Thread::launch([safe] {
        const auto answer=kronos::updates::fetch(kronos::updates::currentVersion(),kronos::updates::platform());
        juce::MessageManager::callAsync([safe,answer] {
            KronosAudioProcessor::rememberUpdateAnswer(answer.envelope);
            if (safe!=nullptr) {
                KRONOS_BETA_NOTE(safe->audioProcessor,answer.valid ? "update check completed" : "update check unavailable");
                safe->refreshUpdateMark();
            }
        });
    });
}

void KronosAudioProcessorEditor::refreshNow()
{
    const auto tracking = audioProcessor.isTracking();
    const auto counting = audioProcessor.isCounting();

    wasLicensed = KronosAudioProcessor::isLicensed();
    header.setLocked(!wasLicensed);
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
        case Control::updateItem:  return menu.updatesItem;
        case Control::updateMark:  return header.updateButton;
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
        menu.activationItem.setButtonText(KronosAudioProcessor::isLicensed() ? "Licence" : "Activate Kronos");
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
        case Sheet::update:
        {
            const auto notice=KronosAudioProcessor::updateNotice();
            if (notice.version.isNotEmpty()) sheetHost.open(std::make_unique<UpdateSheet>(notice), animate && motionEnabled);
            break;
        }
        case Sheet::activation:
            sheetHost.open(std::make_unique<ActivationSheet>([safe = juce::Component::SafePointer<KronosAudioProcessorEditor>(this)]
            {
                if (safe != nullptr)
                    safe->licenceChanged();
            }), animate && motionEnabled);
            break;
       #if KRONOS_BETA_DIAGNOSTICS
        case Sheet::report:  sheetHost.open(std::make_unique<kronos::beta::ReportSheet>(audioProcessor.betaSession), animate && motionEnabled); break;
       #endif
    }

    KRONOS_BETA_NOTE(audioProcessor, juce::String("sheet opened: ") + (sheet == Sheet::backup ? "backup" : sheet == Sheet::restore ? "restore" : sheet == Sheet::about ? "about" : sheet == Sheet::update ? "update" : sheet == Sheet::activation ? "activation" : "report"));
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
