#include "BinaryConnectionMessageConverter.h"

#include <Logger/Log.h>
//#include "UtilsNetwork/MessageFormat.h"
#include <Serialization/XML/XmlReader.h>

#include "MessageTypes.h"
#include "Serialization/XML/XmlWriter.h"
#include "UtilsNetwork/IMessage.h"
#include "UtilsNetwork/Messages/Connection/AuthenticationMessage.h"
#include "UtilsNetwork/Messages/Connection/ConnectionMessage.h"
#include "UtilsNetwork/Messages/TextMessage.h"
#include "UtilsNetwork/PayloadUtils.h"

namespace Network
{
BinaryConnectionMessageConverter::BinaryConnectionMessageConverter()
{
    /* LOG TO FIX*/ LOG_ERROR << ("");
}

bool BinaryConnectionMessageConverter::IsValid(IMessageFormat format, IMessageType type) const
{
    // TO DO : Fix
    // return format == Network::ConvertFormat(Network::MessageFormat::Binary) and type >= MESSAGE_TYPES_RANGE_LOW and type <=
    // MESSAGE_TYPES_RANGE_HIGH;
    return false;
}

std::unique_ptr<IMessage> BinaryConnectionMessageConverter::Convert(IMessageType type, const IMessageData& message)
{
    switch (type)
    {
        case Network::MessageTypes::ConnectionMsg:
            return ConvertMessage<Network::ConnectionMessage>(message);
        case Network::MessageTypes::Authentication:
            return ConvertMessage<Network::AuthenticationMessage>(message);
        case Network::MessageTypes::Text:
            return ConvertMessage<Network::TextMessage>(message);
        default:
            /* LOG TO FIX*/ LOG_ERROR << ("Convert to IMessage. Unsuporrted message.");
    }

    return nullptr;
}

IMessageData BinaryConnectionMessageConverter::Convert(const IMessage& message)
{
    switch (message.GetType())
    {
        case Network::MessageTypes::ConnectionMsg:
            return ConvertMessage<Network::ConnectionMessage>(message);
        case Network::MessageTypes::Authentication:
            return ConvertMessage<Network::AuthenticationMessage>(message);
        case Network::MessageTypes::Text:
            return ConvertMessage<Network::TextMessage>(message);
    }

    /* LOG TO FIX*/ LOG_ERROR << ("Convert to binary. Unsuporrted message.");
    return {};
}
}  // namespace Network
