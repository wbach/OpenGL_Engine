#pragma once
#include <filesystem>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#if defined(__GNUG__)
#include <cxxabi.h>

#include <cstdlib>
#endif

namespace Utils
{
template <typename T>
std::string ToStr(const T& t)
{
    std::ostringstream os;
    os << t;
    return os.str();
}

std::string MergeString(const std::vector<std::string>&, const std::string& = "");
std::vector<std::string> SplitString(char* s, int size, char split_char);
std::vector<std::string> SplitString(const std::string& s, char split_char);
std::string ReplaceSlash(const std::string& str);
void RemoveSlashes(std::string& str);
std::string RemoveSlashes(const std::string&);
int NextP2(int a);
bool CheckFileExist(const std::filesystem::path&);
bool CheckExtension(const std::string& file, const std::string& ext);
// catch exception and log
float StringToFloat(const std::string& str);
int StringToInt(const std::string& str);
bool StringToBool(const std::string& str);
std::string BoolToString(bool);
std::string toLower(const std::string&);
std::string RemovePolishSigns(const std::string&);
template <typename TCont, typename Pred>
auto Filter(const TCont& cont, Pred p)
{
    auto out = cont;
    std::erase_if(out, p);
    return out;
}
std::unordered_map<std::string, std::string> parseArguments(int argc, char* argv[]);

template <class Container, class Key>
bool IsKeyExist(const Container& container, const Key& key)
{
    return std::find(container.begin(), container.end(), key) != container.end();
}

template <class Map, class Key>
typename Map::mapped_type* GetValue(Map& map, const Key& key)
{
    auto iter = map.find(key);
    if (iter != map.end())
    {
        return &iter->second;
    }
    return nullptr;
}
template <class Map, class Key>
const typename Map::mapped_type* GetKey(const Map& map, const Key& key)
{
    auto iter = map.find(key);
    if (iter != map.end())
    {
        return &iter->second;
    }
    return nullptr;
}

std::string Demangle(const char*);
std::string_view StripOuterNamespace(std::string_view);

template <typename T>
std::string GetTypeName()
{
    const std::string full = Demangle(typeid(T).name());
    return std::string(StripOuterNamespace(full));
}

template <typename T>
std::string GetTypeName(const T&)
{
    return GetTypeName<T>();
}

template <typename T>
std::string GetFullTypeName()
{
    return Demangle(typeid(T).name());
}

template <typename T>
std::string GetFullTypeName(const T&)
{
    return GetFullTypeName<T>();
}

uint32_t HashString(std::string_view);

std::string RetrieveCallStack();
}  // namespace Utils
