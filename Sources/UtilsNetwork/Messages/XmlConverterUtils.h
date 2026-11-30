#pragma once
#include "UtilsNetwork/IMessage.h"
#include "Serialization/XML/XmlWriter.h"

namespace Network
{
IMessageData CreatePayload(TreeNode&);
}