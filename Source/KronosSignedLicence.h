#pragma once

#include <JuceHeader.h>
#include <openssl/evp.h>
#include <array>
#include <memory>

namespace kronos::signedLicence
{
inline constexpr auto keyId = "quiver-production-625a139b45b1";
inline constexpr auto publicHex = "79e27bb70b83ae6908155a85f61ae1e90ec219fd1449159adced63d6f630f0dd";
inline constexpr auto apiOrigin = "https://t00wywm2tl.execute-api.us-east-1.amazonaws.com";

inline bool shallowJson(const juce::String& text)
{
    int depth = 0;
    bool quoted = false, escaped = false;
    for (auto ch : text)
    {
        if (quoted)
        {
            if (escaped) escaped = false;
            else if (ch == '\\') escaped = true;
            else if (ch == '"') quoted = false;
        }
        else if (ch == '"') quoted = true;
        else if (ch == '{' || ch == '[') { if (++depth > 4) return false; }
        else if (ch == '}' || ch == ']') { if (--depth < 0) return false; }
    }
    return !quoted && depth == 0;
}

inline bool exactProperties(const juce::var& value, int count)
{
    const auto* object = value.getDynamicObject();
    return object != nullptr && object->getProperties().size() == count;
}

inline juce::var verifiedPayload(const juce::String& envelopeText, const juce::String& trustedHex = publicHex)
{
    if (envelopeText.isEmpty() || envelopeText.getNumBytesAsUTF8() > 8192 || !shallowJson(envelopeText)
        || trustedHex.length() != 64 || !trustedHex.containsOnly("0123456789abcdef")) return {};
    juce::var envelope;
    if (juce::JSON::parse(envelopeText, envelope).failed() || !exactProperties(envelope, 2)
        || !envelope["payload"].isString() || !envelope["signature"].isString()) return {};
    juce::MemoryOutputStream payload, signature;
    if (!juce::Base64::convertFromBase64(payload, envelope["payload"].toString())
        || !juce::Base64::convertFromBase64(signature, envelope["signature"].toString())
        || signature.getDataSize() != 64 || payload.getDataSize() == 0 || payload.getDataSize() > 4096) return {};
    std::array<unsigned char, 32> keyBytes {};
    for (int i = 0; i < 32; ++i)
        keyBytes[static_cast<size_t>(i)] = static_cast<unsigned char>(trustedHex.substring(i * 2, i * 2 + 2).getHexValue32());
    std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, keyBytes.data(), keyBytes.size()), EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!key || !context || EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, key.get()) != 1
        || EVP_DigestVerify(context.get(), static_cast<const unsigned char*>(signature.getData()), signature.getDataSize(),
                            static_cast<const unsigned char*>(payload.getData()), payload.getDataSize()) != 1) return {};
    const auto text = juce::String::fromUTF8(static_cast<const char*>(payload.getData()), static_cast<int>(payload.getDataSize()));
    juce::var value;
    if (!shallowJson(text) || juce::JSON::parse(text, value).failed()) return {};
    return value;
}

inline juce::String machineID()
{
    const auto id = juce::SystemStats::getUniqueDeviceID();
    if (id.isEmpty()) return {};
    const auto source = "kronos:" + id;
    std::array<unsigned char, 32> digest {};
    unsigned int size = 0;
    if (EVP_Digest(source.toRawUTF8(), source.getNumBytesAsUTF8(), digest.data(), &size, EVP_sha256(), nullptr) != 1 || size != digest.size()) return {};
    return juce::String::toHexString(digest.data(), static_cast<int>(digest.size()), 0);
}

struct Certificate
{
    bool valid = false;
    juce::int64 expiresAt = 0;
    juce::String activation;
};

inline Certificate verifyCertificate(const juce::String& envelope, const juce::String& machine,
                                     juce::int64 now, const juce::String& trustedHex = publicHex)
{
    if (machine.length() != 64 || !machine.containsOnly("0123456789abcdef")) return {};
    const auto value = verifiedPayload(envelope, trustedHex);
    if (!exactProperties(value, 9) || !value["schema"].isInt() || int(value["schema"]) != 2
        || !value["major"].isInt() || int(value["major"]) != 2
        || !value["product"].isString() || value["product"].toString() != "kronos"
        || !value["machine"].isString() || value["machine"].toString() != machine
        || !value["key_id"].isString() || value["key_id"].toString() != keyId
        || !value["activation"].isString() || value["activation"].toString().length() != 36
        || !value["entitlement"].isString() || value["entitlement"].toString().length() != 36
        || !(value["issued"].isInt() || value["issued"].isInt64())
        || !(value["expires"].isInt() || value["expires"].isInt64())) return {};
    const auto issued = juce::int64(value["issued"]), expires = juce::int64(value["expires"]);
    if (issued <= 0 || issued > now + 300 || expires <= issued || expires > 253402300799LL || now >= expires) return {};
    return {true, expires * 1000, value["activation"].toString()};
}

inline juce::var activationRequest(const juce::String& machine)
{
    auto* request = new juce::DynamicObject();
    request->setProperty("schema", 1);
    request->setProperty("product", "kronos");
    request->setProperty("major", 2);
    request->setProperty("machine", machine);
    request->setProperty("request_id", juce::Uuid().toDashedString());
    return juce::var(request);
}
}
