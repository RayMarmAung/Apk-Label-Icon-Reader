#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>

#include "axml_parser.hpp"
#include "tinyxml2.h"
#include "BufferedStream.h"

namespace axml
{
    class axml_parser
    {
    private:
        static constexpr uint16_t res_null_type = 0x0001;
        static constexpr uint16_t res_string_pool_type = 0x0001;
        static constexpr uint16_t res_table_type = 0x0002;
        static constexpr uint16_t res_xml_type = 0x0003;

        static constexpr uint16_t res_xml_first_chunk_type = 0x0100;
        static constexpr uint16_t res_xml_start_namespace_type = 0x0100;
        static constexpr uint16_t res_xml_end_namespace_type = 0x0101;
        static constexpr uint16_t res_xml_start_element_type = 0x0102;
        static constexpr uint16_t res_xml_end_element_type = 0x0103;
        static constexpr uint16_t res_xml_cdata_type = 0x0104;
        static constexpr uint16_t res_xml_last_chunk_type = 0x017f;
        static constexpr uint16_t res_xml_resource_map_type = 0x0180;

        static constexpr uint16_t res_table_package_type = 0x0200;
        static constexpr uint16_t res_table_type_type = 0x0201;
        static constexpr uint16_t res_table_type_spec_type = 0x0202;
        static constexpr uint16_t res_table_library_type = 0x0203;

        std::vector<uint32_t> attr_names_res_ids_;

    public:
        enum complex_unit
        {
            complex_unit_px = 0,
            complex_unit_dip = 1,
            complex_unit_sp = 2,
            complex_unit_pt = 3,
            complex_unit_in = 4,
            complex_unit_mm = 5,
            complex_unit_fraction = 0,
            complex_unit_fraction_parent = 1
        };

        struct res_chunk_header
        {
            uint16_t type;
            uint16_t header_size;
            uint32_t size;
        };

        struct resource_value
        {
            uint16_t size;
            uint8_t res0;
            uint8_t data_type;
            uint32_t data;

            enum
            {
                // The 'data' is either 0 or 1, specifying this resource is
                // either undefined or empty, respectively.
                type_null = 0x00,
                // The 'data' holds a ResTable_ref, a reference to another
                // resource table entry.
                type_reference = 0x01,
                // The 'data' holds an attribute resource identifier.
                type_attribute = 0x02,
                // The 'data' holds an index into the containing resource
                // table's global value string pool.
                type_string = 0x03,
                // The 'data' holds a single-precision floating point number.
                type_float = 0x04,
                // The 'data' holds a complex number encoding a dimension value,
                // such as "100in".
                type_dimension = 0x05,
                // The 'data' holds a complex number encoding a fraction of a
                // container.
                type_fraction = 0x06,
                // The 'data' holds a dynamic ResTable_ref, which needs to be
                // resolved before it can be used like a type_reference.
                type_dynamic_reference = 0x07,

                // Beginning of integer flavors...
                type_first_int = 0x10,

                // The 'data' is a raw integer value of the form n..n.
                type_int_dec = 0x10,
                // The 'data' is a raw integer value of the form 0xn..n.
                type_int_hex = 0x11,
                // The 'data' is either 0 or 1, for input "false" or "true"
                // respectively.
                type_int_boolean = 0x12,

                // Beginning of color integer flavors...
                type_first_color_int = 0x1c,

                // The 'data' is a raw integer value of the form #aarrggbb.
                type_int_color_argb8 = 0x1c,
                // The 'data' is a raw integer value of the form #rrggbb.
                type_int_color_rgb8 = 0x1d,
                // The 'data' is a raw integer value of the form #argb.
                type_int_color_argb4 = 0x1e,
                // The 'data' is a raw integer value of the form #rgb.
                type_int_color_rgb4 = 0x1f,

                // ...end of integer flavors.
                type_last_color_int = 0x1f,

                // ...end of integer flavors.
                type_last_int = 0x1f
            };

            friend inline std::ostream &operator<<(std::ostream &os,
                                                   const resource_value &x)
            {
                auto print_complex = [&](bool frac)
                {
                    constexpr float mantissa_mult = 1.0f / (1 << 8);
                    constexpr float radix_mults[] = {mantissa_mult * 1.0f,
                                                     mantissa_mult * 1.0f / (1 << 7),
                                                     mantissa_mult * 1.0f / (1 << 15),
                                                     mantissa_mult * 1.0f / (1 << 23)};
                    float value = static_cast<int32_t>(x.data & 0xffffff00) * radix_mults[(x.data >> 4) & 0x3];

                    if (frac)
                    {
                        os << value * 100;
                        switch (x.data & 0xf)
                        {
                        case complex_unit_fraction:
                            os << "%";
                            break;
                        case complex_unit_fraction_parent:
                            os << "%p";
                            break;
                        }
                    }
                    else
                    {
                        os << value;
                        switch (x.data & 0xf)
                        {
                        case complex_unit_px:
                            os << "px";
                            break;
                        case complex_unit_dip:
                            os << "dip";
                            break;
                        case complex_unit_sp:
                            os << "sp";
                            break;
                        case complex_unit_pt:
                            os << "pt";
                            break;
                        case complex_unit_in:
                            os << "in";
                            break;
                        case complex_unit_mm:
                            os << "mm";
                            break;
                        }
                    }
                };

                switch (x.data_type)
                {
                case type_null:
                    os << "null";
                    break;
                // case type_reference:
                //     break;
                // case type_attribute:
                //     break;
                // case type_string:
                //     break;
                case type_float:
                    float f;
                    std::memcpy(&f, &x.data, sizeof(f));
                    os << f;
                    break;
                case type_dimension:
                    print_complex(false);
                    break;
                case type_fraction:
                    print_complex(true);
                    break;
                // case type_dynamic_reference:
                //     break;
                // case type_first_int:
                //     break;
                case type_int_dec:
                    os << std::dec << x.data;
                    break;
                case type_int_hex:
                    os << "0x" << std::hex << x.data;
                    break;
                case type_int_boolean:
                    os << (x.data ? "true" : "false");
                    break;
                // case type_first_color_int:
                //     os << x.data;
                //     break;
                // case type_int_color_argb8:
                //     break;
                // case type_int_color_rgb8:
                //     break;
                // case type_int_color_argb4:
                //     break;
                // case type_int_color_rgb4:
                //     break;
                // case type_last_color_int:
                //     break;
                // case type_last_int:
                //     break;
                default:
                    os << "type" << (int)x.data_type << "/" << x.data;
                }

                return os;
            }
        };

    public:
        axml_parser(buffered_stream bs, tinyxml2::XMLDocument &doc, bool manifest)
            : reader_(bs), xml_doc_(doc), manifest_(manifest)
        {
        }

        void parse()
        {
            xml_stack_.clear();
            root_elem_ = nullptr;

            // Make sure that the file is large enough.
            if (reader_.size() < sizeof(res_chunk_header))
                throw axml_parser_not_an_axml_file("not a binary XML file");

            const auto &header = reader_.get<res_chunk_header>();
            if (header.type != res_xml_type)
                throw axml_parser_not_an_axml_file("not a binary XML file");

            size_t tmp_pos = 0;
            while (reader_.tell() < static_cast<size_t>(header.size))
            {
                tmp_pos = reader_.tell();
                const auto &header = reader_.peek<res_chunk_header>();

                switch (header.type)
                {
                case res_string_pool_type:
                    parse_string_pool();
                    break;
                case res_xml_resource_map_type:
                    parse_resource_map();
                    break;
                case res_xml_start_namespace_type:
                    parse_start_namespace();
                    break;
                case res_xml_end_namespace_type:
                    parse_end_namespace();
                    break;
                case res_xml_start_element_type:
                    parse_xml_start_element();
                    break;
                case res_xml_end_element_type:
                    parse_xml_end_element();
                    break;
                case res_xml_cdata_type:
                    parse_xml_cdata();
                    break;
                default:
                    std::stringstream ss;
                    ss << "unknown chunk type 0x" << std::hex << header.type;
                    throw axml_parser_error(ss.str());
                }

                reader_.seek(header.size + tmp_pos);

                if (reader_.tell() >= reader_.size())
                    break;
            }

            if (root_elem_)
                xml_doc_.InsertEndChild(root_elem_);
            else
                throw axml_parser_error("no root XML element was parsed");
        }

    private:
        std::string utf16le_to_utf8(const uint16_t *data, size_t len)
        {
            std::string result;
            result.reserve(len * 3); // Rough reserve, not exact

            for (size_t i = 0; i < len; ++i)
            {
                uint32_t codepoint = data[i];

                if ((codepoint & 0xFC00) == 0xD800 && i + 1 < len && (data[i + 1] & 0xFC00) == 0xDC00)
                {
                    uint32_t high = codepoint;
                    uint32_t low = data[++i];
                    codepoint = 0x10000 + (((high & 0x3FF) << 10) | (low & 0x3FF));
                }

                if (codepoint <= 0x7F)
                {
                    result += static_cast<char>(codepoint);
                }
                else if (codepoint <= 0x7FF)
                {
                    result += static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F));
                    result += static_cast<char>(0x80 | (codepoint & 0x3F));
                }
                else if (codepoint <= 0xFFFF)
                {
                    result += static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F));
                    result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                    result += static_cast<char>(0x80 | (codepoint & 0x3F));
                }
                else
                {
                    result += static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07));
                    result += static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
                    result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                    result += static_cast<char>(0x80 | (codepoint & 0x3F));
                }
            }

            return result;
        }

        void parse_string_pool()
        {
            /*const auto& header =*/reader_.get<res_chunk_header>();

            auto string_count = reader_.get<uint32_t>();
            auto style_count = reader_.get<uint32_t>();
            auto flags = reader_.get<uint32_t>();
            bool utf8_flag = flags & (1 << 8);
            auto strings_start = reader_.get<uint32_t>();
            /*auto styles_start =*/reader_.get<uint32_t>();

            if (style_count != 0)
                throw axml_parser_error("styles are not supported");

            std::vector<uint32_t> string_offsets(string_count);
            for (auto &off : string_offsets)
                off = reader_.get<uint32_t>();

            strings_.clear();
            strings_.reserve(string_count);
            for (auto off : string_offsets)
            {
                reader_.seek(strings_start + 8 + off);
                strings_.emplace_back();
                auto &str = strings_.back();

                if (utf8_flag)
                {
                    reader_.get<uint8_t>();

                    size_t len = reader_.get<uint8_t>();
                    if (len & 0x80)
                    {
                        /*len |= ((len & 0x7f) << 8) |*/ reader_.get<uint8_t>();
                    }

                    // Fill characters.
                    if (len != 0)
                    {
                        str = reader_.get_c_str();
                    }
                }
                else
                {
                    // Compute the string length.
                    size_t len = reader_.get<uint16_t>();
                    if (len & 0x8000)
                    {
                        len |= ((len & 0x7fff) << 16) | reader_.get<uint16_t>();
                    }

                    // Convert to UTF-8.
                    uint16_t *ptr = new uint16_t(len);
                    reader_.read(reinterpret_cast<uint8_t *>(ptr), len * sizeof(uint16_t));
                    // uint16_t *ptr = &reader_.peek<uint16_t>();
                    //  str = boost::locale::conv::utf_to_utf<char>(ptr, ptr + len);
                    str = utf16le_to_utf8(ptr, len);
                    delete ptr;
                }
            }
        }

        void parse_resource_map()
        {
            const auto &header = reader_.get<res_chunk_header>();

            attr_names_res_ids_.clear();
            size_t entry_count = (header.size - sizeof(header)) / sizeof(uint32_t);

            attr_names_res_ids_.reserve(entry_count);
            for (size_t i = 0; i < entry_count; ++i)
                attr_names_res_ids_.push_back(reader_.get<uint32_t>());
        }

        void parse_start_namespace()
        {
            /*const auto &header =*/reader_.get<res_chunk_header>();

            /*auto line_num =*/reader_.get<uint32_t>();
            /*auto comment =*/reader_.get<uint32_t>();
            auto prefix = reader_.get<uint32_t>();
            auto uri = reader_.get<uint32_t>();

            if (xml_stack_.empty())
                xml_stack_.emplace_back(nullptr);

            xml_stack_.back().namespaces.emplace_back(uri, prefix);
        }

        void parse_end_namespace()
        {
            /*const auto& header =*/reader_.get<res_chunk_header>();

            /*auto line_num =*/reader_.get<uint32_t>();
            /*auto comment =*/reader_.get<uint32_t>();
            /*auto prefix =*/reader_.get<uint32_t>();
            /*auto uri =*/reader_.get<uint32_t>();

            if (!xml_stack_.back().namespaces.empty())
                xml_stack_.back().namespaces.pop_back();
        }

        void parse_xml_start_element()
        {
            reader_.get<res_chunk_header>();     // Skip chunk header
            reader_.get<uint32_t>();             // line_num
            reader_.get<uint32_t>();             // comment
            reader_.get<uint32_t>();             // namespace
            auto name = reader_.get<uint32_t>(); // tag name index

            reader_.get<uint32_t>(); // attribute_size
            auto attribute_count = reader_.get<uint16_t>();
            reader_.get<uint16_t>(); // id_index
            reader_.get<uint16_t>(); // class_index
            reader_.get<uint16_t>(); // style_index

            // Create new XML element
            const std::string &tag_name = strings_[name];

            auto *elem = xml_doc_.NewElement(tag_name.c_str());

            if (xml_stack_.empty())
                xml_stack_.emplace_back(nullptr);

            // Add namespace declarations (xmlns:...)
            for (const auto &ns_pair : xml_stack_.back().namespaces)
            {
                const std::string &prefix = strings_[ns_pair.second];
                const std::string &uri = strings_[ns_pair.first];
                std::string attr = "xmlns:" + prefix;
                elem->SetAttribute(attr.c_str(), uri.c_str());
            }

            if (!manifest_)
            {
                // Insert into tree
                if (!xml_stack_.empty() && xml_stack_.back().elem)
                {
                    xml_stack_.back().elem->InsertEndChild(elem);
                }
                else
                {
                    root_elem_ = elem;
                    if (!xml_stack_.empty())
                        xml_stack_.back().elem = elem;
                    else
                        xml_stack_.emplace_back(elem);
                }

                xml_stack_.emplace_back(elem);
            }
            else
            {
                // Only include <manifest> and <application> tags
                if (tag_name == "manifest")
                {
                    root_elem_ = elem;

                    if (!xml_stack_.empty())
                        xml_stack_.back().elem = elem; // Attach root to dummy
                    else
                        xml_stack_.emplace_back(elem); // Init if truly first
                }
                else if (tag_name == "application" && !xml_stack_.empty() && xml_stack_.back().elem)
                {
                    xml_stack_.back().elem->InsertEndChild(elem);
                    xml_stack_.emplace_back(elem);
                }
                else
                {
                    // Skip other tags, but preserve stack alignment
                    xml_stack_.emplace_back(nullptr);
                    return;
                }
            }

            for (int i = 0; i < attribute_count; ++i)
            {
                auto attr_ns = reader_.get<uint32_t>();
                auto attr_name = reader_.get<uint32_t>();
                auto attr_raw_val = reader_.get<uint32_t>();
                auto value = reader_.get<resource_value>();

                std::string attr_key;

                if (attr_ns != 0xffffffff)
                {
                    auto prefix_id = lookup_prefix(attr_ns);
                    if (prefix_id != 0xffffffff)
                        attr_key += strings_[prefix_id] + ":";
                }

                // Attribute name
                if (strings_[attr_name].empty())
                {
                    if (attr_name >= attr_names_res_ids_.size())
                        throw axml_parser_error("undefined attr name");
                    attr_key += get_resource_string(attr_names_res_ids_[attr_name]);
                }
                else
                    attr_key += strings_[attr_name];

                // Value
                std::stringstream ss;
                if (attr_raw_val != 0xffffffff)
                    ss << strings_[attr_raw_val];
                else
                    ss << value; // Raw dump, can format more clearly if needed

                elem->SetAttribute(attr_key.c_str(), ss.str().c_str());
            }
        }

        void parse_xml_end_element()
        {
            /*const auto& header =*/reader_.get<res_chunk_header>();

            /*auto line_num =*/reader_.get<uint32_t>();
            /*auto comment =*/reader_.get<uint32_t>();
            /*auto ns =*/reader_.get<uint32_t>();
            /*auto name =*/reader_.get<uint32_t>();

            if (!xml_stack_.empty())
                xml_stack_.pop_back();
            else
                throw axml_parser_error("element stack underflow on END_ELEMENT");
        }

        void parse_xml_cdata()
        {
            return;
            /*const auto& header =*/reader_.get<res_chunk_header>();

            /*auto line_num =*/reader_.get<uint32_t>();
            /*auto comment =*/reader_.get<uint32_t>();
            auto text = reader_.get<uint32_t>();
            reader_.get<uint32_t>();
            reader_.get<uint32_t>();

            if (!xml_stack_.empty())
            {
                if (text >= strings_.size())
                    throw axml_parser_error("invalid string index for CDATA text");

                const std::string &cdata_text = strings_[text];
                auto *text_node = xml_doc_.NewText(cdata_text.c_str());
                text_node->SetCData(true); // Mark it as CDATA block
                xml_stack_.back().elem->InsertEndChild(text_node);
            }
        }

        uint32_t lookup_prefix(uint32_t uri)
        {
            for (auto it = std::next(xml_stack_.rbegin()); it != xml_stack_.rend(); ++it)
            {
                const auto &ns_vec = it->namespaces;
                for (auto ns_it = ns_vec.rbegin(); ns_it != ns_vec.rend(); ++ns_it)
                {
                    if (ns_it->first == uri)
                    {
                        return ns_it->second; // prefix ID
                    }
                }
            }
            return 0xffffffff; // not found
        }

        const char *get_resource_string(uint16_t id)
        {
            static const char *attr_names[] = {"theme",
                                               "label",
                                               "icon",
                                               "name",
                                               "manageSpaceActivity",
                                               "allowClearUserData",
                                               "permission",
                                               "readPermission",
                                               "writePermission",
                                               "protectionLevel",
                                               "permissionGroup",
                                               "sharedUserId",
                                               "hasCode",
                                               "persistent",
                                               "enabled",
                                               "debuggable",
                                               "exported",
                                               "process",
                                               "taskAffinity",
                                               "multiprocess",
                                               "finishOnTaskLaunch",
                                               "clearTaskOnLaunch",
                                               "stateNotNeeded",
                                               "excludeFromRecents",
                                               "authorities",
                                               "syncable",
                                               "initOrder",
                                               "grantUriPermissions",
                                               "priority",
                                               "launchMode",
                                               "screenOrientation",
                                               "configChanges",
                                               "description",
                                               "targetPackage",
                                               "handleProfiling",
                                               "functionalTest",
                                               "value",
                                               "resource",
                                               "mimeType",
                                               "scheme",
                                               "host",
                                               "port",
                                               "path",
                                               "pathPrefix",
                                               "pathPattern",
                                               "action",
                                               "data",
                                               "targetClass",
                                               "colorForeground",
                                               "colorBackground",
                                               "backgroundDimAmount",
                                               "disabledAlpha",
                                               "textAppearance",
                                               "textAppearanceInverse",
                                               "textColorPrimary",
                                               "textColorPrimaryDisableOnly",
                                               "textColorSecondary",
                                               "textColorPrimaryInverse",
                                               "textColorSecondaryInverse",
                                               "textColorPrimaryNoDisable",
                                               "textColorSecondaryNoDisable",
                                               "textColorPrimaryInverseNoDisable",
                                               "textColorSecondaryInverseNoDisable",
                                               "textColorHintInverse",
                                               "textAppearanceLarge",
                                               "textAppearanceMedium",
                                               "textAppearanceSmall",
                                               "textAppearanceLargeInverse",
                                               "textAppearanceMediumInverse",
                                               "textAppearanceSmallInverse",
                                               "textCheckMark",
                                               "textCheckMarkInverse",
                                               "buttonStyle",
                                               "buttonStyleSmall",
                                               "buttonStyleInset",
                                               "buttonStyleToggle",
                                               "galleryItemBackground",
                                               "listPreferredItemHeight",
                                               "expandableListPreferredItemPaddingLeft",
                                               "expandableListPreferredChildPaddingLeft",
                                               "expandableListPreferredItemIndicatorLeft",
                                               "expandableListPreferredItemIndicatorRight",
                                               "expandableListPreferredChildIndicatorLeft",
                                               "expandableListPreferredChildIndicatorRight",
                                               "windowBackground",
                                               "windowFrame",
                                               "windowNoTitle",
                                               "windowIsFloating",
                                               "windowIsTranslucent",
                                               "windowContentOverlay",
                                               "windowTitleSize",
                                               "windowTitleStyle",
                                               "windowTitleBackgroundStyle",
                                               "alertDialogStyle",
                                               "panelBackground",
                                               "panelFullBackground",
                                               "panelColorForeground",
                                               "panelColorBackground",
                                               "panelTextAppearance",
                                               "scrollbarSize",
                                               "scrollbarThumbHorizontal",
                                               "scrollbarThumbVertical",
                                               "scrollbarTrackHorizontal",
                                               "scrollbarTrackVertical",
                                               "scrollbarAlwaysDrawHorizontalTrack",
                                               "scrollbarAlwaysDrawVerticalTrack",
                                               "absListViewStyle",
                                               "autoCompleteTextViewStyle",
                                               "checkboxStyle",
                                               "dropDownListViewStyle",
                                               "editTextStyle",
                                               "expandableListViewStyle",
                                               "galleryStyle",
                                               "gridViewStyle",
                                               "imageButtonStyle",
                                               "imageWellStyle",
                                               "listViewStyle",
                                               "listViewWhiteStyle",
                                               "popupWindowStyle",
                                               "progressBarStyle",
                                               "progressBarStyleHorizontal",
                                               "progressBarStyleSmall",
                                               "progressBarStyleLarge",
                                               "seekBarStyle",
                                               "ratingBarStyle",
                                               "ratingBarStyleSmall",
                                               "radioButtonStyle",
                                               "scrollbarStyle",
                                               "scrollViewStyle",
                                               "spinnerStyle",
                                               "starStyle",
                                               "tabWidgetStyle",
                                               "textViewStyle",
                                               "webViewStyle",
                                               "dropDownItemStyle",
                                               "spinnerDropDownItemStyle",
                                               "dropDownHintAppearance",
                                               "spinnerItemStyle",
                                               "mapViewStyle",
                                               "preferenceScreenStyle",
                                               "preferenceCategoryStyle",
                                               "preferenceInformationStyle",
                                               "preferenceStyle",
                                               "checkBoxPreferenceStyle",
                                               "yesNoPreferenceStyle",
                                               "dialogPreferenceStyle",
                                               "editTextPreferenceStyle",
                                               "ringtonePreferenceStyle",
                                               "preferenceLayoutChild",
                                               "textSize",
                                               "typeface",
                                               "textStyle",
                                               "textColor",
                                               "textColorHighlight",
                                               "textColorHint",
                                               "textColorLink",
                                               "state_focused",
                                               "state_window_focused",
                                               "state_enabled",
                                               "state_checkable",
                                               "state_checked",
                                               "state_selected",
                                               "state_active",
                                               "state_single",
                                               "state_first",
                                               "state_middle",
                                               "state_last",
                                               "state_pressed",
                                               "state_expanded",
                                               "state_empty",
                                               "state_above_anchor",
                                               "ellipsize",
                                               "x",
                                               "y",
                                               "windowAnimationStyle",
                                               "gravity",
                                               "autoLink",
                                               "linksClickable",
                                               "entries",
                                               "layout_gravity",
                                               "windowEnterAnimation",
                                               "windowExitAnimation",
                                               "windowShowAnimation",
                                               "windowHideAnimation",
                                               "activityOpenEnterAnimation",
                                               "activityOpenExitAnimation",
                                               "activityCloseEnterAnimation",
                                               "activityCloseExitAnimation",
                                               "taskOpenEnterAnimation",
                                               "taskOpenExitAnimation",
                                               "taskCloseEnterAnimation",
                                               "taskCloseExitAnimation",
                                               "taskToFrontEnterAnimation",
                                               "taskToFrontExitAnimation",
                                               "taskToBackEnterAnimation",
                                               "taskToBackExitAnimation",
                                               "orientation",
                                               "keycode",
                                               "fullDark",
                                               "topDark",
                                               "centerDark",
                                               "bottomDark",
                                               "fullBright",
                                               "topBright",
                                               "centerBright",
                                               "bottomBright",
                                               "bottomMedium",
                                               "centerMedium",
                                               "id",
                                               "tag",
                                               "scrollX",
                                               "scrollY",
                                               "background",
                                               "padding",
                                               "paddingLeft",
                                               "paddingTop",
                                               "paddingRight",
                                               "paddingBottom",
                                               "focusable",
                                               "focusableInTouchMode",
                                               "visibility",
                                               "fitsSystemWindows",
                                               "scrollbars",
                                               "fadingEdge",
                                               "fadingEdgeLength",
                                               "nextFocusLeft",
                                               "nextFocusRight",
                                               "nextFocusUp",
                                               "nextFocusDown",
                                               "clickable",
                                               "longClickable",
                                               "saveEnabled",
                                               "drawingCacheQuality",
                                               "duplicateParentState",
                                               "clipChildren",
                                               "clipToPadding",
                                               "layoutAnimation",
                                               "animationCache",
                                               "persistentDrawingCache",
                                               "alwaysDrawnWithCache",
                                               "addStatesFromChildren",
                                               "descendantFocusability",
                                               "layout",
                                               "inflatedId",
                                               "layout_width",
                                               "layout_height",
                                               "layout_margin",
                                               "layout_marginLeft",
                                               "layout_marginTop",
                                               "layout_marginRight",
                                               "layout_marginBottom",
                                               "listSelector",
                                               "drawSelectorOnTop",
                                               "stackFromBottom",
                                               "scrollingCache",
                                               "textFilterEnabled",
                                               "transcriptMode",
                                               "cacheColorHint",
                                               "dial",
                                               "hand_hour",
                                               "hand_minute",
                                               "format",
                                               "checked",
                                               "button",
                                               "checkMark",
                                               "foreground",
                                               "measureAllChildren",
                                               "groupIndicator",
                                               "childIndicator",
                                               "indicatorLeft",
                                               "indicatorRight",
                                               "childIndicatorLeft",
                                               "childIndicatorRight",
                                               "childDivider",
                                               "animationDuration",
                                               "spacing",
                                               "horizontalSpacing",
                                               "verticalSpacing",
                                               "stretchMode",
                                               "columnWidth",
                                               "numColumns",
                                               "src",
                                               "antialias",
                                               "filter",
                                               "dither",
                                               "scaleType",
                                               "adjustViewBounds",
                                               "maxWidth",
                                               "maxHeight",
                                               "tint",
                                               "baselineAlignBottom",
                                               "cropToPadding",
                                               "textOn",
                                               "textOff",
                                               "baselineAligned",
                                               "baselineAlignedChildIndex",
                                               "weightSum",
                                               "divider",
                                               "dividerHeight",
                                               "choiceMode",
                                               "itemTextAppearance",
                                               "horizontalDivider",
                                               "verticalDivider",
                                               "headerBackground",
                                               "itemBackground",
                                               "itemIconDisabledAlpha",
                                               "rowHeight",
                                               "maxRows",
                                               "maxItemsPerRow",
                                               "moreIcon",
                                               "max",
                                               "progress",
                                               "secondaryProgress",
                                               "indeterminate",
                                               "indeterminateOnly",
                                               "indeterminateDrawable",
                                               "progressDrawable",
                                               "indeterminateDuration",
                                               "indeterminateBehavior",
                                               "minWidth",
                                               "minHeight",
                                               "interpolator",
                                               "thumb",
                                               "thumbOffset",
                                               "numStars",
                                               "rating",
                                               "stepSize",
                                               "isIndicator",
                                               "checkedButton",
                                               "stretchColumns",
                                               "shrinkColumns",
                                               "collapseColumns",
                                               "layout_column",
                                               "layout_span",
                                               "bufferType",
                                               "text",
                                               "hint",
                                               "textScaleX",
                                               "cursorVisible",
                                               "maxLines",
                                               "lines",
                                               "height",
                                               "minLines",
                                               "maxEms",
                                               "ems",
                                               "width",
                                               "minEms",
                                               "scrollHorizontally",
                                               "password",
                                               "singleLine",
                                               "selectAllOnFocus",
                                               "includeFontPadding",
                                               "maxLength",
                                               "shadowColor",
                                               "shadowDx",
                                               "shadowDy",
                                               "shadowRadius",
                                               "numeric",
                                               "digits",
                                               "phoneNumber",
                                               "inputMethod",
                                               "capitalize",
                                               "autoText",
                                               "editable",
                                               "freezesText",
                                               "drawableTop",
                                               "drawableBottom",
                                               "drawableLeft",
                                               "drawableRight",
                                               "drawablePadding",
                                               "completionHint",
                                               "completionHintView",
                                               "completionThreshold",
                                               "dropDownSelector",
                                               "popupBackground",
                                               "inAnimation",
                                               "outAnimation",
                                               "flipInterval",
                                               "fillViewport",
                                               "prompt",
                                               "startYear",
                                               "endYear",
                                               "mode",
                                               "layout_x",
                                               "layout_y",
                                               "layout_weight",
                                               "layout_toLeftOf",
                                               "layout_toRightOf",
                                               "layout_above",
                                               "layout_below",
                                               "layout_alignBaseline",
                                               "layout_alignLeft",
                                               "layout_alignTop",
                                               "layout_alignRight",
                                               "layout_alignBottom",
                                               "layout_alignParentLeft",
                                               "layout_alignParentTop",
                                               "layout_alignParentRight",
                                               "layout_alignParentBottom",
                                               "layout_centerInParent",
                                               "layout_centerHorizontal",
                                               "layout_centerVertical",
                                               "layout_alignWithParentIfMissing",
                                               "layout_scale",
                                               "visible",
                                               "variablePadding",
                                               "constantSize",
                                               "oneshot",
                                               "duration",
                                               "drawable",
                                               "shape",
                                               "innerRadiusRatio",
                                               "thicknessRatio",
                                               "startColor",
                                               "endColor",
                                               "useLevel",
                                               "angle",
                                               "type",
                                               "centerX",
                                               "centerY",
                                               "gradientRadius",
                                               "color",
                                               "dashWidth",
                                               "dashGap",
                                               "radius",
                                               "topLeftRadius",
                                               "topRightRadius",
                                               "bottomLeftRadius",
                                               "bottomRightRadius",
                                               "left",
                                               "top",
                                               "right",
                                               "bottom",
                                               "minLevel",
                                               "maxLevel",
                                               "fromDegrees",
                                               "toDegrees",
                                               "pivotX",
                                               "pivotY",
                                               "insetLeft",
                                               "insetRight",
                                               "insetTop",
                                               "insetBottom",
                                               "shareInterpolator",
                                               "fillBefore",
                                               "fillAfter",
                                               "startOffset",
                                               "repeatCount",
                                               "repeatMode",
                                               "zAdjustment",
                                               "fromXScale",
                                               "toXScale",
                                               "fromYScale",
                                               "toYScale",
                                               "fromXDelta",
                                               "toXDelta",
                                               "fromYDelta",
                                               "toYDelta",
                                               "fromAlpha",
                                               "toAlpha",
                                               "delay",
                                               "animation",
                                               "animationOrder",
                                               "columnDelay",
                                               "rowDelay",
                                               "direction",
                                               "directionPriority",
                                               "factor",
                                               "cycles",
                                               "searchMode",
                                               "searchSuggestAuthority",
                                               "searchSuggestPath",
                                               "searchSuggestSelection",
                                               "searchSuggestIntentAction",
                                               "searchSuggestIntentData",
                                               "queryActionMsg",
                                               "suggestActionMsg",
                                               "suggestActionMsgColumn",
                                               "menuCategory",
                                               "orderInCategory",
                                               "checkableBehavior",
                                               "title",
                                               "titleCondensed",
                                               "alphabeticShortcut",
                                               "numericShortcut",
                                               "checkable",
                                               "selectable",
                                               "orderingFromXml",
                                               "key",
                                               "summary",
                                               "order",
                                               "widgetLayout",
                                               "dependency",
                                               "defaultValue",
                                               "shouldDisableView",
                                               "summaryOn",
                                               "summaryOff",
                                               "disableDependentsState",
                                               "dialogTitle",
                                               "dialogMessage",
                                               "dialogIcon",
                                               "positiveButtonText",
                                               "negativeButtonText",
                                               "dialogLayout",
                                               "entryValues",
                                               "ringtoneType",
                                               "showDefault",
                                               "showSilent",
                                               "scaleWidth",
                                               "scaleHeight",
                                               "scaleGravity",
                                               "ignoreGravity",
                                               "foregroundGravity",
                                               "tileMode",
                                               "targetActivity",
                                               "alwaysRetainTaskState",
                                               "allowTaskReparenting",
                                               "searchButtonText",
                                               "colorForegroundInverse",
                                               "textAppearanceButton",
                                               "listSeparatorTextViewStyle",
                                               "streamType",
                                               "clipOrientation",
                                               "centerColor",
                                               "minSdkVersion",
                                               "windowFullscreen",
                                               "unselectedAlpha",
                                               "progressBarStyleSmallTitle",
                                               "ratingBarStyleIndicator",
                                               "apiKey",
                                               "textColorTertiary",
                                               "textColorTertiaryInverse",
                                               "listDivider",
                                               "soundEffectsEnabled",
                                               "keepScreenOn",
                                               "lineSpacingExtra",
                                               "lineSpacingMultiplier",
                                               "listChoiceIndicatorSingle",
                                               "listChoiceIndicatorMultiple",
                                               "versionCode",
                                               "versionName",
                                               "marqueeRepeatLimit",
                                               "windowNoDisplay",
                                               "backgroundDimEnabled",
                                               "inputType",
                                               "isDefault",
                                               "windowDisablePreview",
                                               "privateImeOptions",
                                               "editorExtras",
                                               "settingsActivity",
                                               "fastScrollEnabled",
                                               "reqTouchScreen",
                                               "reqKeyboardType",
                                               "reqHardKeyboard",
                                               "reqNavigation",
                                               "windowSoftInputMode",
                                               "imeFullscreenBackground",
                                               "noHistory",
                                               "headerDividersEnabled",
                                               "footerDividersEnabled",
                                               "candidatesTextStyleSpans",
                                               "smoothScrollbar",
                                               "reqFiveWayNav",
                                               "keyBackground",
                                               "keyTextSize",
                                               "labelTextSize",
                                               "keyTextColor",
                                               "keyPreviewLayout",
                                               "keyPreviewOffset",
                                               "keyPreviewHeight",
                                               "verticalCorrection",
                                               "popupLayout",
                                               "state_long_pressable",
                                               "keyWidth",
                                               "keyHeight",
                                               "horizontalGap",
                                               "verticalGap",
                                               "rowEdgeFlags",
                                               "codes",
                                               "popupKeyboard",
                                               "popupCharacters",
                                               "keyEdgeFlags",
                                               "isModifier",
                                               "isSticky",
                                               "isRepeatable",
                                               "iconPreview",
                                               "keyOutputText",
                                               "keyLabel",
                                               "keyIcon",
                                               "keyboardMode",
                                               "isScrollContainer",
                                               "fillEnabled",
                                               "updatePeriodMillis",
                                               "initialLayout",
                                               "voiceSearchMode",
                                               "voiceLanguageModel",
                                               "voicePromptText",
                                               "voiceLanguage",
                                               "voiceMaxResults",
                                               "bottomOffset",
                                               "topOffset",
                                               "allowSingleTap",
                                               "handle",
                                               "content",
                                               "animateOnClick",
                                               "configure",
                                               "hapticFeedbackEnabled",
                                               "innerRadius",
                                               "thickness",
                                               "sharedUserLabel",
                                               "dropDownWidth",
                                               "dropDownAnchor",
                                               "imeOptions",
                                               "imeActionLabel",
                                               "imeActionId",
                                               "UNKNOWN",
                                               "imeExtractEnterAnimation",
                                               "imeExtractExitAnimation",
                                               "tension",
                                               "extraTension",
                                               "anyDensity",
                                               "searchSuggestThreshold",
                                               "includeInGlobalSearch",
                                               "onClick",
                                               "targetSdkVersion",
                                               "maxSdkVersion",
                                               "testOnly",
                                               "contentDescription",
                                               "gestureStrokeWidth",
                                               "gestureColor",
                                               "uncertainGestureColor",
                                               "fadeOffset",
                                               "fadeDuration",
                                               "gestureStrokeType",
                                               "gestureStrokeLengthThreshold",
                                               "gestureStrokeSquarenessThreshold",
                                               "gestureStrokeAngleThreshold",
                                               "eventsInterceptionEnabled",
                                               "fadeEnabled",
                                               "backupAgent",
                                               "allowBackup",
                                               "glEsVersion",
                                               "queryAfterZeroResults",
                                               "dropDownHeight",
                                               "smallScreens",
                                               "normalScreens",
                                               "largeScreens",
                                               "progressBarStyleInverse",
                                               "progressBarStyleSmallInverse",
                                               "progressBarStyleLargeInverse",
                                               "searchSettingsDescription",
                                               "textColorPrimaryInverseDisableOnly",
                                               "autoUrlDetect",
                                               "resizeable",
                                               "required",
                                               "accountType",
                                               "contentAuthority",
                                               "userVisible",
                                               "windowShowWallpaper",
                                               "wallpaperOpenEnterAnimation",
                                               "wallpaperOpenExitAnimation",
                                               "wallpaperCloseEnterAnimation",
                                               "wallpaperCloseExitAnimation",
                                               "wallpaperIntraOpenEnterAnimation",
                                               "wallpaperIntraOpenExitAnimation",
                                               "wallpaperIntraCloseEnterAnimation",
                                               "wallpaperIntraCloseExitAnimation",
                                               "supportsUploading",
                                               "killAfterRestore",
                                               "restoreNeedsApplication",
                                               "smallIcon",
                                               "accountPreferences",
                                               "textAppearanceSearchResultSubtitle",
                                               "textAppearanceSearchResultTitle",
                                               "summaryColumn",
                                               "detailColumn",
                                               "detailSocialSummary",
                                               "thumbnail",
                                               "detachWallpaper",
                                               "finishOnCloseSystemDialogs",
                                               "scrollbarFadeDuration",
                                               "scrollbarDefaultDelayBeforeFade",
                                               "fadeScrollbars",
                                               "colorBackgroundCacheHint",
                                               "dropDownHorizontalOffset",
                                               "dropDownVerticalOffset",
                                               "quickContactBadgeStyleWindowSmall",
                                               "quickContactBadgeStyleWindowMedium",
                                               "quickContactBadgeStyleWindowLarge",
                                               "quickContactBadgeStyleSmallWindowSmall",
                                               "quickContactBadgeStyleSmallWindowMedium",
                                               "quickContactBadgeStyleSmallWindowLarge",
                                               "author",
                                               "autoStart",
                                               "expandableListViewWhiteStyle",
                                               "installLocation",
                                               "vmSafeMode",
                                               "webTextViewStyle",
                                               "restoreAnyVersion",
                                               "tabStripLeft",
                                               "tabStripRight",
                                               "tabStripEnabled",
                                               "logo",
                                               "xlargeScreens",
                                               "immersive",
                                               "overScrollMode",
                                               "overScrollHeader",
                                               "overScrollFooter",
                                               "filterTouchesWhenObscured",
                                               "textSelectHandleLeft",
                                               "textSelectHandleRight",
                                               "textSelectHandle",
                                               "textSelectHandleWindowStyle",
                                               "popupAnimationStyle",
                                               "screenSize",
                                               "screenDensity",
                                               "allContactsName",
                                               "windowActionBar",
                                               "actionBarStyle",
                                               "navigationMode",
                                               "displayOptions",
                                               "subtitle",
                                               "customNavigationLayout",
                                               "hardwareAccelerated",
                                               "measureWithLargestChild",
                                               "animateFirstView",
                                               "dropDownSpinnerStyle",
                                               "actionDropDownStyle",
                                               "actionButtonStyle",
                                               "showAsAction",
                                               "previewImage",
                                               "actionModeBackground",
                                               "actionModeCloseDrawable",
                                               "windowActionModeOverlay",
                                               "valueFrom",
                                               "valueTo",
                                               "valueType",
                                               "propertyName",
                                               "ordering",
                                               "fragment",
                                               "windowActionBarOverlay",
                                               "fragmentOpenEnterAnimation",
                                               "fragmentOpenExitAnimation",
                                               "fragmentCloseEnterAnimation",
                                               "fragmentCloseExitAnimation",
                                               "fragmentFadeEnterAnimation",
                                               "fragmentFadeExitAnimation",
                                               "actionBarSize",
                                               "imeSubtypeLocale",
                                               "imeSubtypeMode",
                                               "imeSubtypeExtraValue",
                                               "splitMotionEvents",
                                               "listChoiceBackgroundIndicator",
                                               "spinnerMode",
                                               "animateLayoutChanges",
                                               "actionBarTabStyle",
                                               "actionBarTabBarStyle",
                                               "actionBarTabTextStyle",
                                               "actionOverflowButtonStyle",
                                               "actionModeCloseButtonStyle",
                                               "titleTextStyle",
                                               "subtitleTextStyle",
                                               "iconifiedByDefault",
                                               "actionLayout",
                                               "actionViewClass",
                                               "activatedBackgroundIndicator",
                                               "state_activated",
                                               "listPopupWindowStyle",
                                               "popupMenuStyle",
                                               "textAppearanceLargePopupMenu",
                                               "textAppearanceSmallPopupMenu",
                                               "breadCrumbTitle",
                                               "breadCrumbShortTitle",
                                               "listDividerAlertDialog",
                                               "textColorAlertDialogListItem",
                                               "loopViews",
                                               "dialogTheme",
                                               "alertDialogTheme",
                                               "dividerVertical",
                                               "homeAsUpIndicator",
                                               "enterFadeDuration",
                                               "exitFadeDuration",
                                               "selectableItemBackground",
                                               "autoAdvanceViewId",
                                               "useIntrinsicSizeAsMinimum",
                                               "actionModeCutDrawable",
                                               "actionModeCopyDrawable",
                                               "actionModePasteDrawable",
                                               "textEditPasteWindowLayout",
                                               "textEditNoPasteWindowLayout",
                                               "textIsSelectable",
                                               "windowEnableSplitTouch",
                                               "indeterminateProgressStyle",
                                               "progressBarPadding",
                                               "animationResolution",
                                               "state_accelerated",
                                               "baseline",
                                               "homeLayout",
                                               "opacity",
                                               "alpha",
                                               "transformPivotX",
                                               "transformPivotY",
                                               "translationX",
                                               "translationY",
                                               "scaleX",
                                               "scaleY",
                                               "rotation",
                                               "rotationX",
                                               "rotationY",
                                               "showDividers",
                                               "dividerPadding",
                                               "borderlessButtonStyle",
                                               "dividerHorizontal",
                                               "itemPadding",
                                               "buttonBarStyle",
                                               "buttonBarButtonStyle",
                                               "segmentedButtonStyle",
                                               "staticWallpaperPreview",
                                               "allowParallelSyncs",
                                               "isAlwaysSyncable",
                                               "verticalScrollbarPosition",
                                               "fastScrollAlwaysVisible",
                                               "fastScrollThumbDrawable",
                                               "fastScrollPreviewBackgroundLeft",
                                               "fastScrollPreviewBackgroundRight",
                                               "fastScrollTrackDrawable",
                                               "fastScrollOverlayPosition",
                                               "customTokens",
                                               "nextFocusForward",
                                               "firstDayOfWeek",
                                               "showWeekNumber",
                                               "minDate",
                                               "maxDate",
                                               "shownWeekCount",
                                               "selectedWeekBackgroundColor",
                                               "focusedMonthDateColor",
                                               "unfocusedMonthDateColor",
                                               "weekNumberColor",
                                               "weekSeparatorLineColor",
                                               "selectedDateVerticalBar",
                                               "weekDayTextAppearance",
                                               "dateTextAppearance",
                                               "UNKNOWN",
                                               "spinnersShown",
                                               "calendarViewShown",
                                               "state_multiline",
                                               "detailsElementBackground",
                                               "textColorHighlightInverse",
                                               "textColorLinkInverse",
                                               "editTextColor",
                                               "editTextBackground",
                                               "horizontalScrollViewStyle",
                                               "layerType",
                                               "alertDialogIcon",
                                               "windowMinWidthMajor",
                                               "windowMinWidthMinor",
                                               "queryHint",
                                               "fastScrollTextColor",
                                               "largeHeap",
                                               "windowCloseOnTouchOutside",
                                               "datePickerStyle",
                                               "calendarViewStyle",
                                               "textEditSidePasteWindowLayout",
                                               "textEditSideNoPasteWindowLayout",
                                               "actionMenuTextAppearance",
                                               "actionMenuTextColor",
                                               "textCursorDrawable",
                                               "resizeMode",
                                               "requiresSmallestWidthDp",
                                               "compatibleWidthLimitDp",
                                               "largestWidthLimitDp",
                                               "state_hovered",
                                               "state_drag_can_accept",
                                               "state_drag_hovered",
                                               "stopWithTask",
                                               "switchTextOn",
                                               "switchTextOff",
                                               "switchPreferenceStyle",
                                               "switchTextAppearance",
                                               "track",
                                               "switchMinWidth",
                                               "switchPadding",
                                               "thumbTextPadding",
                                               "textSuggestionsWindowStyle",
                                               "textEditSuggestionItemLayout",
                                               "rowCount",
                                               "rowOrderPreserved",
                                               "columnCount",
                                               "columnOrderPreserved",
                                               "useDefaultMargins",
                                               "alignmentMode",
                                               "layout_row",
                                               "layout_rowSpan",
                                               "layout_columnSpan",
                                               "actionModeSelectAllDrawable",
                                               "isAuxiliary",
                                               "accessibilityEventTypes",
                                               "packageNames",
                                               "accessibilityFeedbackType",
                                               "notificationTimeout",
                                               "accessibilityFlags",
                                               "canRetrieveWindowContent",
                                               "listPreferredItemHeightLarge",
                                               "listPreferredItemHeightSmall",
                                               "actionBarSplitStyle",
                                               "actionProviderClass",
                                               "backgroundStacked",
                                               "backgroundSplit",
                                               "textAllCaps",
                                               "colorPressedHighlight",
                                               "colorLongPressedHighlight",
                                               "colorFocusedHighlight",
                                               "colorActivatedHighlight",
                                               "colorMultiSelectHighlight",
                                               "drawableStart",
                                               "drawableEnd",
                                               "actionModeStyle",
                                               "minResizeWidth",
                                               "minResizeHeight",
                                               "actionBarWidgetTheme",
                                               "uiOptions",
                                               "subtypeLocale",
                                               "subtypeExtraValue",
                                               "actionBarDivider",
                                               "actionBarItemBackground",
                                               "actionModeSplitBackground",
                                               "textAppearanceListItem",
                                               "textAppearanceListItemSmall",
                                               "targetDescriptions",
                                               "directionDescriptions",
                                               "overridesImplicitlyEnabledSubtype",
                                               "listPreferredItemPaddingLeft",
                                               "listPreferredItemPaddingRight",
                                               "requiresFadingEdge",
                                               "publicKey",
                                               "parentActivityName",
                                               "UNKNOWN",
                                               "isolatedProcess",
                                               "importantForAccessibility",
                                               "keyboardLayout",
                                               "fontFamily",
                                               "mediaRouteButtonStyle",
                                               "mediaRouteTypes",
                                               "supportsRtl",
                                               "textDirection",
                                               "textAlignment",
                                               "layoutDirection",
                                               "paddingStart",
                                               "paddingEnd",
                                               "layout_marginStart",
                                               "layout_marginEnd",
                                               "layout_toStartOf",
                                               "layout_toEndOf",
                                               "layout_alignStart",
                                               "layout_alignEnd",
                                               "layout_alignParentStart",
                                               "layout_alignParentEnd",
                                               "listPreferredItemPaddingStart",
                                               "listPreferredItemPaddingEnd",
                                               "singleUser",
                                               "presentationTheme",
                                               "subtypeId",
                                               "initialKeyguardLayout",
                                               "UNKNOWN",
                                               "widgetCategory",
                                               "permissionGroupFlags",
                                               "labelFor",
                                               "permissionFlags",
                                               "checkedTextViewStyle",
                                               "showOnLockScreen",
                                               "format12Hour",
                                               "format24Hour",
                                               "timeZone",
                                               "mipMap",
                                               "mirrorForRtl",
                                               "windowOverscan",
                                               "requiredForAllUsers",
                                               "indicatorStart",
                                               "indicatorEnd",
                                               "childIndicatorStart",
                                               "childIndicatorEnd",
                                               "restrictedAccountType",
                                               "requiredAccountType",
                                               "canRequestTouchExplorationMode",
                                               "canRequestEnhancedWebAccessibility",
                                               "canRequestFilterKeyEvents",
                                               "layoutMode",
                                               "keySet",
                                               "targetId",
                                               "fromScene",
                                               "toScene",
                                               "transition",
                                               "transitionOrdering",
                                               "fadingMode",
                                               "startDelay",
                                               "ssp",
                                               "sspPrefix",
                                               "sspPattern",
                                               "addPrintersActivity",
                                               "vendor",
                                               "category",
                                               "isAsciiCapable",
                                               "autoMirrored",
                                               "supportsSwitchingToNextInputMethod",
                                               "requireDeviceUnlock",
                                               "apduServiceBanner",
                                               "accessibilityLiveRegion",
                                               "windowTranslucentStatus",
                                               "windowTranslucentNavigation",
                                               "advancedPrintOptionsActivity",
                                               "banner",
                                               "windowSwipeToDismiss",
                                               "isGame",
                                               "allowEmbedded",
                                               "setupActivity",
                                               "fastScrollStyle",
                                               "windowContentTransitions",
                                               "windowContentTransitionManager",
                                               "translationZ",
                                               "tintMode",
                                               "controlX1",
                                               "controlY1",
                                               "controlX2",
                                               "controlY2",
                                               "transitionName",
                                               "transitionGroup",
                                               "viewportWidth",
                                               "viewportHeight",
                                               "fillColor",
                                               "pathData",
                                               "strokeColor",
                                               "strokeWidth",
                                               "trimPathStart",
                                               "trimPathEnd",
                                               "trimPathOffset",
                                               "strokeLineCap",
                                               "strokeLineJoin",
                                               "strokeMiterLimit",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "colorControlNormal",
                                               "colorControlActivated",
                                               "colorButtonNormal",
                                               "colorControlHighlight",
                                               "persistableMode",
                                               "titleTextAppearance",
                                               "subtitleTextAppearance",
                                               "slideEdge",
                                               "actionBarTheme",
                                               "textAppearanceListItemSecondary",
                                               "colorPrimary",
                                               "colorPrimaryDark",
                                               "colorAccent",
                                               "nestedScrollingEnabled",
                                               "windowEnterTransition",
                                               "windowExitTransition",
                                               "windowSharedElementEnterTransition",
                                               "windowSharedElementExitTransition",
                                               "windowAllowReturnTransitionOverlap",
                                               "windowAllowEnterTransitionOverlap",
                                               "sessionService",
                                               "stackViewStyle",
                                               "switchStyle",
                                               "elevation",
                                               "excludeId",
                                               "excludeClass",
                                               "hideOnContentScroll",
                                               "actionOverflowMenuStyle",
                                               "documentLaunchMode",
                                               "maxRecents",
                                               "autoRemoveFromRecents",
                                               "stateListAnimator",
                                               "toId",
                                               "fromId",
                                               "reversible",
                                               "splitTrack",
                                               "targetName",
                                               "excludeName",
                                               "matchOrder",
                                               "windowDrawsSystemBarBackgrounds",
                                               "statusBarColor",
                                               "navigationBarColor",
                                               "contentInsetStart",
                                               "contentInsetEnd",
                                               "contentInsetLeft",
                                               "contentInsetRight",
                                               "paddingMode",
                                               "layout_rowWeight",
                                               "layout_columnWeight",
                                               "translateX",
                                               "translateY",
                                               "selectableItemBackgroundBorderless",
                                               "elegantTextHeight",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "UNKNOWN",
                                               "windowTransitionBackgroundFadeDuration",
                                               "overlapAnchor",
                                               "progressTint",
                                               "progressTintMode",
                                               "progressBackgroundTint",
                                               "progressBackgroundTintMode",
                                               "secondaryProgressTint",
                                               "secondaryProgressTintMode",
                                               "indeterminateTint",
                                               "indeterminateTintMode",
                                               "backgroundTint",
                                               "backgroundTintMode",
                                               "foregroundTint",
                                               "foregroundTintMode",
                                               "buttonTint",
                                               "buttonTintMode",
                                               "thumbTint",
                                               "thumbTintMode",
                                               "fullBackupOnly",
                                               "propertyXName",
                                               "propertyYName",
                                               "relinquishTaskIdentity",
                                               "tileModeX",
                                               "tileModeY",
                                               "actionModeShareDrawable",
                                               "actionModeFindDrawable",
                                               "actionModeWebSearchDrawable",
                                               "transitionVisibilityMode",
                                               "minimumHorizontalAngle",
                                               "minimumVerticalAngle",
                                               "maximumAngle",
                                               "searchViewStyle",
                                               "closeIcon",
                                               "goIcon",
                                               "searchIcon",
                                               "voiceIcon",
                                               "commitIcon",
                                               "suggestionRowLayout",
                                               "queryBackground",
                                               "submitBackground",
                                               "buttonBarPositiveButtonStyle",
                                               "buttonBarNeutralButtonStyle",
                                               "buttonBarNegativeButtonStyle",
                                               "popupElevation",
                                               "actionBarPopupTheme",
                                               "multiArch",
                                               "touchscreenBlocksFocus",
                                               "windowElevation",
                                               "launchTaskBehindTargetAnimation",
                                               "launchTaskBehindSourceAnimation",
                                               "restrictionType",
                                               "dayOfWeekBackground",
                                               "dayOfWeekTextAppearance",
                                               "headerMonthTextAppearance",
                                               "headerDayOfMonthTextAppearance",
                                               "headerYearTextAppearance",
                                               "yearListItemTextAppearance",
                                               "yearListSelectorColor",
                                               "calendarTextColor",
                                               "recognitionService",
                                               "timePickerStyle",
                                               "timePickerDialogTheme",
                                               "headerTimeTextAppearance",
                                               "headerAmPmTextAppearance",
                                               "numbersTextColor",
                                               "numbersBackgroundColor",
                                               "numbersSelectorColor",
                                               "amPmTextColor",
                                               "amPmBackgroundColor",
                                               "UNKNOWN",
                                               "checkMarkTint",
                                               "checkMarkTintMode",
                                               "popupTheme",
                                               "toolbarStyle",
                                               "windowClipToOutline",
                                               "datePickerDialogTheme",
                                               "showText",
                                               "windowReturnTransition",
                                               "windowReenterTransition",
                                               "windowSharedElementReturnTransition",
                                               "windowSharedElementReenterTransition",
                                               "resumeWhilePausing",
                                               "datePickerMode",
                                               "timePickerMode",
                                               "inset",
                                               "letterSpacing",
                                               "fontFeatureSettings",
                                               "outlineProvider",
                                               "contentAgeHint",
                                               "country",
                                               "windowSharedElementsUseOverlay",
                                               "reparent",
                                               "reparentWithOverlay",
                                               "ambientShadowAlpha",
                                               "spotShadowAlpha",
                                               "navigationIcon",
                                               "navigationContentDescription",
                                               "fragmentExitTransition",
                                               "fragmentEnterTransition",
                                               "fragmentSharedElementEnterTransition",
                                               "fragmentReturnTransition",
                                               "fragmentSharedElementReturnTransition",
                                               "fragmentReenterTransition",
                                               "fragmentAllowEnterTransitionOverlap",
                                               "fragmentAllowReturnTransitionOverlap",
                                               "patternPathData",
                                               "strokeAlpha",
                                               "fillAlpha",
                                               "windowActivityTransitions",
                                               "colorEdgeEffect",
                                               "resizeClip",
                                               "collapseContentDescription",
                                               "accessibilityTraversalBefore",
                                               "accessibilityTraversalAfter",
                                               "dialogPreferredPadding",
                                               "searchHintIcon",
                                               "revisionCode",
                                               "drawableTint",
                                               "drawableTintMode",
                                               "fraction",
                                               "trackTint",
                                               "trackTintMode",
                                               "start",
                                               "end",
                                               "breakStrategy",
                                               "hyphenationFrequency",
                                               "allowUndo",
                                               "windowLightStatusBar",
                                               "numbersInnerTextColor",
                                               "colorBackgroundFloating",
                                               "titleTextColor",
                                               "subtitleTextColor",
                                               "thumbPosition",
                                               "scrollIndicators",
                                               "contextClickable",
                                               "fingerprintAuthDrawable",
                                               "logoDescription",
                                               "extractNativeLibs",
                                               "fullBackupContent",
                                               "usesCleartextTraffic",
                                               "lockTaskMode",
                                               "autoVerify",
                                               "showForAllUsers",
                                               "supportsAssist",
                                               "supportsLaunchVoiceAssistFromKeyguard",
                                               "listMenuViewStyle",
                                               "subMenuArrow",
                                               "defaultWidth",
                                               "defaultHeight",
                                               "resizeableActivity",
                                               "supportsPictureInPicture",
                                               "titleMargin",
                                               "titleMarginStart",
                                               "titleMarginEnd",
                                               "titleMarginTop",
                                               "titleMarginBottom",
                                               "maxButtonHeight",
                                               "buttonGravity",
                                               "collapseIcon",
                                               "level",
                                               "contextPopupMenuStyle",
                                               "textAppearancePopupMenuHeader",
                                               "windowBackgroundFallback",
                                               "defaultToDeviceProtectedStorage",
                                               "directBootAware",
                                               "preferenceFragmentStyle",
                                               "canControlMagnification",
                                               "languageTag",
                                               "pointerIcon",
                                               "tickMark",
                                               "tickMarkTint",
                                               "tickMarkTintMode",
                                               "canPerformGestures",
                                               "externalService",
                                               "supportsLocalInteraction",
                                               "startX",
                                               "startY",
                                               "endX",
                                               "endY",
                                               "offset",
                                               "use32bitAbi",
                                               "bitmap",
                                               "hotSpotX",
                                               "hotSpotY",
                                               "version",
                                               "backupInForeground",
                                               "countDown",
                                               "canRecord",
                                               "tunerCount",
                                               "fillType",
                                               "popupEnterTransition",
                                               "popupExitTransition",
                                               "forceHasOverlappingRendering",
                                               "contentInsetStartWithNavigation",
                                               "contentInsetEndWithActions",
                                               "numberPickerStyle",
                                               "enableVrMode",
                                               "UNKNOWN",
                                               "networkSecurityConfig",
                                               "shortcutId",
                                               "shortcutShortLabel",
                                               "shortcutLongLabel",
                                               "shortcutDisabledMessage",
                                               "roundIcon",
                                               "contextUri",
                                               "contextDescription",
                                               "showMetadataInPreview",
                                               "colorSecondary"};

            // For now, we only care about the attribute names.
            id -= 0x1010000;
            if (id >= sizeof(attr_names) / sizeof(attr_names[0]))
            {
                throw axml_parser_error("invalid resource id");
            }
            return attr_names[id];
        }

    private:
        buffered_stream reader_;
        std::vector<std::string> strings_;
        tinyxml2::XMLDocument &xml_doc_;
        struct xml_stack_item
        {
            tinyxml2::XMLElement *elem;
            std::vector<std::pair<uint32_t, uint32_t>> namespaces;
            explicit xml_stack_item(tinyxml2::XMLElement *e) : elem(e)
            {
            }
        };
        std::vector<xml_stack_item> xml_stack_;
        tinyxml2::XMLElement *root_elem_ = nullptr;
        bool manifest_;
    };
}

bool axml::read_label_icon(const char *path, std::string &label, std::string &icon)
{
    bool ret = 1;

    void *zip = mz_zip_reader_create();
    if (!zip)
    {
        return false;
    }

    int32_t err = MZ_OK;

    err = mz_zip_reader_open_file(zip, path);
    if (err != MZ_OK)
    {
        mz_zip_reader_delete(&zip);
        return false;
    }

    err = mz_zip_reader_locate_entry(zip, "AndroidManifest.xml", 1);
    if (err != MZ_OK)
    {
        mz_zip_reader_close(zip);
        mz_zip_reader_delete(&zip);
        return false;
    }

    err = mz_zip_reader_entry_open(zip);
    if (err != MZ_OK)
    {
        mz_zip_reader_close(zip);
        mz_zip_reader_delete(&zip);
        return false;
    }

    try
    {
        buffered_stream bs(zip);
        tinyxml2::XMLDocument doc;
        axml_parser p(bs, doc, true);
        p.parse();

        // doc.Print();

        tinyxml2::XMLElement *element = doc.FirstChildElement("manifest");
        if (!element)
            throw;

        tinyxml2::XMLElement *sub_element = element->FirstChildElement("application");
        if (!sub_element)
            throw;

        const char *label_attr = sub_element->Attribute("android:label");
        const char *icon_attr = sub_element->Attribute("android:icon");

        if (!label_attr)
            label_attr = sub_element->Attribute("label");
        if (!icon_attr)
            icon_attr = sub_element->Attribute("icon");

        label = label_attr ? label_attr : "";
        icon = icon_attr ? icon_attr : "";
    }
    catch (std::exception &ex)
    {
        // std::cerr << ex.what();
        ret = 0;
    }

    return ret;
}

bool axml::read_icon_xml(const char *path, const char *entry, std::string &bg_icon, std::string &fg_icon)
{
    bool ret = 1;

    void *zip = mz_zip_reader_create();
    if (!zip)
    {
        return false;
    }

    int32_t err = MZ_OK;

    err = mz_zip_reader_open_file(zip, path);
    if (err != MZ_OK)
    {
        mz_zip_reader_delete(&zip);
        return false;
    }

    err = mz_zip_reader_locate_entry(zip, entry, 1);
    if (err != MZ_OK)
    {
        mz_zip_reader_close(zip);
        mz_zip_reader_delete(&zip);
        return false;
    }

    err = mz_zip_reader_entry_open(zip);
    if (err != MZ_OK)
    {
        mz_zip_reader_close(zip);
        mz_zip_reader_delete(&zip);
        return false;
    }

    try
    {
        buffered_stream bs(zip);
        tinyxml2::XMLDocument doc;
        axml_parser p(bs, doc, false);
        p.parse();

        //doc.Print();

        tinyxml2::XMLElement *element = doc.FirstChildElement("adaptive-icon");
        if (!element)
            throw;

        tinyxml2::XMLElement *bg_element = element->FirstChildElement("background");
        tinyxml2::XMLElement *fg_element = element->FirstChildElement("background");

        const char *bg_attr = bg_element ? bg_element->FindAttribute("android:drawable") ? bg_element->FindAttribute("android:drawable")->Value() : nullptr
                                         : nullptr;
        const char *fg_attr = fg_element ? fg_element->FindAttribute("android:drawable") ? fg_element->FindAttribute("android:drawable")->Value() : nullptr
                                         : nullptr;

        bg_icon = bg_attr ? bg_attr : "";
        fg_icon = fg_attr ? fg_attr : ""; 
    }
    catch (std::exception &ex)
    {
        // std::cerr << ex.what();
        ret = 0;
    }

    return ret;
}