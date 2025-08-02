#include <string.h>
#include <iostream>
#include <stdio.h>
#include <sstream>
#include <vector>
#include <array>
#include <exception>
#include <iomanip>
#include <codecvt>
#include <regex>

#include "tinyxml2.h"
#include "ResourcesType.h"
#include "BufferedStream.h"

namespace misc
{
    static std::string float_precision(float v) 
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << v;
        return oss.str();
    }

    static std::string argb_to_hex(const std::string &argbStr)
    {
        uint32_t argb = 0;
        std::istringstream iss(argbStr);

        // Try decimal first
        if (!(iss >> argb))
        {
            // If failed, try hex
            std::istringstream hexStream(argbStr);
            hexStream >> std::hex >> argb;
        }

        // Extract RGB part (skip alpha)
        uint32_t rgb = argb & 0x00FFFFFF;

        std::ostringstream oss;
        oss << "#" << std::setw(6) << std::setfill('0') << std::hex << std::uppercase << rgb;
        return oss.str();
    }

    static std::string argb_to_hex(uint32_t argb)
    {
        // Extract RGB components (ignore alpha)
        uint8_t r = (argb >> 16) & 0xFF;
        uint8_t g = (argb >> 8) & 0xFF;
        uint8_t b = argb & 0xFF;

        std::ostringstream oss;
        oss << "#" << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(r)
            << std::setw(2) << std::setfill('0') << static_cast<int>(g)
            << std::setw(2) << std::setfill('0') << static_cast<int>(b);

        return oss.str();
    }

    static std::string extract_color_hex(std::string raw)
    {
        if (raw.empty())
            return "#FFFFFF";

        size_t pos = raw.find_last_of('/');
        if (pos != -1)
            return argb_to_hex(raw.substr(pos + 1));
        else
            return "#FFFFFF";
    }

    static std::string toUtf8(const std::u16string &str16)
    {
        return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().to_bytes(str16);
    }

    static std::string trim(const std::string &str)
    {
        auto begin = std::find_if_not(str.begin(), str.end(), ::isspace);
        auto end = std::find_if_not(str.rbegin(), str.rend(), ::isspace).base();
        return (begin < end) ? std::string(begin, end) : "";
    }

    static bool starts_with(const std::string &str, const std::string &prefix)
    {
        if (str.length() < prefix.length())
            return false;

        return std::equal(
            prefix.begin(), prefix.end(), str.begin(),
            [](char a, char b)
            {
                return std::tolower(a) == std::tolower(b);
            });
    }

    static bool starts_with_type(const std::string &str)
    {
        const std::string prefix = "type";
        size_t i = 0;

        // Check prefix
        if (str.compare(0, prefix.size(), prefix) != 0)
            return false;

        i = prefix.size();
        if (i >= str.size() || !std::isdigit(str[i]))
            return false;

        // Consume digits
        while (i < str.size() && std::isdigit(str[i]))
            ++i;

        // Check for trailing slash
        return i < str.size() && str[i] == '/';
    }

    static bool ends_with(const std::string &str, const std::string &suffix)
    {
        if (str.length() < suffix.length())
            return false;

        return std::equal(
            suffix.rbegin(), suffix.rend(), str.rbegin(),
            [](char a, char b)
            {
                return std::tolower(a) == std::tolower(b);
            });
    }

    static bool validDValue(const std::string &input)
    {
        std::regex pattern(R"(t=0x[0-9a-fA-F]+[ \t]+d=0x[0-9a-fA-F]+[ \t]+\([ \t]*s=0x[0-9a-fA-F]+[ \t]+r=0x[0-9a-fA-F]+[ \t]*\))");
        return std::regex_match(input, pattern);
    }

    static bool contains_vector(const std::vector<std::string> &vec, const std::string &target)
    {
        return std::find(vec.begin(), vec.end(), target) != vec.end();
    }

    static std::vector<std::string> split(const std::string &input, char delimiter)
    {
        std::vector<std::string> tokens;
        std::stringstream ss(input);
        std::string token;
        while (std::getline(ss, token, delimiter))
            tokens.push_back(token);
        return tokens;
    }

    static uint32_t extractDValue(const std::string &input)
    {
        std::regex pattern(R"d(d=0x([0-9a-fA-F]{8}))d"); // Force exactly 8 hex digits
        std::smatch match;
        if (std::regex_search(input, match, pattern))
        {
            std::string hex_str = match[1].str();
            return static_cast<uint32_t>(std::stoul(hex_str, nullptr, 16));
        }
        return 0xFFFFFFFF;
    }

    /*static std::string extractDString(const std::string &input)
    {
        std::regex pattern(R"d(d=0x([0-9a-fA-F]{8}))d"); // Force exactly 8 hex digits
        std::smatch match;
        if (std::regex_search(input, match, pattern))
        {
            std::string hex_str = match[1].str();
            return hex_str;
        }
        return std::string();
    } */

    static uint32_t getNumber(std::string str)
    {
        uint32_t id = -1;
        size_t slash = str.find('/');
        if (slash != std::string::npos)
        {
            std::string number_part = str.substr(slash + 1);
            std::stringstream ss(number_part);
            ss >> id;
        }

        return id;
    }

    static std::string get_val_from_map(std::map<std::string, std::string> map, std::string str, std::string type)
    {
        if (type == "matched")
            return map[str];

        for (const auto &[key, value] : map)
        {
            if (type == "starts_with" && starts_with(key, str) && !value.empty())
                return value;
            else if (type == "ends_with" && ends_with(key, str) && !value.empty())
                return value;
            else if (type == "contains" && key.find(str) != std::string::npos && !value.empty())
                return value;
        }
        return std::string();
    }
}
