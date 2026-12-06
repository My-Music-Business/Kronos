// Beta testers' builds only, and only with JUCE_UNIT_TESTS: included by PluginEditor.cpp.
// The log says what was done without saying whose work it was, and a report is uploaded once, only
// after the tester approved it. No browser and no server are reached: both ways out are replaced.
#include "../BackupComponent.h"

namespace
{
class KronosBetaFeedbackTests : public juce::UnitTest
{
public:
    KronosBetaFeedbackTests() : juce::UnitTest ("Kronos Beta Feedback Tests", "Kronos") {}

    void runTest() override
    {
        using namespace kronos::beta;
        auto& log = Log::get();

        beginTest ("Report helpers follow the portal's rules");
        {
            expect (sha256Hex ("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
            expect (sha256Hex (juce::String::repeatedString ("a", 64)) == "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");
            const auto proofA = makeProof(), proofB = makeProof();
            expect (proofA.length() == 64 && proofA.containsOnly ("0123456789abcdef") && proofA != proofB, "A proof is 64 lowercase hex characters, new each time.");
            expect (validBuildSlug ("kronos-beta-feedback-pilot-1") && ! validBuildSlug ("quiver-beta-feedback-pilot-1") && ! validBuildSlug ("kronos-beta-")
                    && ! validBuildSlug ("kronos-beta-Pilot") && ! validBuildSlug ("kronos-2.0.0"), "Only a Kronos beta slug is accepted.");
            expect (! (UploadConfig { "http://plugins.test", "https://api.test", "kronos-beta-1" }).usable()
                    && (UploadConfig { "https://plugins.test", "https://api.test", "kronos-beta-1" }).usable(), "Only https origins are usable.");
            expect (plainText ("a\x01" "b\r\nc", 100, true) == "a b c");
            expect (plainText (juce::String::fromUTF8 ("\xc3\xa9\xc3\xa9\xc3\xa9"), 5, false).getNumBytesAsUTF8() == 4, "Text is cut on a whole character.");
            expect (newestLines (juce::String::repeatedString ("0123456789 line\n", 8000), maxLogBytes).getNumBytesAsUTF8() <= static_cast<size_t> (maxLogBytes));
        }

        beginTest ("The log records what was done and nothing about whose work it was");
        const auto scratch = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("kronos-beta-tests-" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
        {
            const auto real = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
            expect (! log.folder().isAChildOf (real.getChildFile ("Logs")) && ! log.folder().isAChildOf (real.getChildFile ("Jack.Lion")),
                    "The tests never write to the tester's own log.");

            KronosAudioProcessor processor;
            processor.prepareToPlay (48000.0, 512);
            auto all = log.collect();
            expect (all.contains (buildMarker) && all.contains (juce::String ("Kronos ") + JucePlugin_VersionString + " beta"), "The session header names the build and carries the beta marker.");
            expect (all.contains ("instance created") && all.contains ("prepared: 48000 Hz"), "An instance says when it was made and how the host prepared it.");

            processor.betaSession.poll (true, true, false);
            processor.betaSession.poll (true, true, true);
            processor.betaSession.poll (true, false, true);
            processor.betaSession.poll (true, true, true);
            processor.betaSession.poll (false, false, true);
            all = log.collect();
            expect (all.contains ("tracking: on (Manual mode)") && all.contains ("mode: Auto") && all.contains ("auto: idle, not counting")
                    && all.contains ("auto: active again, counting") && all.contains ("tracking: paused"), "Tracking, the mode and Auto's idle state are logged as they change.");

            juce::MemoryBlock state;
            processor.getStateInformation (state);
            processor.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
            processor.setStateInformation ("not a state", 11);
            all = log.collect();
            expect (all.contains ("session state loaded: ") && all.contains ("session state refused: 11 bytes"), "State loads and refusals are logged by size.");

            // A backup has a project name and a folder: neither may reach the log.
            std::unique_ptr<juce::AudioProcessorEditor> base (processor.createEditor());
            auto* editor = dynamic_cast<KronosAudioProcessorEditor*> (base.get());
            editor->setMotionEnabled (false);
            editor->openSheet (KronosAudioProcessorEditor::Sheet::backup, false);
            if (auto* backup = dynamic_cast<BackupComponent*> (editor->getOpenSheet()))
            {
                backup->setProjectName ("Zebra Opus Seven");
                const auto target = scratch.getChildFile ("Private Client Folder").getChildFile ("Zebra Opus Seven.kronos");
                expect (backup->saveBackup (target), "The backup should be written.");
                juce::MemoryBlock saved;
                target.loadFileAsData (saved);
                expect (processor.restoreStateFromData (saved.getData(), static_cast<int> (saved.getSize())));
            }
            else
                expect (false, "The backup sheet should have opened.");

            base.reset();
            all = log.collect();
            expect (all.contains ("sheet opened: backup") && all.contains ("backup saved: ") && all.contains ("backup restored: ") && all.contains ("editor closed"),
                    "The editor, its sheets, a backup and a restore are logged.");
            expect (! all.containsIgnoreCase ("Zebra") && ! all.containsIgnoreCase ("Private Client") && ! all.contains (scratch.getFileName()),
                    "No project name and no folder is in the log.");
            expect (! all.contains (juce::SystemStats::getLogonName()) && ! all.contains (juce::SystemStats::getComputerName())
                    && ! all.contains (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName()),
                    "No user, computer or home folder is in the log.");
            expect (! all.contains (".kronos"), "No backup file name is in the log.");
        }
        expect (log.collect().contains ("instance closed"), "Closing an instance is logged.");

        beginTest ("A report is uploaded once, and only after it was approved in the portal");
        {
            struct Portal
            {
                juce::CriticalSection lock;
                juce::String openedUrl, state = "pending", submitted, statusBody;
                int opened = 0, statusCalls = 0, submitCalls = 0, authorizeAfter = 2;
                bool proofMatches = true, submitAnswers = true, earlySubmit = false;
                juce::String afterSubmit = "sent";
            } portal;

            KronosAudioProcessor processor;
            std::unique_ptr<juce::AudioProcessorEditor> base (processor.createEditor());
            auto* editor = dynamic_cast<KronosAudioProcessorEditor*> (base.get());
            editor->setMotionEnabled (false);
            editor->setVisible (true);

            const auto snapshotDir = juce::SystemStats::getEnvironmentVariable ("KRONOS_SNAPSHOT_DIR", {});
            const auto capture = [&] (const juce::String& name)
            {
                if (snapshotDir.isEmpty()) return;
                for (const auto width : { 600, 1200 })
                {
                    editor->setSize (width, width * 3 / 4);
                    editor->refreshNow();
                    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
                    juce::File file (juce::File (snapshotDir).getChildFile (name + "-" + juce::String (width) + ".png"));
                    file.deleteFile();
                    juce::FileOutputStream stream (file);
                    juce::PNGImageFormat().writeImageToStream (image, stream);
                }
                editor->setSize (600, 450);
            };

            auto& uploader = processor.betaSession.uploader;
            uploader.pollMs = 15;
            uploader.openBrowser = [&portal] (const juce::String& url) { const juce::ScopedLock guard (portal.lock); ++portal.opened; portal.openedUrl = url; return true; };
            uploader.post = [&portal] (const juce::String& url, const juce::String& json)
            {
                const juce::ScopedLock guard (portal.lock);
                const auto body = juce::JSON::parse (json);
                const auto challenge = portal.openedUrl.fromFirstOccurrenceOf ("#challenge=", false, false).upToFirstOccurrenceOf ("&", false, false);
                if (kronos::beta::sha256Hex (body["proof"].toString()) != challenge || body["proof"].toString().length() != 64) portal.proofMatches = false;
                const auto answer = [&portal] { return kronos::beta::Reply { 200, "{\"state\":\"" + portal.state + "\",\"reportId\":\"report-1\"}" }; };
                if (url.endsWith ("/v1/native/beta-feedback/status"))
                {
                    portal.statusBody = json;
                    if (++portal.statusCalls > portal.authorizeAfter && portal.state == "pending") portal.state = "authorized";
                    return answer();
                }
                ++portal.submitCalls;
                portal.submitted = json;
                if (! url.endsWith ("/v1/native/beta-feedback/submit") || portal.state != "authorized")
                {
                    portal.earlySubmit = true;
                    return kronos::beta::Reply { 403, "{\"code\":\"feedback_unavailable\",\"message\":\"no\"}" };
                }
                portal.state = portal.afterSubmit;
                return portal.submitAnswers ? answer() : kronos::beta::Reply {};
            };
            const auto reset = [&portal] (int authorizeAfter, bool answers, const char* after)
            {
                const juce::ScopedLock guard (portal.lock);
                portal.state = "pending"; portal.statusCalls = 0; portal.submitCalls = 0; portal.submitted = {};
                portal.authorizeAfter = authorizeAfter; portal.submitAnswers = answers; portal.afterSubmit = after;
            };

            // The way in is the menu's last item.
            editor->setMenuOpen (true);
            auto& item = editor->getControl (KronosAudioProcessorEditor::Control::reportItem);
            expect (item.isVisible() && item.getButtonText().startsWith ("Report a bug or idea"), "The menu ends with Report a bug or idea.");
            expect (item.getParentComponent()->getLocalBounds().contains (item.getBounds()), "The menu is tall enough to hold it.");
            capture ("beta-menu");
            dynamic_cast<KronosButton&> (item).onActivated();
            auto* sheet = dynamic_cast<ReportSheet*> (editor->getOpenSheet());
            expect (sheet != nullptr, "The item opens the report sheet.");
            if (sheet == nullptr) return;
            const auto waitFor = [&] (const std::function<bool()>& done)
            {
                for (int i = 0; i < 500 && ! done(); ++i) { juce::Thread::sleep (15); sheet->syncNow(); }
                return done();
            };
            capture ("beta-report-empty");

            // A build that names no server sends nothing.
            expect (! compiledUploadConfig().usable() || compiledUploadConfig().build == "kronos-beta-feedback-pilot-1", "A test build names no server, or the pilot's.");
            sheet->setUploadConfig ({});
            sheet->setText ("It stops counting.");
            sheet->send();
            expect (portal.opened == 0 && sheet->statusText().contains ("no report server"), "Without a server nothing is opened or sent.");
            sheet->setUploadConfig ({ "https://plugins.test", "https://api.test", "kronos-beta-feedback-pilot-1" });

            sheet->setText ({});
            sheet->send();
            expect (portal.opened == 0 && sheet->statusText().contains ("Write a line"), "An empty report is not started, and says why.");

            // Approved, sent.
            reset (8, true, "sent");
            sheet->setText ("The total jumped by an hour after my laptop slept.\nLive 12 on macOS.");
            expect (processor.betaSession.draft.startsWith ("The total jumped"), "What is being written is kept with the instance, not the sheet.");
            sheet->send();
            expect (portal.opened == 1 && portal.openedUrl.startsWith ("https://plugins.test/account/beta-feedback#challenge=")
                    && portal.openedUrl.endsWith ("&build=kronos-beta-feedback-pilot-1&kind=bug")
                    && portal.openedUrl.fromFirstOccurrenceOf ("#", false, false).length() < 200 && ! portal.openedUrl.contains ("total"),
                    "Send opens the portal with the challenge, the build and the kind, and nothing of the report: " + portal.openedUrl);
            expect (sheet->statusText().contains ("Approve this report in your browser") && sheet->sendLabel() == "Stop waiting", "The sheet says the next step is in the browser.");
            capture ("beta-report-waiting");
            expect (waitFor ([&] { return sheet->statusText().startsWith ("Sent"); }), "Once approved, the report is sent and the sheet says so: " + sheet->statusText());
            {
                const juce::ScopedLock guard (portal.lock);
                const auto report = juce::JSON::parse (portal.submitted);
                expect (portal.proofMatches && juce::JSON::parse (portal.statusBody).getDynamicObject()->getProperties().size() == 1,
                        "Every call proves itself with the proof behind the challenge, and a status call carries nothing else.");
                expect (portal.submitCalls == 1 && ! portal.earlySubmit && portal.statusCalls >= 9, "Nothing is uploaded before the approval, and it is uploaded once.");
                expect (report["build"].toString() == "kronos-beta-feedback-pilot-1" && report["kind"].toString() == "bug"
                        && report["summary"].toString() == "The total jumped by an hour after my laptop slept."
                        && report["details"].toString().startsWith ("The total jumped") && report["details"].toString().contains ("Live 12 on macOS.")
                        && report["details"].toString().contains (log.buildLine()), "The upload carries the build, the kind, a one-line summary and the words with the build under them.");
                const auto attached = report["log"].toString();
                expect (attached.startsWith (log.buildLine()) && attached.contains ("sheet opened: report") && attached.getNumBytesAsUTF8() <= static_cast<size_t> (maxLogBytes)
                        && portal.submitted.getNumBytesAsUTF8() <= static_cast<size_t> (maxBodyBytes) && report.getDynamicObject()->getProperties().size() == 6,
                        "The log goes as plain text within the server's limits, with no other field.");
                expect (! attached.containsIgnoreCase ("Zebra") && ! attached.contains (juce::SystemStats::getLogonName()), "The attached log names no project and no user.");
            }
            expect (sheet->writtenText().isEmpty() && processor.betaSession.draft.isEmpty() && uploader.state().stage == Uploader::Stage::idle
                    && sheet->sendLabel() == "Send report", "A sent report clears the box, ready for the next.");
            expect (log.collect().contains ("waiting for approval in the portal") && log.collect().contains ("report: sent, report report-1"), "The log records the report's journey.");
            capture ("beta-report-sent");

            // A bug cannot go without its log; a feature request can.
            sheet->setText ("It crackles.");
            sheet->setAttachLog (false);
            sheet->send();
            expect (portal.opened == 1 && sheet->statusText().contains ("travels with the log"), "A bug report without the log is not started, and says why.");
            reset (1, true, "sent");
            sheet->setKind (false);
            sheet->setText ("A weekly total.");
            sheet->send();
            expect (waitFor ([&] { return sheet->statusText().startsWith ("Sent"); }), "A feature request goes without the log.");
            {
                const juce::ScopedLock guard (portal.lock);
                const auto report = juce::JSON::parse (portal.submitted);
                expect (portal.openedUrl.endsWith ("&kind=feature") && report["kind"].toString() == "feature" && ! report.hasProperty ("log") && portal.submitCalls == 1,
                        "It is marked a feature request and carries no log.");
            }
            sheet->setKind (true);
            sheet->setAttachLog (true);

            // The upload gets no answer, and the server cannot say whether the mail went.
            reset (1, false, "unknown");
            sheet->setText ("The window went blank.");
            sheet->send();
            expect (waitFor ([&] { return sheet->statusText().contains ("could not be confirmed"); }), "An unconfirmed delivery is reported as such: " + sheet->statusText());
            juce::Thread::sleep (200);
            sheet->syncNow();
            expect (portal.submitCalls == 1 && sheet->writtenText() == "The window went blank." && ! uploader.state().busy(), "It is not sent again, and the words are kept.");

            // The upload never reached the server.
            reset (1, false, "authorized");
            uploader.unreachedMs = 150;
            sheet->send();
            expect (waitFor ([&] { return sheet->statusText().contains ("most likely not sent"); }) && portal.submitCalls == 1, "An upload the server never received is reported, and not repeated.");
            uploader.unreachedMs = 45000;

            // Refused by the server.
            reset (1, true, "sent");
            const auto portalPost = uploader.post;
            uploader.post = [portalPost] (const juce::String& url, const juce::String& json)
            {
                if (url.endsWith ("/submit")) return kronos::beta::Reply { 403, "{\"code\":\"beta_required\",\"message\":\"no\"}" };
                return portalPost (url, json);
            };
            sheet->send();
            expect (waitFor ([&] { return sheet->statusText().startsWith ("Not sent"); }) && sheet->writtenText().isNotEmpty(), "A refusal says so and keeps the words: " + sheet->statusText());
            uploader.post = portalPost;

            // Never approved: nothing is uploaded.
            reset (1000000, true, "sent");
            uploader.windowMs = 250;
            sheet->send();
            expect (waitFor ([&] { return sheet->statusText().contains ("not approved within"); }) && portal.submitCalls == 0, "A report nobody approved is never uploaded.");
            uploader.windowMs = 10 * 60 * 1000;

            // The sheet may close while the tester is in the browser; waiting can be stopped.
            sheet->send();
            juce::Thread::sleep (120);
            expect (uploader.state().stage == Uploader::Stage::approving, "It waits while the tester is in the browser.");
            editor->openSheet (KronosAudioProcessorEditor::Sheet::about, false);
            juce::Thread::sleep (60);
            editor->openSheet (KronosAudioProcessorEditor::Sheet::report, false);
            sheet = dynamic_cast<ReportSheet*> (editor->getOpenSheet());
            expect (sheet != nullptr && sheet->statusText().contains ("Approve this report") && sheet->writtenText() == "The window went blank." && sheet->sendLabel() == "Stop waiting",
                    "Reopening the sheet shows the report still waiting, with its words.");
            if (sheet == nullptr) return;
            sheet->setUploadConfig ({ "https://plugins.test", "https://api.test", "kronos-beta-feedback-pilot-1" });
            uploader.cancel();
            expect (waitFor ([&] { return uploader.state().stage == Uploader::Stage::idle && sheet->statusText().startsWith ("Stopped. Nothing was sent"); }) && portal.submitCalls == 0,
                    "Stop waiting ends it with nothing uploaded, and says so: " + sheet->statusText());

            // Export alone, and a second look in the light theme.
            const auto exported = scratch.getChildFile ("exported.txt");
            scratch.createDirectory();
            expect (sheet->exportLog (exported) && exported.loadFileAsString().startsWith ("Kronos beta log, exported ") && exported.loadFileAsString().contains ("sheet opened: report"),
                    "Export log saves the whole log with the build and the system on top.");
            expect (portal.submitCalls == 0, "Exporting sends nothing.");
            sheet->setText ("The total jumped by an hour after my laptop slept.");
            capture ("beta-report");
            processor.setDarkMode (false);
            capture ("beta-report-light");
            processor.setDarkMode (true);

            uploader.openBrowser = [] (const juce::String&) { return false; };
            uploader.post = [] (const juce::String&, const juce::String&) { return kronos::beta::Reply {}; };
        }
        scratch.deleteRecursively();
    }
};

KronosBetaFeedbackTests kronosBetaFeedbackTests;
}
