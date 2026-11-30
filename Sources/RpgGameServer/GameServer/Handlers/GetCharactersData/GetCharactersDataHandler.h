#pragma once
#include <Common/Messages/MessageTypes.h>

#include "../../Context.h"
#include "Common/MessageHandling/AbstractHandler.h"

namespace GameServer
{
namespace Handler
{
class GetCharactersDataHandler : public common::AbstractHandler
{
public:
    GetCharactersDataHandler(Context& context)
        : common::AbstractHandler({common::MessageTypes::GetCharactersDataReq, common::MessageTypes::GetCharacterDataReq})
        , context_(context)
    {
    }

protected:
    virtual void ProcessMessage(Network::UserId userId, const Network::IMessage& message) override;
    void ProccesGetCharactersDataReq(const Network::IMessage& message);
    void ProccesGetCharacterDataReq(Network::UserId userId, const Network::IMessage& message);

private:
    Context& context_;
};
}  // namespace Handler
}  // namespace GameServer
