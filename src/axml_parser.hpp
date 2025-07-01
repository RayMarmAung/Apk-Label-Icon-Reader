
#ifndef AXML_PARSER_HPP
#define AXML_PARSER_HPP

#include <cstdint>
#include <stdexcept>

namespace axml
{
    struct axml_parser_error : std::runtime_error
    {
        using runtime_error::runtime_error;
    };

    struct axml_parser_not_an_axml_file : axml_parser_error
    {
        using axml_parser_error::axml_parser_error;
    };

    bool read_label_icon(const char *path, std::string &label, std::string &icon);
    bool read_icon_xml(const char *path, const char *entry, std::string &bg_icon, std::string &fg_icon);
}

#endif
