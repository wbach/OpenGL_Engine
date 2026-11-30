#pragma once
#include <Types.h>

#include <memory>
#include <unordered_map>
#include <vector>

#include "../Hero/BaseHero.h"
#include "IDatabaseWrapper.h"

namespace GameServer
{
namespace Database
{
class LocalDatabase
{
public:
    LocalDatabase(std::shared_ptr<IDatabaseWrapper> dataBase);
    void Synchronize();

private:
    CharactersMap allCharacters_;
    std::shared_ptr<IDatabaseWrapper> dataBase_;
};
}  // namespace Database
}  // namespace GameServer