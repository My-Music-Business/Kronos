#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <functional>

// Only compiled into beta testers' builds (KRONOS_BETA_DIAGNOSTICS). See KronosBetaNote.h.
namespace kronos::beta
{
// In every beta binary and no other: scripts/check-no-beta-diagnostics.sh looks for it.
extern const char* const buildMarker;
extern const char* const reportAddress;

//==============================================================================
// One log for the whole process: every instance and every format writes to the same file. It holds
// what was done in Kronos, the host and the kind of system. It never holds audio, a project or
// session name, a file path, a user or computer name, or tracked dates. Never for the audio thread.
class Log
{
public:
    static Log& get();

    void write (const juce::String& line);
    juce::File file() const;
    juce::File folder() const { return directory; }
    juce::String buildLine() const;        // "Kronos 2.0.0 beta (kronos-beta-feedback-pilot-1)"
    juce::String systemLine() const;       // host, OS and the kind of machine
    int nextInstance() { ++openInstances; return ++ids; }
    void instanceClosed();

    // The previous file's end and the whole current file, newest last, at most maxBytes.
    juce::String collect (int maxBytes = 1500000) const;
    bool exportTo (const juce::File& target, const juce::String& preface) const;

    static constexpr juce::int64 rotateAt = 1024 * 1024;

private:
    Log();
    void open();
    void append (const juce::String& text);

    mutable juce::CriticalSection lock;
    juce::File directory;
    std::atomic<int> ids { 0 }, openInstances { 0 };
    bool sessionOpen = false;
    int writesSinceCheck = 0;
};

//==============================================================================
// Sending a report through the Plugins portal: the tester approves one report in their browser, signed
// in to their own account, and only then does the plugin upload it. Nothing is uploaded before that
// approval, a report is submitted once, and a send that cannot be confirmed is never repeated by itself.
struct UploadConfig
{
    juce::String portal;   // where the tester approves, https://plugins.jacklionaudio.com
    juce::String api;      // the Plugins API origin
    juce::String build;    // the agreed release slug, kronos-beta-...
    bool usable() const;   // all three present, https, and a well-formed slug
};
UploadConfig compiledUploadConfig();   // from the build's definitions; not usable unless they were given

juce::String sha256Hex (const juce::String& ascii);
juce::String makeProof();                                   // 64 hex characters from the system's secure random source
bool validBuildSlug (const juce::String&);

// What the server limits a report to.
constexpr int maxSummaryBytes = 160, maxDetailsBytes = 8000, maxLogBytes = 48 * 1024, maxBodyBytes = 96 * 1024;
juce::String plainText (const juce::String&, int maxBytes, bool oneLine);   // control characters out, cut on a whole character
juce::String newestLines (const juce::String& log, int maxBytes);           // the end of a log, from the start of a line

struct Reply { int status = 0; juce::String body; };   // status 0: no answer

class Uploader final : private juce::Thread
{
public:
    enum class Stage { idle, approving, sending, sent, unconfirmed, expired, refused, failed };
    struct State
    {
        Stage stage = Stage::idle;
        juce::String message, reportId;
        bool busy() const { return stage == Stage::approving || stage == Stage::sending; }
    };
    struct Report { bool bug = true; juce::String summary, details, log; bool withLog = true; };

    Uploader();
    ~Uploader() override;

    // Opens the portal for approval and starts waiting. False, with nothing opened, if one is in flight.
    bool begin (const UploadConfig&, const Report&);
    void cancel();            // stops waiting; never after the report has been handed to the server
    State state() const;
    void acknowledge();       // back to idle once the outcome has been shown
    void shutDown();          // before whatever `note` writes to goes away
    bool isRunning() const { return isThreadRunning(); }

    // Replaceable, so the tests reach neither a browser nor a server.
    std::function<bool (const juce::String& url)> openBrowser;
    std::function<Reply (const juce::String& url, const juce::String& json)> post;
    std::function<void (const juce::String&)> note;      // lines for the log
    int pollMs = 3000, windowMs = 10 * 60 * 1000, unreachedMs = 45000;

private:
    void run() override;
    void set (Stage, const juce::String& message, const juce::String& reportId = {});
    static juce::String stateOf (const Reply&, juce::String* reportId = nullptr, juce::String* code = nullptr);

    mutable juce::CriticalSection lock;
    State current;
    UploadConfig config;
    Report report;
    juce::String proof;
    std::atomic<bool> handedOver { false };
};

//==============================================================================
// One for each plugin instance: who is talking in the log, the report being written, and its send.
// A report outlives the editor window, because the tester is in their browser approving it.
class Session
{
public:
    explicit Session (int wrapperType);
    ~Session();

    void event (const juce::String& text);     // any thread but the audio thread
    juce::String tag() const { return prefix; }

    // Once a second from the processor's timer: says what changed without anyone having to report it.
    void poll (bool tracking, bool counting, bool autoMode);

    juce::String draft;
    bool draftIsBug = true;
    Uploader uploader;

private:
    juce::String prefix;
    int lastTracking = -1, lastCounting = -1, lastAuto = -1;
    juce::uint32 lastPollMs = 0;
};
}
