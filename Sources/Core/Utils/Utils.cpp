#include "Utils.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <mutex>
#include <stdexcept>
// clang-format off
#if defined(_WIN32) || defined(_WIN64)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <DbgHelp.h>
// clang-format on
#include <cstdlib>
#include <sstream>
#include <string>

#pragma comment(lib, "Dbghelp.lib")

#if defined(__GNUC__) || defined(__clang__)
#include <cxxabi.h>
#endif

#else
#include <execinfo.h>
#endif

#include "Logger/Log.h"
#include "Utils/FileSystem/FileSystemUtils.hpp"

namespace Utils
{
std::vector<std::string> SplitString(char* s, int size, char split_char)
{
    std::vector<std::string> tokens;
    std::string token;

    for (int i = 0; i < size; ++i)
    {
        if (s[i] == split_char)
        {
            if (not token.empty())
            {
                tokens.push_back(token);
                token.clear();
            }
            continue;
        }
        token += s[i];
    }
    if (not token.empty())
        tokens.push_back(token);

    return tokens;
}
std::vector<std::string> SplitString(const std::string& s, char split_char)
{
    std::vector<std::string> tokens;
    std::string token;

    for (const auto& c : s)
    {
        if (c == split_char)
        {
            tokens.push_back(token);
            token.clear();
            continue;
        }
        token += c;
    }
    if (!token.empty())
        tokens.push_back(token);

    return tokens;
}

void WrtieToFile(const std::string& filename, const std::string& content)
{
    std::ofstream file(filename.c_str());
    if (!file.is_open())
    {
        /* LOG TO FIX*/ LOG_ERROR << ("cannot open file " + filename);
        return;
    }
    file << content;
    file.close();
}

std::string ReplaceSlash(const std::string& str)
{
    std::string result(str);
    std::replace(result.begin(), result.end(), '\\', '/');
    return result;
}

bool IsWindowsDriveName(const std::string& path)
{
    return (path.size() == 3 and path[1] == ':' and path[2] == '/');
}

std::string GetFilename(const std::string& fullpath)
{
    auto file = ReplaceSlash(fullpath);

    if (IsWindowsDriveName(file))
    {
        file.pop_back();
        return file;
    }

    auto filename = file.substr(file.find_last_of('/') + 1);

    auto p = filename.find_last_of('.');
    if (p != std::string::npos)
    {
        filename = filename.substr(0, p);
    }
    return filename;
}

std::string GetFilePath(const std::string& fullpath)
{
    auto file = ReplaceSlash(fullpath);
    return file.substr(0, file.find_last_of('/'));
}

std::string GetFileExtension(const std::string& file_name)
{
    if (file_name.empty())
        return {};

    auto pos = file_name.find_last_of('.') + 1;

    if (pos >= file_name.size())
        return {};

    return file_name.substr(pos);
}

std::string GetFilenameWithExtension(const std::string& fullpath)
{
    auto file = ReplaceSlash(fullpath);

    if (IsWindowsDriveName(file))
    {
        file.pop_back();
        return file;
    }
    return file.substr(file.find_last_of('/') + 1);
}

std::string GetPathAndFilenameWithoutExtension(const std::string& path)
{
    auto file = ReplaceSlash(path);
    if (IsWindowsDriveName(file))
    {
        file.pop_back();
        return file;
    }

    return file.substr(0, file.find_last_of('.'));
}

std::string ConvertToRelativePath(std::string path)
{
    if (path.empty())
        return path;

    std::replace(path.begin(), path.end(), '\\', '/');
    std::size_t found = path.find("Data/");
    if (found != std::string::npos)
    {
        path = path.substr(found);
    }
    return path;
}

int NextP2(int a)
{
    int rval = 1;
    while (rval < a)
        rval <<= 1;
    return rval;
}
bool CheckFileExist(const std::filesystem::path& file)
{
    std::ifstream f(file);
    bool exist = f.is_open();
    f.close();
    return exist;
}

bool CheckExtension(const std::string& file, const std::string& ext)
{
    auto pos = file.find_last_of('.');
    if (pos == std::string::npos)
        return false;

    auto extInFile = file.substr(pos + 1);
    return extInFile == ext;
}

float StringToFloat(const std::string& str)
{
    float f = 0.0f;
    try
    {
        f = std::stof(str);
    }
    catch (const std::invalid_argument& e)
    {
        std::string s = e.what();
        /* LOG TO FIX*/ LOG_ERROR << ("StringToFloat invalid_argument. : " + s);
    }
    catch (const std::out_of_range& e)
    {
        std::string s = e.what();
        /* LOG TO FIX*/ LOG_ERROR << ("StringToFloat out_of_range. : " + s);
    }
    return f;
}

int StringToInt(const std::string& str)
{
    int i = 0;
    try
    {
        i = std::stoi(str);
    }
    catch (const std::invalid_argument& e)
    {
        std::string s = e.what();
        /* LOG TO FIX*/ LOG_ERROR << ("StringToInt invalid_argument. : " + s);
    }
    catch (const std::out_of_range& e)
    {
        std::string s = e.what();
        /* LOG TO FIX*/ LOG_ERROR << ("StringToInt out_of_range. : " + s);
    }
    return i;
}

bool StringToBool(const std::string& str)
{
    if (str == "1")
        return true;
    if (str == "0")
        return false;

    auto s = str;
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return (s == "true" ? true : false);
}

std::string toLower(const std::string& input)
{
    std::string result{input};
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string BoolToString(bool b)
{
    return b ? "true" : "false";
}

std::string MergeString(const std::vector<std::string>& input, const std::string& separator)
{
    std::string result;
    for (const auto& s : input)
    {
        result += s + separator;
    }
    return result;
}

void RemoveSlashes(std::string& str)
{
    str.erase(std::remove_if(str.begin(), str.end(), [](char c) { return c == '/' || c == '\\'; }), str.end());
}

std::string RemoveSlashes(const std::string& str)
{
    std::string result;
    result.reserve(str.size());  // żeby uniknąć wielokrotnego przydzielania pamięci

    std::copy_if(str.begin(), str.end(), std::back_inserter(result), [](char c) { return c != '/' && c != '\\'; });

    return result;
}

std::unordered_map<std::string, std::string> parseArguments(int argc, char* argv[])
{
    std::unordered_map<std::string, std::string> args;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];

        if (arg.rfind("--", 0) == 0)
        {
            std::string key = arg.substr(2);
            std::string value;

            if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0)
            {
                value = argv[i + 1];
                ++i;
            }
            else
            {
                value = "true";
            }

            args[key] = value;
        }
    }

    return args;
}
std::string RemovePolishSigns(const std::string& input)
{
    if (input.empty())
        return {};

    // Mapa mapowania UTF-8 (2 bajty) na ASCII (1 bajt)
    // Uwaga: Plik źródłowy musi być zapisany w kodowaniu UTF-8!
    static const std::unordered_map<std::string, std::string> mapping = {
        {"ą", "a"}, {"ć", "c"}, {"ę", "e"}, {"ł", "l"}, {"ń", "n"}, {"ó", "o"}, {"ś", "s"}, {"ź", "z"}, {"ż", "z"},
        {"Ą", "A"}, {"Ć", "C"}, {"Ę", "E"}, {"Ł", "L"}, {"Ń", "N"}, {"Ó", "O"}, {"Ś", "S"}, {"Ź", "Z"}, {"Ż", "Z"}};

    std::string result = input;
    for (const auto& [sign, replacement] : mapping)
    {
        size_t pos = result.find(sign);
        while (pos != std::string::npos)
        {
            result.replace(pos, sign.length(), replacement);
            pos = result.find(sign, pos + replacement.length());
        }
    }
    return result;
}
std::string Demangle(const char* name)
{
#if defined(__GNUG__)
    int status          = 0;
    char* demangled_ptr = abi::__cxa_demangle(name, nullptr, nullptr, &status);

    if (status == 0 && demangled_ptr != nullptr)
    {
        std::string result(demangled_ptr);
        std::free(demangled_ptr);
        return result;
    }
#endif
    return name ? std::string(name) : std::string{};
}
std::string_view StripOuterNamespace(std::string_view full)
{
    int angle_depth = 0;

    for (std::size_t i = full.size(); i-- > 0;)
    {
        const char c = full[i];
        if (c == '>')
        {
            ++angle_depth;
        }
        else if (c == '<')
        {
            if (angle_depth > 0)
            {
                --angle_depth;
            }
        }
        else if (angle_depth == 0 && c == ':' && i > 0 && full[i - 1] == ':')
        {
            return full.substr(i + 1);
        }
    }

    return full;
}
uint32_t HashString(std::string_view str)
{
    uint32_t hash = 2166136261u;
    for (char c : str)
    {
        hash ^= static_cast<uint32_t>(c);
        hash *= 16777619u;
    }
    return (hash == 0) ? 1u : hash;
}

#if defined(_WIN32) || defined(_WIN64)
std::string RetrieveCallStack()
{
    constexpr int maxFrames = 32;

    void* frames[maxFrames];

    static std::once_flag initFlag;
    static bool symbolsInitialized = false;

    std::call_once(initFlag,
                   []()
                   {
                       symbolsInitialized = SymInitialize(GetCurrentProcess(), nullptr, TRUE) == TRUE;

                       if (symbolsInitialized)
                       {
                           SymSetOptions(SymGetOptions() | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
                       }
                   });

    if (!symbolsInitialized)
    {
        return "Unable to initialize symbol handler";
    }

    const USHORT frameCount = CaptureStackBackTrace(0, maxFrames, frames, nullptr);

    HANDLE process = GetCurrentProcess();

    std::ostringstream result;

    // Buffer for SYMBOL_INFO and symbol name.
    char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME] = {};

    auto* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);

    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
    symbol->MaxNameLen   = MAX_SYM_NAME;

    for (USHORT i = 0; i < frameCount; ++i)
    {
        DWORD64 address = reinterpret_cast<DWORD64>(frames[i]);

        result << "\n  #" << i << " ";

        if (SymFromAddr(process, address, nullptr, symbol))
        {
            result << symbol->Name << " + 0x" << std::hex << (address - symbol->Address) << std::dec;
        }
        else
        {
            result << "0x" << std::hex << address << std::dec;
        }

        IMAGEHLP_LINE64 line = {};
        line.SizeOfStruct    = sizeof(IMAGEHLP_LINE64);

        DWORD displacement = 0;

        if (SymGetLineFromAddr64(process, address, &displacement, &line))
        {
            result << " (" << line.FileName << ":" << line.LineNumber << ")";
        }
    }

    return result.str();
}
#else
std::string RetrieveCallStack()
{
    constexpr int maxFrames = 32;

    void* frames[maxFrames];
    const int frameCount = backtrace(frames, maxFrames);

    char** symbols = backtrace_symbols(frames, frameCount);

    if (!symbols)
    {
        return "Unable to retrieve call stack";
    }

    std::ostringstream result;

    for (int i = 0; i < frameCount; ++i)
    {
        std::string symbol = symbols[i];

        const auto begin = symbol.find('(');
        const auto end   = symbol.find('+', begin);

        if (begin != std::string::npos && end != std::string::npos)
        {
            const auto mangledName = symbol.substr(begin + 1, end - begin - 1);

            int status          = 0;
            char* demangledName = abi::__cxa_demangle(mangledName.c_str(), nullptr, nullptr, &status);

            if (status == 0 && demangledName)
            {
                symbol.replace(begin + 1, end - begin - 1, demangledName);
            }

            std::free(demangledName);
        }

        result << "\n  #" << i << " " << symbol;
    }

    std::free(symbols);
    return result.str();
}
#endif
}  // namespace Utils
