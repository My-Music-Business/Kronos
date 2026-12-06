// Beta testers' builds only. This file is not in the project: PluginProcessor.cpp includes it when
// KRONOS_BETA_DIAGNOSTICS is set, so a regular build never compiles a line of it.
#include "KronosBeta.h"
#include "JucePluginDefines.h"
#include <array>
#include <cstdint>
#include <vector>
#if JUCE_WINDOWS
 #include <windows.h>
 #include <bcrypt.h>
 #pragma comment (lib, "bcrypt.lib")
#elif JUCE_LINUX
 #include <sys/random.h>
#else
 #include <stdlib.h>
#endif

// The report server is named by the build, never by the source: a host name and the agreed release
// slug, given as bare words (KRONOS_BETA_FEEDBACK_API_HOST=example.org KRONOS_BETA_FEEDBACK_BUILD=kronos-beta-x).
// Bare words, because a quoted https:// address does not survive a compiler's command line; the
// scheme is always https.
#define KRONOS_BETA_TEXT2(x) #x
#define KRONOS_BETA_TEXT(x) KRONOS_BETA_TEXT2 (x)
#ifndef KRONOS_BETA_FEEDBACK_PORTAL_HOST
 #define KRONOS_BETA_FEEDBACK_PORTAL_HOST plugins.jacklionaudio.com
#endif

namespace kronos::beta
{
const char* const buildMarker = "KRONOS-BETA-DIAGNOSTICS-BUILD";
const char* const reportAddress = "hello@jacklionaudio.com";

namespace
{
juce::String compiledBuild()
{
   #ifdef KRONOS_BETA_FEEDBACK_BUILD
    return KRONOS_BETA_TEXT (KRONOS_BETA_FEEDBACK_BUILD);
   #else
    return {};
   #endif
}

juce::String compiledApi()
{
   #ifdef KRONOS_BETA_FEEDBACK_API_HOST
    return juce::String ("https://") + KRONOS_BETA_TEXT (KRONOS_BETA_FEEDBACK_API_HOST);
   #else
    return {};
   #endif
}

bool envOn (const char* key) { return juce::SystemStats::getEnvironmentVariable (key, "0") == "1"; }

juce::File logFolder()
{
    // The tests, and anyone who wants the log elsewhere, name the folder.
    const auto named = juce::SystemStats::getEnvironmentVariable ("KRONOS_BETA_LOG_DIR", {});
    if (named.isNotEmpty()) return juce::File (named);
    if (envOn ("KRONOS_TEST_MODE") || envOn ("KRONOS_RUN_TESTS"))
        return juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("kronos-beta-test-log");
    const auto data = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    return data.getChildFile ("Logs/Jack.Lion/Kronos");            // ~/Library/Logs, where Console looks
   #else
    return data.getChildFile ("Jack.Lion/Kronos/Logs");
   #endif
}

juce::String stamp()
{
    const auto now = juce::Time::getCurrentTime();
    return now.formatted ("%Y-%m-%d %H:%M:%S") + "." + juce::String (now.getMilliseconds()).paddedLeft ('0', 3);
}

const char* const currentName = "kronos-beta.log";
const char* const previousName = "kronos-beta.previous.log";
const char* const sessionStart = "==== session start";
const char* const sessionEnd = "==== session end";
}

//==============================================================================
Log& Log::get()
{
    static Log log;
    return log;
}

Log::Log() : directory (logFolder()) {}

juce::File Log::file() const { return directory.getChildFile (currentName); }

juce::String Log::buildLine() const
{
    const auto slug = compiledBuild();
    return juce::String ("Kronos ") + JucePlugin_VersionString + " beta (" + (slug.isNotEmpty() ? slug : juce::String ("no report server")) + ")";
}

juce::String Log::systemLine() const
{
    // The host and the kind of machine. Never the computer's or the user's name.
    const juce::PluginHostType host;
    const auto hostFile = juce::File::getSpecialLocation (juce::File::hostApplicationPath).getFileNameWithoutExtension();
    return juce::String (host.getHostDescription()) + " (" + hostFile + ") on " + juce::SystemStats::getOperatingSystemName()
         + ", " + juce::SystemStats::getCpuModel().trim() + ", " + juce::String (juce::SystemStats::getNumCpus()) + " cores, "
         + juce::String (juce::SystemStats::getMemorySizeInMegabytes() / 1024) + " GB";
}

void Log::append (const juce::String& text)
{
    juce::FileOutputStream out (file());
    if (! out.openedOk()) return;   // a log that cannot be written must never get in the plugin's way
    out.writeText (text, false, false, "\n");
}

void Log::open()
{
    directory.createDirectory();
    const auto current = file();
    bool unclosed = false;
    if (current.existsAsFile())
    {
        // Did the session before this one close its instances? If not, the host went down with them.
        juce::FileInputStream in (current);
        if (in.openedOk())
        {
            const auto size = in.getTotalLength();
            in.setPosition (juce::jmax<juce::int64> (0, size - 16384));
            const auto tail = in.readEntireStreamAsString();
            unclosed = tail.lastIndexOf (sessionStart) > tail.lastIndexOf (sessionEnd);
        }
        if (current.getSize() > rotateAt)
        {
            const auto previous = directory.getChildFile (previousName);
            previous.deleteFile();
            current.moveFileTo (previous);
        }
    }
    append (juce::String (sessionStart) + " " + stamp() + "  " + buildLine() + "  " + buildMarker + "\n"
            + "     " + systemLine() + "\n"
            + (unclosed ? "     the session before this one did not close its instances: the host may have crashed or been force quit\n" : ""));
}

void Log::write (const juce::String& line)
{
    const juce::ScopedLock guard (lock);
    if (! sessionOpen) { sessionOpen = true; open(); }
    if (++writesSinceCheck >= 400)
    {
        // A long session rolls over too, keeping the file it leaves as the previous one.
        writesSinceCheck = 0;
        if (file().getSize() > rotateAt)
        {
            const auto previous = directory.getChildFile (previousName);
            previous.deleteFile();
            file().moveFileTo (previous);
            append (juce::String (sessionStart) + " " + stamp() + "  (continued)  " + buildLine() + "\n");
        }
    }
    append (stamp() + "  " + line.replaceCharacters ("\r\n", "  ") + "\n");
}

void Log::instanceClosed()
{
    if (--openInstances > 0) return;
    const juce::ScopedLock guard (lock);
    if (sessionOpen) append (juce::String (sessionEnd) + " " + stamp() + "  every instance closed\n");
    sessionOpen = false;   // the next instance in this process starts a session of its own
}

juce::String Log::collect (int maxBytes) const
{
    const juce::ScopedLock guard (lock);
    juce::String all;
    const auto previous = directory.getChildFile (previousName);
    if (previous.existsAsFile()) all << previous.loadFileAsString();
    if (file().existsAsFile()) all << file().loadFileAsString();
    if (all.getNumBytesAsUTF8() <= static_cast<size_t> (maxBytes)) return all;
    auto kept = all.substring (all.length() - maxBytes);
    return "(the start of the log is left out)\n" + kept.fromFirstOccurrenceOf ("\n", false, false);
}

bool Log::exportTo (const juce::File& target, const juce::String& preface) const
{
    return target.replaceWithText (preface + collect(), false, false, "\n");
}

//==============================================================================
Session::Session (int wrapperType)
{
    static const char* const formats[] = { "?", "VST", "VST3", "AU", "AUv3", "AAX", "Standalone", "Unity", "LV2" };
    prefix = "[#" + juce::String (Log::get().nextInstance()) + " " + formats[juce::jlimit (0, 8, wrapperType)] + "] ";
    uploader.note = [this] (const juce::String& line) { event (line); };
    event ("instance created");
}

Session::~Session()
{
    uploader.shutDown();
    event ("instance closed");
    Log::get().instanceClosed();
}

void Session::event (const juce::String& text) { Log::get().write (prefix + text); }

void Session::poll (bool tracking, bool counting, bool autoMode)
{
    // The timer this is called from is what Kronos counts with, so a late tick matters: the machine
    // slept, or the host held the message thread.
    const auto now = juce::Time::getMillisecondCounter();
    if (lastPollMs != 0 && now - lastPollMs > 5000)
        event ("timer: " + juce::String ((now - lastPollMs) / 1000) + " s since the last tick (the computer slept, or the host was busy)");
    lastPollMs = now;

    if (lastAuto != static_cast<int> (autoMode) && lastAuto != -1) event (juce::String ("mode: ") + (autoMode ? "Auto" : "Manual"));
    if (lastTracking != static_cast<int> (tracking)) event (juce::String ("tracking: ") + (tracking ? "on" : "paused") + (lastTracking == -1 ? juce::String (autoMode ? " (Auto mode)" : " (Manual mode)") : juce::String()));
    else if (tracking && lastCounting != static_cast<int> (counting) && lastCounting != -1) event (counting ? "auto: active again, counting" : "auto: idle, not counting");
    lastTracking = tracking; lastCounting = counting; lastAuto = autoMode;
}

//==============================================================================
bool validBuildSlug (const juce::String& slug)
{
    // The server's own rule for this product: kronos-beta-[a-z0-9][a-z0-9.-]{0,58}
    const juce::String head = "kronos-beta-";
    if (! slug.startsWith (head)) return false;
    const auto rest = slug.substring (head.length());
    if (rest.isEmpty() || rest.length() > 59 || ! rest.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789.-")) return false;
    return rest[0] != '.' && rest[0] != '-';
}

bool UploadConfig::usable() const
{
    return portal.startsWith ("https://") && api.startsWith ("https://") && ! portal.endsWith ("/") && ! api.endsWith ("/") && validBuildSlug (build);
}

UploadConfig compiledUploadConfig()
{
    return { juce::String ("https://") + KRONOS_BETA_TEXT (KRONOS_BETA_FEEDBACK_PORTAL_HOST), compiledApi(), compiledBuild() };
}

juce::String sha256Hex (const juce::String& ascii)
{
    static constexpr std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
    const auto rotr = [] (std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    std::array<std::uint32_t, 8> h { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    std::vector<std::uint8_t> data (reinterpret_cast<const std::uint8_t*> (ascii.toRawUTF8()), reinterpret_cast<const std::uint8_t*> (ascii.toRawUTF8()) + ascii.getNumBytesAsUTF8());
    const std::uint64_t bits = static_cast<std::uint64_t> (data.size()) * 8;
    data.push_back (0x80);
    while (data.size() % 64 != 56) data.push_back (0);
    for (int i = 7; i >= 0; --i) data.push_back (static_cast<std::uint8_t> (bits >> (i * 8)));
    for (size_t block = 0; block < data.size(); block += 64)
    {
        std::uint32_t w[64];
        for (size_t i = 0; i < 16; ++i)
            w[i] = (static_cast<std::uint32_t> (data[block + i * 4]) << 24) | (static_cast<std::uint32_t> (data[block + i * 4 + 1]) << 16)
                 | (static_cast<std::uint32_t> (data[block + i * 4 + 2]) << 8) | static_cast<std::uint32_t> (data[block + i * 4 + 3]);
        for (size_t i = 16; i < 64; ++i)
        {
            const auto s0 = rotr (w[i - 15], 7) ^ rotr (w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = rotr (w[i - 2], 17) ^ rotr (w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        auto v = h;
        for (size_t i = 0; i < 64; ++i)
        {
            const auto s1 = rotr (v[4], 6) ^ rotr (v[4], 11) ^ rotr (v[4], 25), ch = (v[4] & v[5]) ^ (~v[4] & v[6]);
            const auto t1 = v[7] + s1 + ch + k[i] + w[i];
            const auto s0 = rotr (v[0], 2) ^ rotr (v[0], 13) ^ rotr (v[0], 22), maj = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
            v = { t1 + s0 + maj, v[0], v[1], v[2], v[3] + t1, v[4], v[5], v[6] };
        }
        for (size_t i = 0; i < 8; ++i) h[i] += v[i];
    }
    juce::String hex;
    for (auto word : h) hex << juce::String::toHexString (static_cast<juce::int64> (word)).paddedLeft ('0', 8);
    return hex;
}

juce::String makeProof()
{
    std::uint8_t bytes[32] = {};
   #if JUCE_WINDOWS
    if (BCryptGenRandom (nullptr, bytes, sizeof (bytes), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) return {};
   #elif JUCE_LINUX
    if (getrandom (bytes, sizeof (bytes), 0) != static_cast<ssize_t> (sizeof (bytes))) return {};
   #else
    arc4random_buf (bytes, sizeof (bytes));
   #endif
    return juce::String::toHexString (bytes, static_cast<int> (sizeof (bytes)), 0);
}

juce::String plainText (const juce::String& text, int maxBytes, bool oneLine)
{
    juce::String out;
    out.preallocateBytes (static_cast<size_t> (juce::jmin (maxBytes, static_cast<int> (text.getNumBytesAsUTF8()))) + 8);
    int bytes = 0;
    for (auto p = text.getCharPointer(); ! p.isEmpty(); ++p)
    {
        auto c = *p;
        if (c == '\r') continue;
        if (c == '\n' && oneLine) c = ' ';
        if ((c < 0x20 && c != '\n' && c != '\t') || c == 0x7f) c = ' ';
        const int size = static_cast<int> (juce::CharPointer_UTF8::getBytesRequiredFor (c));
        if (bytes + size > maxBytes) break;
        bytes += size;
        out << juce::String::charToString (c);
    }
    return out;
}

juce::String newestLines (const juce::String& log, int maxBytes)
{
    const auto clean = plainText (log, 1 << 30, false);
    if (static_cast<int> (clean.getNumBytesAsUTF8()) <= maxBytes) return clean;
    const juce::String head = "(the start of the log is left out)\n";
    // Characters are at least a byte each, so the last maxBytes characters are a safe first cut.
    auto tail = clean.substring (clean.length() - (maxBytes - static_cast<int> (head.length())));
    while (static_cast<int> (tail.getNumBytesAsUTF8()) > maxBytes - head.length()) tail = tail.substring (tail.length() / 16 + 1);
    return head + tail.fromFirstOccurrenceOf ("\n", false, false);
}

namespace
{
Reply postJson (const juce::String& url, const juce::String& json)
{
    Reply reply;
    int status = 0;
    const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                             .withExtraHeaders ("Content-Type: application/json")
                             .withConnectionTimeoutMs (15000)
                             .withNumRedirectsToFollow (0)      // an answer from anywhere else is no answer
                             .withStatusCode (&status)
                             .withHttpRequestCmd ("POST");
    if (auto stream = juce::URL (url).withPOSTData (json).createInputStream (options))
    {
        reply.body = stream->readEntireStreamAsString();
        reply.status = status;
    }
    return reply;
}
}

Uploader::Uploader() : juce::Thread ("Kronos beta report")
{
    post = postJson;
    openBrowser = [] (const juce::String& url) { return juce::Process::openDocument (url, {}); };
}

Uploader::~Uploader() { shutDown(); }

void Uploader::shutDown()
{
    signalThreadShouldExit();
    notify();
    stopThread (20000);
}

Uploader::State Uploader::state() const { const juce::ScopedLock guard (lock); return current; }

void Uploader::set (Stage stage, const juce::String& message, const juce::String& reportId)
{
    const juce::ScopedLock guard (lock);
    current = { stage, message, reportId };
}

void Uploader::acknowledge()
{
    const juce::ScopedLock guard (lock);
    if (! current.busy()) current = {};
}

void Uploader::cancel()
{
    if (handedOver.load()) return;   // the server has it: the outcome is still wanted
    signalThreadShouldExit();
    notify();
}

bool Uploader::begin (const UploadConfig& where, const Report& what)
{
    if (isThreadRunning() || state().busy()) return false;
    stopThread (1000);
    const auto fresh = makeProof();
    if (fresh.length() != 64) { set (Stage::failed, "This computer gave no secure random number, so the report was not started. Export the log instead."); return false; }
    config = where; report = what; proof = fresh; handedOver = false;
    const auto url = config.portal + "/account/beta-feedback#challenge=" + sha256Hex (proof) + "&build=" + config.build + "&kind=" + (report.bug ? "bug" : "feature");
    if (! openBrowser || ! openBrowser (url)) { set (Stage::failed, "Your browser could not be opened. Export the log instead."); return false; }
    set (Stage::approving, "Approve this report in your browser: sign in to the Plugins portal and press Authorize report. Waiting...");
    if (note) note ("report: " + juce::String (report.bug ? "bug" : "feature request") + " waiting for approval in the portal, " + juce::String (report.details.length())
                    + " characters, log " + (report.withLog ? "attached" : "left out"));
    startThread();
    return true;
}

juce::String Uploader::stateOf (const Reply& reply, juce::String* reportId, juce::String* code)
{
    const auto parsed = juce::JSON::parse (reply.body);
    if (code != nullptr) *code = parsed.getProperty ("code", {}).toString();
    if (reply.status != 200) return {};
    if (reportId != nullptr) *reportId = parsed.getProperty ("reportId", {}).toString();
    return parsed.getProperty ("state", {}).toString();
}

void Uploader::run()
{
    const auto started = juce::Time::getMillisecondCounter();
    const auto left = [&] { return windowMs - static_cast<int> (juce::Time::getMillisecondCounter() - started); };
    const auto status = [&] (juce::String* id)
    {
        auto* object = new juce::DynamicObject();
        const juce::var holder (object);
        object->setProperty ("proof", proof);
        return stateOf (post (config.api + "/v1/native/beta-feedback/status", juce::JSON::toString (holder, true)), id);
    };
    const auto say = [&] (const juce::String& line) { if (note) note (line); };

    // 1. Wait for the tester's approval. Nothing but the proof has left the computer so far.
    bool authorized = false;
    while (! threadShouldExit() && left() > 0)
    {
        juce::String id;
        const auto now = status (&id);
        if (now == "authorized") { authorized = true; break; }
        if (now == "sent") { set (Stage::sent, "Sent. Thank you.", id); return; }                 // only if this proof was already used
        if (now == "dispatching" || now == "unknown") { authorized = false; handedOver = true; break; }
        wait (pollMs);
    }
    if (threadShouldExit() && ! handedOver.load())
    {
        set (Stage::expired, "Stopped. Nothing was sent, and your words are kept.");
        say ("report: waiting stopped before approval; nothing was sent");
        return;
    }
    if (! authorized && ! handedOver.load())
    {
        set (Stage::expired, "The report was not approved within ten minutes, so nothing was sent. Your words are kept: press Send report to try again.");
        say ("report: not approved in time; nothing was sent");
        return;
    }

    // 2. Submit once.
    juce::String id, code, outcome;
    if (authorized)
    {
        set (Stage::sending, "Approved. Sending...");
        handedOver = true;
        auto* body = new juce::DynamicObject();
        const juce::var holder (body);
        body->setProperty ("proof", proof);
        body->setProperty ("build", config.build);
        body->setProperty ("kind", report.bug ? "bug" : "feature");
        body->setProperty ("summary", report.summary);
        body->setProperty ("details", report.details);
        auto log = report.log;
        if (report.withLog) body->setProperty ("log", log);
        auto json = juce::JSON::toString (holder, true);
        while (report.withLog && static_cast<int> (json.getNumBytesAsUTF8()) > maxBodyBytes && log.length() > 1024)
        {
            // Escaping can swell a log past the whole message's limit: give up its oldest lines.
            log = newestLines (log, static_cast<int> (log.getNumBytesAsUTF8()) * 3 / 4);
            body->setProperty ("log", log);
            json = juce::JSON::toString (holder, true);
        }
        const auto reply = post (config.api + "/v1/native/beta-feedback/submit", json);
        outcome = stateOf (reply, &id, &code);
        if (reply.status >= 400 && reply.status < 500)
        {
            // Refused outright: the server took nothing, so the tester may fix it and start a fresh report.
            const auto why = code == "beta_required"   ? "The account that approved it is not able to send beta reports."
                           : code == "sensitive_log"   ? "The log looked as if it held a credential, so it was refused. Send without the log, and tell us."
                           : code == "feedback_unavailable" ? "The approval was no longer valid."
                                                       : "The server did not accept it (" + (code.isNotEmpty() ? code : juce::String (reply.status)) + ").";
            set (Stage::refused, "Not sent. " + juce::String (why) + " Your words are kept.");
            say ("report: refused by the server, " + (code.isNotEmpty() ? code : juce::String (reply.status)));
            return;
        }
    }

    // 3. No clear answer: ask what became of this same report until the window ends. Never send again.
    int untouched = 0;
    while (outcome != "sent" && outcome != "unknown" && ! threadShouldExit() && left() > 0)
    {
        wait (pollMs);
        outcome = status (&id);
        if (outcome == "pending") break;   // the authorization is gone and no send was recorded
        // Still only authorized long after the hand-over: the server never received it.
        if (outcome == "authorized" && ++untouched * pollMs >= unreachedMs)
        {
            set (Stage::unconfirmed, "The server did not answer, so the report was most likely not sent. It will not be sent again by itself. "
                                     "Your words are kept: try again later, or export the log and email it.", id);
            say ("report: no answer from the server after approval; most likely not sent");
            return;
        }
    }
    if (outcome == "sent")
    {
        set (Stage::sent, "Sent. Thank you.", id);
        say ("report: sent" + (id.isNotEmpty() ? ", report " + id : juce::String()));
        return;
    }
    set (Stage::unconfirmed, "Handed over, but its delivery could not be confirmed. It will not be sent again by itself. "
                             "Your words are kept: export the log and email it if you hear nothing.", id);
    say ("report: delivery not confirmed" + (id.isNotEmpty() ? ", report " + id : juce::String()));
}
}
