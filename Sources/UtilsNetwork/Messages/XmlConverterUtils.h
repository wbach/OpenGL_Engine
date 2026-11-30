#pragma once
#include "Serialization/XML/XmlWriter.h"
#include "UtilsNetwork/IMessage.h"

namespace Network
{
IMessageData CreatePayload(TreeNode&);
}