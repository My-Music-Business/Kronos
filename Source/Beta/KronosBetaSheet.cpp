// Beta testers' builds only. This file is not in the project: PluginEditor.cpp includes it when
// KRONOS_BETA_DIAGNOSTICS is set, so a regular build never compiles a line of it.
#include "KronosBetaSheet.h"

namespace kronos::beta
{
using KLF = KronosLookAndFeel;

ReportSheet::ReportSheet (Session& s) : session (s)
{
    words.setTitle ("Report");
    words.setMultiLine (true, true);
    words.setReturnKeyStartsNewLine (true);
    words.setScrollbarsShown (true);
    words.setFont (KLF::font (KLF::Face::sansRegular, 13.0f));
    words.setIndents (10, 8);
    words.setBorder (juce::BorderSize<int> (0));
    words.setInputRestrictions (6000);
    words.setText (session.draft, juce::dontSendNotification);
    words.onTextChange = [this]
    {
        session.draft = words.getText();
        if (! session.uploader.state().busy()) setStatus ({});   // whatever was said about the last try no longer holds
    };
    words.onEscapeKey = [this] { cancelOrClose(); };
    addAndMakeVisible (words);

    bugButton.setButtonText ("BUG");
    ideaButton.setButtonText ("FEATURE REQUEST");
    attachButton.setTooltip ("The log holds what you did in Kronos, your host and your system. No audio, no project names, no paths.");
    exportButton.setTooltip ("Save the log as a text file, to read or to send yourself.");
    showButton.setTooltip ("Show a copy of exactly what would be attached.");
    for (auto* button : { &sendButton, &exportButton, &showButton }) button->setButtonText (button->getName());
    for (auto* button : { &bugButton, &ideaButton, &attachButton, &sendButton, &exportButton, &showButton }) addAndMakeVisible (*button);

    bugButton.onActivated = [this] { setKind (true); };
    ideaButton.onActivated = [this] { setKind (false); };
    attachButton.onActivated = [this] { setAttachLog (! attachLog); };
    sendButton.onActivated = [this] { if (session.uploader.state().stage == Uploader::Stage::approving) session.uploader.cancel(); else send(); };
    exportButton.onActivated = [this] { chooseExport(); };
    showButton.onActivated = [this]
    {
        const auto copy = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Kronos-beta-log-to-attach.txt");
        if (copy.replaceWithText (logToAttach(), false, false, "\n")) copy.revealToUser();
    };

    setKind (session.draftIsBug);
    setAttachLog (true);
    startTimer (250);
    timerCallback();
}

ReportSheet::~ReportSheet() { stopTimer(); }

void ReportSheet::lookAndFeelChanged()
{
    // A sheet that is detached or closing has no Kronos colours to read
    if (! getLookAndFeel().isColourSpecified (KLF::textColourId)) return;
    words.applyColourToAllText (findColour (KLF::textColourId), true);
    words.setTextToShowWhenEmpty (isBug ? "What happened, and what did you expect? What were you doing just before?"
                                        : "What would you like Kronos to do?", findColour (KLF::faintColourId));
}

void ReportSheet::parentHierarchyChanged() { lookAndFeelChanged(); }

void ReportSheet::focusDefaultControl() { if (words.isShowing()) words.grabKeyboardFocus(); }

void ReportSheet::setKind (bool isABug)
{
    isBug = isABug;
    session.draftIsBug = isBug;
    bugButton.setActive (isBug);
    ideaButton.setActive (! isBug);
    lookAndFeelChanged();
    words.repaint();
}

void ReportSheet::setAttachLog (bool shouldAttach)
{
    attachLog = shouldAttach;
    attachButton.setActive (attachLog);
    attachButton.setButtonText (attachLog ? "LOG ATTACHED" : "NO LOG");
}

void ReportSheet::setText (const juce::String& report)
{
    words.setText (report, false);
    session.draft = report;
    setStatus ({});
}

void ReportSheet::setStatus (const juce::String& message)
{
    if (status == message) return;
    status = message;
    repaint();
}

juce::String ReportSheet::preface() const
{
    auto& log = Log::get();
    return "Kronos beta log, exported " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H:%M:%S") + "\n"
         + log.buildLine() + "\n" + log.systemLine() + "\n----\n";
}

juce::String ReportSheet::logToAttach() const
{
    // The portal takes 48 KB of plain text: the build and the system, then the newest part of the log.
    auto& log = Log::get();
    const auto top = log.buildLine() + "\n" + log.systemLine() + "\n----\n";
    return top + newestLines (log.collect(), maxLogBytes - static_cast<int> (top.getNumBytesAsUTF8()));
}

void ReportSheet::timerCallback()
{
    // The send runs on its own thread and may have started before this sheet was opened.
    auto& uploader = session.uploader;
    const auto now = uploader.state();
    const auto label = juce::String (now.stage == Uploader::Stage::approving ? "Stop waiting" : "Send report");
    if (sendButton.getButtonText() != label) sendButton.setButtonText (label);
    sendButton.setEnabled (now.stage != Uploader::Stage::sending);
    if (now.stage == Uploader::Stage::idle) return;
    setStatus (now.message);
    if (now.busy()) return;
    if (now.stage == Uploader::Stage::sent) { words.setText ({}, false); session.draft = {}; }
    uploader.acknowledge();   // shown; the next press starts a fresh report
}

void ReportSheet::send()
{
    if (session.uploader.state().busy()) return;
    const auto written = words.getText().trim();
    if (written.isEmpty())
    {
        setStatus (isBug ? "Write a line about what happened first." : "Write a line about what you would like first.");
        focusDefaultControl();
        return;
    }
    if (! upload.usable())
    {
        setStatus (juce::String ("This build has no report server. Export the log and email it to ") + reportAddress + ".");
        return;
    }
    if (isBug && ! attachLog)
    {
        setStatus ("A bug report travels with the log. Show log lets you read it first; a feature request can go without.");
        return;
    }
    auto& log = Log::get();
    Uploader::Report report;
    report.bug = isBug;
    report.withLog = attachLog;
    report.summary = plainText (written.upToFirstOccurrenceOf ("\n", false, false).trim(), maxSummaryBytes, true);
    const auto foot = "\n\n--\n" + log.buildLine() + "\n" + log.systemLine() + "\n";
    report.details = plainText (written, maxDetailsBytes - static_cast<int> (foot.getNumBytesAsUTF8()), false) + plainText (foot, 2000, false);
    if (attachLog) report.log = logToAttach();
    if (! session.uploader.begin (upload, report))
        setStatus (session.uploader.state().message.isNotEmpty() ? session.uploader.state().message : juce::String ("A report is already on its way."));
    timerCallback();
}

bool ReportSheet::exportLog (const juce::File& target)
{
    const bool saved = Log::get().exportTo (target, preface());
    setStatus (saved ? "Log saved as " + target.getFileName() + "." : "The log could not be saved there.");
    if (saved) session.event ("log exported");
    return saved;
}

void ReportSheet::chooseExport()
{
    const auto initial = juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                             .getChildFile ("Kronos-beta-log-" + juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M") + ".txt");
    chooser = std::make_unique<juce::FileChooser> ("Export the Kronos beta log", initial, "*.txt");
    using Browser = juce::FileBrowserComponent;
    chooser->launchAsync (Browser::canSelectFiles | Browser::saveMode | Browser::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<ReportSheet> (this)] (const juce::FileChooser& selected)
        {
            if (safe == nullptr) return;
            const auto file = selected.getResult();
            if (file != juce::File{}) safe->exportLog (file);
        });
}

void ReportSheet::resized()
{
    const auto segment = KLF::font (KLF::Face::monoRegular, 10.0f, 0.14f);
    const auto widthOf = [&segment] (const char* label) { return juce::roundToInt (juce::GlyphArrangement::getStringWidth(segment, label)) + 18; };

    auto kinds = juce::Rectangle<int> (1, 56, getWidth() - 2, 32);   // a pixel in, so the outline is inside the sheet
    bugButton.setBounds (kinds.removeFromLeft (widthOf ("BUG")));
    ideaButton.setBounds (kinds.removeFromLeft (widthOf ("FEATURE REQUEST")));
    attachButton.setBounds (kinds.removeFromRight (widthOf ("LOG ATTACHED")));
    words.setBounds (0, 94, getWidth(), 100);

    auto footer = getLocalBounds().removeFromBottom (36);
    sendButton.setBounds (footer.removeFromRight (122));
    footer.removeFromRight (8);
    exportButton.setBounds (footer.removeFromRight (100));
    showButton.setBounds (footer.removeFromLeft (92));
}

void ReportSheet::paint (juce::Graphics& g)
{
    const auto text = findColour (KLF::textColourId);
    const auto muted = findColour (KLF::mutedColourId);
    const auto faint = findColour (KLF::faintColourId);
    const auto line = findColour (KLF::lineColourId);
    const auto width = static_cast<float> (getWidth());

    g.setColour (text);
    g.setFont (KLF::font (KLF::Face::sansSemibold, 22.0f));
    g.drawText (getSheetTitle(), juce::Rectangle<float> (0.0f, 0.0f, width, 28.0f), juce::Justification::centredLeft, false);

    g.setColour (muted);
    g.setFont (KLF::font (KLF::Face::sansRegular, 13.0f));
    g.drawText (juce::String ("Goes to ") + reportAddress + " after you approve it.",
                juce::Rectangle<float> (0.0f, 32.0f, width, 18.0f), juce::Justification::centredLeft, false);

    // The two kinds share one outline, as the sort control's segments do
    g.setColour (line);
    const auto kinds = bugButton.getBounds().getUnion (ideaButton.getBounds()).reduced (0, 3).toFloat().expanded (1.0f, 0.0f);
    g.drawRect (kinds, 1.0f);
    g.fillRect (static_cast<float> (ideaButton.getX()), kinds.getY(), 1.0f, kinds.getHeight());
    g.drawRect (attachButton.getBounds().reduced (0, 3).toFloat().expanded (1.0f, 0.0f), 1.0f);

    if (status.isNotEmpty())
        drawParagraph (g, status, KLF::font (KLF::Face::sansRegular, 12.0f), findColour (KLF::accentTextColourId), { 0.0f, 200.0f, width, 34.0f });
    else
        drawParagraph (g, "The log holds what you did in Kronos, your host and your system. It has no audio, no project names and no paths. "
                          "Nothing is sent unless you send it.", KLF::font (KLF::Face::sansRegular, 12.0f), faint, { 0.0f, 200.0f, width, 52.0f });
}
}
