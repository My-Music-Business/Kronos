#pragma once
#include "KronosBeta.h"
#include "../KronosWidgets.h"

class KronosAudioProcessor;

// Only compiled into beta testers' builds (KRONOS_BETA_DIAGNOSTICS). See KronosBetaNote.h.
namespace kronos::beta
{
// The sheet behind Menu > Report a bug or idea. A tester writes what happened, or what they would
// like, approves the report in the Plugins portal, and Kronos uploads it with the log. Or they simply
// save the log. Nothing leaves the computer unless the tester sends it.
class ReportSheet final : public KronosSheet, private juce::Timer
{
public:
    explicit ReportSheet (Session&);
    ~ReportSheet() override;

    juce::String getKicker() const override { return "BETA"; }
    juce::String getSheetTitle() const override { return "Report a bug or idea"; }
    int getPreferredHeight() const override { return 306; }
    void focusDefaultControl() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

    // Also reachable without a mouse, and by the tests.
    void setKind (bool bug);
    void setText (const juce::String&);
    void setAttachLog (bool attach);
    void send();
    bool exportLog (const juce::File& target);
    void syncNow() { timerCallback(); }       // what the timer does four times a second
    juce::String statusText() const { return status; }
    juce::String writtenText() const { return words.getText(); }
    juce::String sendLabel() const { return sendButton.getButtonText(); }
    void setUploadConfig (const UploadConfig& c) { upload = c; repaint(); }
    juce::String logToAttach() const;         // exactly what would travel with a report sent now

private:
    void timerCallback() override;
    void setStatus (const juce::String&);
    void chooseExport();
    juce::String preface() const;

    Session& session;
    juce::TextEditor words;
    KronosButton bugButton { "Bug", KronosButton::Style::segment };
    KronosButton ideaButton { "Feature request", KronosButton::Style::segment };
    KronosButton attachButton { "Attach the log", KronosButton::Style::segment };
    KronosButton sendButton { "Send report", KronosButton::Style::primary };
    KronosButton exportButton { "Export log", KronosButton::Style::secondary };
    KronosButton showButton { "Show log", KronosButton::Style::secondary };
    std::unique_ptr<juce::FileChooser> chooser;
    UploadConfig upload = compiledUploadConfig();
    juce::String status;
    bool isBug = true, attachLog = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReportSheet)
};
}
