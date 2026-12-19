#pragma once

#include "KronosSignedLicence.h"
#include "KronosTransport.h"

namespace kronos::updates
{
// Native release metadata uses the full beta version, not JUCE's three-part plugin version.
inline juce::Array<int> versionParts(const juce::String& version)
{
    const auto parts = juce::StringArray::fromTokens(version, ".", "");
    if (parts.size() != 4 || parts[0] != "2" || !parts[2].endsWith("-beta")) return {};
    const juce::StringArray fields { parts[0], parts[1], parts[2].dropLastCharacters(5), parts[3] };
    juce::Array<int> numbers;
    for (const auto& field : fields)
    {
        if (field.isEmpty() || field.length() > 4 || !field.containsOnly("0123456789")) return {};
        numbers.add(field.getIntValue());
    }
    if (numbers[3] <= 0 || parts[3].startsWithChar('0')) return {};
    return numbers;
}

inline bool newer(const juce::String& candidate, const juce::String& installed)
{
    const auto a=versionParts(candidate), b=versionParts(installed);
    if (a.size()!=4 || b.size()!=4) return false;
    for (int i=0;i<4;++i)
        if (a[i]!=b[i]) return a[i]>b[i];
    return false;
}

inline bool due(juce::int64 previous,juce::int64 now)
{
    constexpr juce::int64 day=24*60*60*1000;
    return previous<=0 || now<previous || now-previous>=day;
}

struct Answer { bool valid=false; juce::String version, notes, envelope; };

inline juce::String currentVersion()
{
   #ifdef KRONOS_BETA_VERSION
    return KRONOS_BETA_VERSION;
   #else
    return {}; // development builds have no published beta channel
   #endif
}
inline juce::String platform()
{
   #if JUCE_MAC
    return "macos";
   #elif JUCE_WINDOWS
    return "windows";
   #else
    return {};
   #endif
}

inline Answer verify(const juce::String& envelope, const juce::String& platform,
                     juce::int64 now, const juce::String& trustedHex = signedLicence::publicHex)
{
    const auto value=signedLicence::verifiedPayload(envelope,trustedHex);
    if (!signedLicence::exactProperties(value,9) || !value["schema"].isInt() || int(value["schema"])!=1
        || !value["kind"].isString() || value["kind"].toString()!="update"
        || !value["product"].isString() || value["product"].toString()!="kronos"
        || !value["platform"].isString() || value["platform"].toString()!=platform
        || !value["channel"].isString() || value["channel"].toString()!="beta"
        || !value["key_id"].isString() || value["key_id"].toString()!=signedLicence::keyId
        || !value["version"].isString() || versionParts(value["version"].toString()).size()!=4
        || !value["notes"].isString() || value["notes"].toString().length()>200
        || !(value["issued"].isInt() || value["issued"].isInt64())) return {};
    for (auto ch:value["notes"].toString()) if (ch<0x20 || ch==0x7f) return {};
    const auto issued=juce::int64(value["issued"]);
    if (issued<=0 || issued>now+86400 || issued<now-7*86400) return {};
    return {true,value["version"].toString(),value["notes"].toString(),envelope};
}

inline juce::var request(const juce::String& version,const juce::String& platform)
{
    auto* value=new juce::DynamicObject();
    value->setProperty("schema",1);
    value->setProperty("product","kronos");
    value->setProperty("version",version);
    value->setProperty("platform",platform);
    value->setProperty("channel","beta");
    return juce::var(value);
}

// Called only by the UI update worker after activation, scheduling, and realtime guards.
inline Answer fetch(const juce::String& version,const juce::String& platform)
{
    if (versionParts(version).size()!=4 || (platform!="macos" && platform!="windows")) return {};
    const auto reply=transport::post(transport::Operation::update,request(version,platform));
    if (!reply.complete || reply.status!=200) return {};
    return verify(reply.body,platform,juce::Time::currentTimeMillis()/1000);
}
}
