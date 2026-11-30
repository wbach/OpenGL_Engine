#include "Sender.h"

#include <Logger/Log.h>

#include <algorithm>

#include "IMessageConverter.h"
#include "ISDLNetWrapper.h"

namespace Network
{
Sender::Sender(ISDLNetWrapper& sdlNetWrapper, std::vector<std::unique_ptr<IMessageConverter>>& converters)
    : sdlNetWrapper_(sdlNetWrapper)
    , messageFormat_(MessageFormat::Binary)
    , messageConverters_(converters)
{
}

void Sender::SetMessageFormat(MessageFormat format)
{
    messageFormat_ = format;
}

IMessageConverter* Sender::GetConverter(const IMessage& msg)
{
    auto converter =
        std::find_if(messageConverters_.begin(), messageConverters_.end(),
                     [&](auto& converter) { return converter->IsValid(static_cast<uint8>(messageFormat_), msg.GetType()); });

    return converter != messageConverters_.end() ? converter->get() : nullptr;
}
SentStatus Sender::SendTcp(TCPsocket socket, const IMessage& msg)
{
    auto converter = GetConverter(msg);

    if (not converter)
    {
        /* LOG TO FIX*/ LOG_ERROR << ("Converter for message not found.");
        return SentStatus::UNDEFINED_ERROR;
    }

    if (not sendMessageFormat(socket))
        return SentStatus::UNDEFINED_ERROR;

    if (not sendMessageType(socket, msg))
        return SentStatus::UNDEFINED_ERROR;

    if (not sendMessage(socket, msg, *converter))
        return SentStatus::UNDEFINED_ERROR;

    return SentStatus::OK;
}

bool Sender::sendMessageFormat(TCPsocket socket)
{
    auto formatValue = Network::ConvertFormat(messageFormat_);

    int length      = sizeof(uint8);
    auto sentStatus = sdlNetWrapper_.SendTcp(socket, &formatValue, length);

    if (not sentStatus)
        return false;

    /* LOG TO FIX*/ LOG_ERROR << ("formatValue sent : " + std::to_string(formatValue));
    return true;
}

bool Sender::sendMessageType(TCPsocket socket, const IMessage& msg)
{
    uint8 type = msg.GetType();
    int length = sizeof(uint8);

    auto sentStatus = sdlNetWrapper_.SendTcp(socket, &type, length);

    if (not sentStatus)
        return false;

    /* LOG TO FIX*/ LOG_ERROR << ("Msssage type sent : " + std::to_string(type));

    return true;
}

bool Sender::sendMessage(TCPsocket socket, const IMessage& msg, IMessageConverter& converter)
{
    auto convertedMsg = converter.Convert(msg);
    uint32 length     = static_cast<int>(sizeof(uint8) * convertedMsg.size());
    /* LOG TO FIX*/ LOG_ERROR << ("Message size : " + std::to_string(length));
    /* LOG TO FIX*/ LOG_ERROR << (Convert(convertedMsg));

    if (sdlNetWrapper_.SendTcp(socket, &length, sizeof(uint32)))
    {
        return sdlNetWrapper_.SendTcp(socket, &convertedMsg[0], length);
    }
    return false;
}
template <class T>
SentStatus Sender::SendIMessage(TCPsocket socket, IMessage* msg)
{
    auto final_msg = castMessageAs<T>(msg);
    if (final_msg == nullptr)
    {
        /* LOG TO FIX*/ LOG_ERROR << ("Something went wrong. Couldn't cast to : " + std::to_string(msg->GetType()));
        return SentStatus::CAST_ERROR;
    }

    int length    = sizeof(T);
    int sentBytes = sdlNetWrapper_.SendTcp(socket, final_msg, sizeof(T));

    if (sentBytes < length)
        return SentStatus::UNDEFINED_ERROR;

    return SentStatus::OK;
}
}  // namespace Network
