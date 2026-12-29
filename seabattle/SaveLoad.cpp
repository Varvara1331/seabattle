#include "SaveLoad.h"
#include <fstream>
#include <ctime>
#include <cstdio>
#include <algorithm>
#include <sstream>
#include <cstdint>

#ifdef _WIN32
#include <windows.h>
#endif

unsigned long long SaveLoad::fnv1a(const std::string& data) 
{
    unsigned long long hash = 1469598103934665603ULL;
    const unsigned long long prime = 1099511628211ULL;
    for (unsigned char c : data) {
        hash ^= c;
        hash *= prime;
    }
    return hash;
}

std::string SaveLoad::toHex(unsigned long long v) 
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%016llx", v);
    return std::string(buf);
}

bool SaveLoad::parseChecksum(const std::string& content,
    std::string& bodyOut,
    unsigned long long& expectedOut)
{
    if (content.empty() || content.back() != '\n') return false;

    size_t posLastNL = content.size() - 1;
    size_t lineStart = content.find_last_of('\n', posLastNL - 1);
    if (lineStart == std::string::npos) lineStart = 0;
    else lineStart += 1;

    std::string lastLine = content.substr(lineStart, posLastNL - lineStart);
    const std::string prefix = "CHECKSUM ";
    if (lastLine.rfind(prefix, 0) != 0) return false;

    std::string hexStr = lastLine.substr(prefix.size());
    if (hexStr.size() != 16) return false;

    unsigned long long expected = 0;
    for (char c : hexStr) 
    {
        expected <<= 4;
        if (c >= '0' && c <= '9') expected |= (c - '0');
        else if (c >= 'a' && c <= 'f') expected |= (c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') expected |= (c - 'A' + 10);
        else return false;
    }

    bodyOut = content.substr(0, lineStart);
    expectedOut = expected;
    return true;
}

bool SaveLoad::exists(const std::string& filename) 
{
    std::ifstream f(filename);
    return f.good();
}

bool SaveLoad::save(const std::string& filename, const GameState& s) 
{
    std::ostringstream body;
    body << "V2\n";
    body << s.player1Name << "\n";
    body << s.player2Name << "\n";
    body << (s.botMode ? 1 : 0) << "\n";
    body << s.currentPlayer << "\n";
    body << s.p1Board.serialize() << "\n";
    body << s.p2Board.serialize() << "\n";

    std::string bodyStr = body.str();
    unsigned long long sum = fnv1a(bodyStr);
    std::string checksumLine = "CHECKSUM " + toHex(sum) + "\n";

    std::ofstream f(filename, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(bodyStr.data(), (std::streamsize)bodyStr.size());
    f.write(checksumLine.data(), (std::streamsize)checksumLine.size());
    return f.good();
}

bool SaveLoad::load(const std::string& filename, GameState& s) 
{
    std::ifstream f(filename, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string content = ss.str();

    std::string body;
    unsigned long long expected = 0;
    if (!parseChecksum(content, body, expected)) return false;
    if (fnv1a(body) != expected) return false;

    std::istringstream is(body);
    std::string version;
    if (!std::getline(is, version) || version != "V2") return false;
    if (!std::getline(is, s.player1Name)) return false;
    if (!std::getline(is, s.player2Name)) return false;
    std::string botStr, curStr;
    if (!std::getline(is, botStr)) return false;
    if (!std::getline(is, curStr)) return false;

    if (botStr != "0" && botStr != "1") return false;
    s.botMode = (botStr == "1");

    try 
    {
        s.currentPlayer = std::stoi(curStr);
    }
    catch (...) 
    {
        return false;
    }
    if (s.currentPlayer != 0 && s.currentPlayer != 1) return false;

    std::string p1data, p2data;
    if (!std::getline(is, p1data)) return false;
    if (!std::getline(is, p2data)) return false;

    if (!s.p1Board.deserialize(p1data)) return false;
    if (!s.p2Board.deserialize(p2data)) return false;
    return true;
}

static std::string nowTimestamp() 
{
    std::time_t t = std::time(nullptr);
    std::tm tmv;
    #ifdef _WIN32
        localtime_s(&tmv, &t);
    #else
        localtime_r(&t, &tmv);
    #endif
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d%02d%02d_%02d%02d%02d",
        tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
        tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    return std::string(buf);
}

std::string SaveLoad::normalizeFilename(const std::string& userInput) 
{
    std::string name = userInput;
    size_t a = name.find_first_not_of(" \t\r\n");
    size_t b = name.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    name = name.substr(a, b - a + 1);

    const std::string forbidden = "\\/:*?\"<>|";
    std::string cleaned;
    for (char c : name) 
    {
        if (forbidden.find(c) == std::string::npos)
            cleaned += c;
    }
    if (cleaned.empty()) return "";
    name = cleaned;

    const std::string ext = ".dat";
    if (name.size() < ext.size() ||
        name.compare(name.size() - ext.size(), ext.size(), ext) != 0) 
    {
        name += ext;
    }
    return name;
}

bool SaveLoad::nameExists(const std::string& userInput) 
{
    std::string fname = normalizeFilename(userInput);
    if (fname.empty()) return false;
    return exists(fname);
}

std::string SaveLoad::saveWithName(const std::string& userInput,
    const GameState& state,
    bool overwrite) 
{
    std::string fname = normalizeFilename(userInput);
    if (fname.empty()) return "";

    if (exists(fname) && !overwrite) return "";

    if (!save(fname, state)) return "";
    return fname;
}

bool SaveLoad::readInfo(const std::string& filename, SaveInfo& info) 
{
    std::ifstream f(filename, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string content = ss.str();

    std::string body;
    unsigned long long expected = 0;
    bool checksumOk = false;
    if (parseChecksum(content, body, expected)) 
    {
        checksumOk = (fnv1a(body) == expected);
    }
    info.checksumOk = checksumOk;

    std::istringstream is(content);
    std::string version;
    if (!std::getline(is, version)) return false;
    if (version != "V1" && version != "V2") return false;
    if (!std::getline(is, info.player1Name)) return false;
    if (!std::getline(is, info.player2Name)) return false;
    std::string botStr, curStr;
    if (!std::getline(is, botStr)) return false;
    if (!std::getline(is, curStr)) return false;
    info.botMode = (botStr == "1");
    try 
    {
        info.currentPlayer = std::stoi(curStr);
    }
    catch (...) 
    {
        info.currentPlayer = 0;
    }
    info.filename = filename;

    if (filename.rfind("save_", 0) == 0) 
    {
        std::string body2 = filename.substr(5);
        size_t dot = body2.rfind(".dat");
        if (dot != std::string::npos) body2 = body2.substr(0, dot);
        info.timestamp = body2;
    }
    else 
    {
        info.timestamp = "";
    }
    return true;
}

std::vector<SaveInfo> SaveLoad::listSaves() 
{
    std::vector<SaveInfo> result;
    std::vector<std::string> files;

#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA("*.dat", &fd);
    if (h != INVALID_HANDLE_VALUE) 
    {
        do 
        {
            std::string name = fd.cFileName;
            if (name == "autosave.dat") continue;
            files.push_back(name);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    FILE* p = popen("ls *.dat 2>/dev/null", "r");
    if (p) 
    {
        char buf[256];
        while (fgets(buf, sizeof(buf), p)) 
        {
            std::string s(buf);
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
            {
                s.pop_back();
            }
            if (!s.empty() && s != "autosave.dat") files.push_back(s);
        }
        pclose(p);
    }
#endif

    if (exists("autosave.dat")) files.push_back("autosave.dat");

    std::sort(files.begin(), files.end(), std::greater<std::string>());

    for (const auto& name : files) 
    {
        SaveInfo info;
        if (readInfo(name, info)) result.push_back(info);
    }
    return result;
}

bool SaveLoad::removeSave(const std::string& filename) 
{
    return std::remove(filename.c_str()) == 0;
}