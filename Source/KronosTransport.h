#pragma once
#include <JuceHeader.h>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <atomic>
#include <cstring>
#include "KronosSignedLicence.h"

namespace kronos::transport
{
struct Reply { bool complete=false; int status=0; juce::String body; };
enum class Operation { activate, update };

// Called only on a worker thread. The explicit watchdog also cancels a blocking body read,
// rather than applying the connection timeout to the handshake alone.
inline Reply post(Operation operation,const juce::var& value)
{
    const auto path=operation==Operation::activate ? "/v1/native/activate" : "/v1/native/update";
    const auto address=juce::String(signedLicence::apiOrigin)+path;
    juce::WebInputStream stream(juce::URL(address).withPOSTData(juce::JSON::toString(value,true)),true);
    stream.withCustomRequestCommand("POST").withExtraHeaders("Content-Type: application/json\r\nAccept: application/json\r\n")
          .withConnectionTimeout(4000).withNumRedirectsToFollow(0);
    std::mutex mutex;
    std::condition_variable wake;
    bool done=false;
    std::atomic<bool> timedOut { false };
    std::thread watchdog;
    try {
        watchdog=std::thread([&] {
            std::unique_lock<std::mutex> lock(mutex);
            if (!wake.wait_for(lock,std::chrono::seconds(4),[&] { return done; })) {
                timedOut=true;
                lock.unlock();
                stream.cancel();
            }
        });
    } catch (...) { return {}; }
    Reply reply;
    try {
        if (stream.connect(nullptr)) {
            const auto status=stream.getStatusCode();
            const auto type=stream.getResponseHeaders()["Content-Type"].upToFirstOccurrenceOf(";",false,false).trim();
            if (((status>=200 && status<300) || (status>=400 && status<600)) && type.equalsIgnoreCase("application/json") && stream.getTotalLength()<=8192) {
                juce::MemoryOutputStream content;
                const auto size=content.writeFromInputStream(stream,8193);
                if (size>0 && size<=8192 && !stream.isError() && std::memchr(content.getData(),0,static_cast<size_t>(size))==nullptr)
                    reply={true,status,juce::String::fromUTF8(static_cast<const char*>(content.getData()),static_cast<int>(size))};
            }
        }
    } catch (...) { reply={}; }
    {
        const std::lock_guard<std::mutex> lock(mutex);
        done=true;
    }
    wake.notify_one();
    watchdog.join();
    if (timedOut.load()) return {};
    return reply;
}
}
