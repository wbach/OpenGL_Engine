#pragma once
#include <Containers/BidirectionalUnorderedMap.h>
#include <Types.h>

#include "Input/KeyCodes.h"

namespace GraphicsApi::Dx11
{
typedef BidirectionalUnorderedMap<KeyCodes::Type, uint32> KeysMap;

namespace WinApiKeyConverter
{
KeyCodes::Type Convert(uint32);
uint32 Convert(KeyCodes::Type);
const KeysMap& GetKeysMap();
}  // namespace WinApiKeyConverter
}  // namespace GraphicsApi::Dx11
