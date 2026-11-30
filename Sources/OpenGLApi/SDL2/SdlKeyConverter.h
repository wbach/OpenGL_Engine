#pragma once
#include <Containers/BidirectionalUnorderedMap.h>
#include <Types.h>

#include "../../Input/KeyCodes.h"

namespace OpenGLApi
{
typedef BidirectionalUnorderedMap<KeyCodes::Type, uint32> SdlKeysMap;

struct SdlKeyConverter
{
    static KeyCodes::Type Convert(uint32);
    static uint32 Convert(KeyCodes::Type);
    static SdlKeysMap keys;
};
}  // namespace OpenGLApi
