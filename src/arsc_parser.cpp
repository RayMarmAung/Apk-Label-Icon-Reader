#include <locale>
#include <codecvt>
#include <sstream>
#include <iomanip>
#include <regex>

#include "mz.h"
#include "mz_strm.h"
#include "mz_strm_buf.h"
#include "mz_strm_mem.h"
#include "mz_strm_os.h"
#include "mz_zip.h"
#include "mz_zip_rw.h"

#include "arsc_parser.hpp"
#include "ResourcesType.h"
#include "BufferedStream.h"

using std::string;

static string toUtf8(const std::u16string &str16)
{
    return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>()
        .to_bytes(str16);
}

static uint32_t getNumber(string str)
{
    uint32_t id = -1;
    size_t slash = str.find('/');
    if (slash != string::npos)
    {
        string number_part = str.substr(slash + 1);
        std::stringstream ss(number_part);
        ss >> id;
    }

    return id;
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
    return -1;
}

static bool validDValue(const std::string &input)
{
    std::regex pattern(R"(t=0x[0-9a-fA-F]+[ \t]+d=0x[0-9a-fA-F]+[ \t]+\([ \t]*s=0x[0-9a-fA-F]+[ \t]+r=0x[0-9a-fA-F]+[ \t]*\))");
    return std::regex_match(input, pattern);
}

namespace arsc
{
    class arsc_parser
    {
    public:
        arsc_parser(buffered_stream bs) : reader_(bs)
        {
        }

        void parse(uint32_t lbl_id, uint32_t icon_id, string &label, string &icon)
        {
            bool lbl_found = (lbl_id == -1) ? 1 : 0;
            bool icon_found = (icon_id == -1) ? 1 : 0;

            uint8_t lbl_pkg_id = 0xFF;
            uint8_t lbl_type_id = 0xFF;
            uint16_t lbl_entry_id = 0xFFFF;
            if (!lbl_found)
            {
                lbl_pkg_id = lbl_id >> 24;
                lbl_type_id = (lbl_id >> 16) & 0xFF;
                lbl_entry_id = lbl_id & 0xFFFF;
            }

            uint8_t icon_pkg_id = 0xFF;
            uint8_t icon_type_id = 0xFF;
            uint16_t icon_entry_id = 0xFFFF;
            if (!icon_found)
            {
                icon_pkg_id = icon_id >> 24;
                icon_type_id = (icon_id >> 16) & 0xFF;
                icon_entry_id = icon_id & 0xFFFF;
            }

            tablehdr_ = reader_.get<ResTable_header>();

            strPtr_ = std::make_shared<ResStringPool>();
            reader_.read(reinterpret_cast<uint8_t *>(&strPtr_->header), sizeof(ResStringPool_header));
            if (strPtr_->header.header.type != RES_STRING_POOL_TYPE)
                throw;

            strPtr_->pOffsets = std::shared_ptr<uint32_t>(new uint32_t[strPtr_->header.stringCount],
                                                          std::default_delete<uint32_t[]>());
            const uint32_t offsetSize = sizeof(uint32_t) * strPtr_->header.stringCount;
            reader_.read(reinterpret_cast<uint8_t *>(strPtr_->pOffsets.get()), offsetSize);

            uint32_t seek = strPtr_->header.stringsStart - strPtr_->header.header.headerSize - offsetSize;
            reader_.skip(seek);

            const uint32_t strBuffSize = strPtr_->header.styleCount > 0 ? strPtr_->header.stylesStart - strPtr_->header.stringsStart : strPtr_->header.header.size - strPtr_->header.stringsStart;

            strPtr_->pStrings = std::shared_ptr<byte>(new byte[strBuffSize], std::default_delete<byte[]>());
            reader_.read(reinterpret_cast<uint8_t *>(strPtr_->pStrings.get()), strBuffSize);

            if (strPtr_->header.styleCount > 0)
            {
                seek = strPtr_->header.header.size - strPtr_->header.stringsStart - strBuffSize;
                reader_.skip(seek);
            }

            for (uint32_t i = 0; i < tablehdr_.packageCount; i++)
            {
                if (lbl_found && icon_found)
                    break;

                PackageResourcePtr resPtr = std::make_shared<PackageResource>();
                reader_.read(reinterpret_cast<uint8_t *>(&resPtr->header), sizeof(ResTable_package));

                if (resPtr->header.id != lbl_pkg_id && resPtr->header.id != icon_pkg_id)
                {
                    seek = resPtr->header.header.size - sizeof(ResTable_package);
                    reader_.skip(seek);
                    continue;
                }

                uint64_t totalsize = resPtr->header.header.size;
                uint64_t currentsize = resPtr->header.header.headerSize;

                // no need information from pTypes, so skip it
                resPtr->pTypes = parseResStringPool(true, currentsize);

                // no need information from pKeys, so skip it, if need key string important to unskip
                resPtr->pKeys = parseResStringPool(true, currentsize);

                ResChunk_header chunkHdr{};
                while (currentsize < totalsize)
                {
                    if (lbl_found && icon_found)
                        break;

                    chunkHdr = reader_.peek<ResChunk_header>();
                    currentsize += chunkHdr.size;

                    if (chunkHdr.type == RES_TABLE_PACKAGE_TYPE)
                    {
                        break;
                    }
                    else if (chunkHdr.type == RES_TABLE_TYPE_TYPE)
                    {
                        bool search = 0;

                        ResTableTypePtr tablePtr = std::make_shared<ResTableType>();
                        reader_.readN(reinterpret_cast<uint8_t *>(&tablePtr->header), sizeof(ResTable_type));

                        // just need label and icon tablePtr
                        if (tablePtr->header.id != lbl_type_id && tablePtr->header.id != icon_type_id)
                        {
                            reader_.skip(chunkHdr.size);
                            continue;
                        }

                        // skip if label is already found
                        if (tablePtr->header.id == lbl_type_id && lbl_found)
                        {
                            reader_.skip(chunkHdr.size);
                            continue;
                        }

                        // skip if icon is already found
                        if (tablePtr->header.id == icon_type_id && icon_found)
                        {
                            reader_.skip(chunkHdr.size);
                            continue;
                        }

                        reader_.skip(tablePtr->header.header.headerSize);

                        tablePtr->entryPool = parseEntryPool(tablePtr->header.entryCount,
                                                             tablePtr->header.entriesStart - tablePtr->header.header.headerSize,
                                                             tablePtr->header.header.size - tablePtr->header.entriesStart);
                    again:
                        ResTable_entry *entry = 0;
                        if (tablePtr->header.id == lbl_type_id)
                            entry = getEntryFromEntryPool(tablePtr->entryPool, lbl_entry_id);
                        if (tablePtr->header.id == icon_type_id)
                            entry = getEntryFromEntryPool(tablePtr->entryPool, icon_entry_id);

                        if (entry != nullptr)
                        {
                            Res_value *value = getValueFromEntry(entry);
                            if (tablePtr->header.id == lbl_type_id)
                            {
                                label = stringOfValue(value);
                                if (validDValue(label))
                                {
                                    // std::cout << "lbl: " << label << std::endl;
                                    lbl_id = extractDValue(label);
                                    if (lbl_id != -1)
                                    {
                                        if (lbl_id == 0)
                                        {
                                            continue;
                                        }
                                        else
                                        {
                                            lbl_entry_id = lbl_id & 0xFFFF;
                                            if (!search)
                                            {
                                                search = 1;
                                                goto again;
                                            }
                                            continue;
                                        }
                                    }
                                }
                                lbl_found = 1;
                            }
                            if (tablePtr->header.id == icon_type_id)
                            {
                                icon = stringOfValue(value);
                                if (validDValue(icon))
                                {
                                    // std::cout << "ico: " << icon << std::endl;
                                    icon_id = extractDValue(icon);
                                    if (icon_id != -1)
                                    {
                                        if (icon_id == 0)
                                        {
                                            continue;
                                        }
                                        else
                                        {
                                            icon_entry_id = icon_id & 0xFFFF;
                                            if (!search)
                                            {
                                                search = 1;
                                                goto again;
                                            }
                                            continue;
                                        }
                                    }
                                }
                                icon_found = 1;
                            }

                            if (lbl_found && icon_found)
                                break;
                        }
                    }
                    else
                    {
                        reader_.skip(chunkHdr.size);
                    }
                }
            }
        }

    private:
        ResStringPoolPtr parseResStringPool(bool skip, uint64_t &currentsize)
        {
            ResStringPoolPtr pPool = std::make_shared<ResStringPool>();
            reader_.read(reinterpret_cast<uint8_t *>(&pPool->header), sizeof(ResStringPool_header));

            currentsize += pPool->header.header.size;
            uint32_t seek = 0;
            if (skip)
            {
                seek = pPool->header.header.size - sizeof(ResStringPool_header);
                reader_.skip(seek);
                return nullptr;
            }

            if (pPool->header.header.type != RES_STRING_POOL_TYPE)
                return nullptr;

            pPool->pOffsets = std::shared_ptr<uint32_t>(new uint32_t[pPool->header.stringCount], std::default_delete<uint32_t[]>());

            const uint32_t offsetSize = sizeof(uint32_t) * pPool->header.stringCount;
            reader_.read(reinterpret_cast<uint8_t *>(pPool->pOffsets.get()), offsetSize);

            seek = pPool->header.stringsStart - pPool->header.header.headerSize - offsetSize;
            reader_.skip(seek);

            const uint32_t strBuffSize = pPool->header.styleCount > 0 ? pPool->header.stylesStart - pPool->header.stringsStart : pPool->header.header.size - pPool->header.stringsStart;

            pPool->pStrings = std::shared_ptr<byte>(new byte[strBuffSize], std::default_delete<byte[]>());
            reader_.read(reinterpret_cast<uint8_t *>(pPool->pStrings.get()), strBuffSize);

            if (pPool->header.styleCount > 0)
            {
                seek = pPool->header.header.size - pPool->header.stringsStart - strBuffSize;
                reader_.skip(seek);
            }

            return pPool;
        }

        EntryPool parseEntryPool(uint32_t entryCount, uint32_t dataStart, uint32_t dataSize)
        {
            EntryPool pool;
            pool.pOffsets = std::shared_ptr<uint32_t>(new uint32_t[entryCount], std::default_delete<uint32_t[]>());

            const uint32_t offsetSize = sizeof(uint32_t) * entryCount;
            reader_.read(reinterpret_cast<uint8_t *>(pool.pOffsets.get()), offsetSize);

            pool.offsetCount = entryCount;
            pool.dataSize = dataSize;

            uint32_t seek = dataStart - offsetSize;
            if (seek)
                reader_.skip(seek);

            pool.pData = std::shared_ptr<byte>(new byte[pool.dataSize], std::default_delete<byte[]>());
            reader_.read(reinterpret_cast<uint8_t *>(pool.pData.get()), pool.dataSize);

            return pool;
        }

        ResTable_entry *getEntryFromEntryPool(EntryPool pool, uint32_t index)
        {
            if (index >= pool.offsetCount)
                return nullptr;

            uint32_t offset = *(pool.pOffsets.get() + index);
            if (offset == ResTable_type::NO_ENTRY)
                return nullptr;

            return ((ResTable_entry *)(pool.pData.get() + offset));
        }

        Res_value *getValueFromEntry(const ResTable_entry *entry)
        {
            return (Res_value *)(((byte *)entry) + entry->size);
        }

        string stringOfValue(const Res_value *value)
        {
            std::stringstream ss;
            if (value->dataType == Res_value::TYPE_NULL)
                ss << "";
            else if (value->dataType == Res_value::TYPE_STRING)
                ss << getStringFromResStringPool(value->data);
            else if (value->dataType == Res_value::TYPE_FLOAT)
                ss << *(const float *)&value->data;
            else if (value->dataType >= Res_value::TYPE_FIRST_COLOR_INT && value->dataType <= Res_value::TYPE_LAST_COLOR_INT)
                ss << std::hex << std::setw(8) << std::setfill('0') << value->data;
            else if (value->dataType == Res_value::TYPE_INT_BOOLEAN)
                ss << (value->data ? "true" : "false");
            else if (value->dataType >= Res_value::TYPE_FIRST_INT && value->dataType <= Res_value::TYPE_LAST_INT)
                ss << value->data << " or 0x" << std::hex << std::setw(8) << std::setfill('0') << value->data;
            else
            {
                ss << "t=0x" << std::hex << std::setw(2) << std::setfill('0') << (int)value->dataType << " "
                   << "d=0x" << std::hex << std::setw(8) << std::setfill('0') << (int)value->data << " "
                   << "(s=0x" << std::hex << std::setw(4) << std::setfill('0') << (int)value->size << " "
                   << "r=0x" << std::hex << std::setw(2) << std::setfill('0') << (int)value->res0 << ")";
            }

            return ss.str();
        }

        string getStringFromResStringPool(uint32_t index)
        {
            if (index > strPtr_->header.stringCount)
                return "???";
            uint32_t offset = *(strPtr_->pOffsets.get() + index);
            char *str = ((char *)(strPtr_->pStrings.get() + offset + 2));
            return (strPtr_->header.flags & ResStringPool_header::UTF8_FLAG) ? str : toUtf8((char16_t *)str);
        }

    private:
        buffered_stream reader_;
        ResTable_header tablehdr_;
        ResStringPoolPtr strPtr_;
    };
}

bool arsc::read_label_icon(const char *path, std::string &label, std::string &icon)
{
    bool ret = 1;

    uint32_t lbl_id = 0,
             icon_id = 0;

    if (!label.empty())
    {
        if (label.find('/') != string::npos)
            lbl_id = getNumber(label);
        else 
            lbl_id = -1;
    }
    if (!icon.empty())
    {
        if (icon.find('/') != string::npos)
            icon_id = getNumber(icon);
        else
            icon_id = -1;
    }

    if (lbl_id == -1 && icon_id == -1)
        return true;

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

    err = mz_zip_reader_locate_entry(zip, "resources.arsc", 1);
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
        arsc_parser p(bs);
        p.parse(lbl_id, icon_id, label, icon);

        if (validDValue(label))
            label.clear();
        if (validDValue(icon))
            icon.clear();
    }
    catch (std::exception &ex)
    {
        label.clear();
        icon.clear();
        ret = 0;
    }

    return ret;
}