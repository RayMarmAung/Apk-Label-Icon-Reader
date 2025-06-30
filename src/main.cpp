#include <iostream>
#include <fstream>
#include <vector>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <codecvt>
#include <locale>

#include "mz.h"
#include "mz_strm.h"
#include "mz_strm_buf.h"
#include "mz_strm_mem.h"
#include "mz_strm_os.h"
#include "mz_zip.h"
#include "mz_zip_rw.h"

#include "axml_parser.hpp"
#include "ResourcesType.h"

#include "tinyxml2.h"
#include "BufferedStream.h"

using namespace tinyxml2;
using std::cout;
using std::endl;
using std::hex;
using std::string;
using std::stringstream;
using std::vector;

struct membuf : std::streambuf
{
    membuf(const char *base, std::size_t size)
    {
        char *p = const_cast<char *>(base);
        setg(p, p, p + size);
    }
};
struct imemstream : membuf, std::istream
{
    imemstream(const char *base, std::size_t size)
        : membuf(base, size), std::istream(static_cast<std::streambuf *>(this)) {}
};

uint32_t getNumber(string str)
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

inline static string toUtf8(const std::u16string &str16)
{
    return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>()
        .to_bytes(str16);
}

bool extractFile(const char *path, const char *filename, char **outBuffer, size_t *outSize)
{
    void *stream = mz_stream_os_create();
    if (!stream)
    {
        // cout << "Create stream failed" << endl;
        return false;
    }

    int32_t err = MZ_OK;

    err = mz_stream_os_open(stream, path, MZ_OPEN_MODE_READ);
    if (err != MZ_OK)
    {
        // cout << "Failed to open stream" << endl;
        mz_stream_os_close(stream);
        return false;
    }

    void *handle = mz_zip_create();
    if (!handle)
    {
        // cout << "Create handle failed" << endl;
        mz_stream_os_close(stream);
        return false;
    }

    err = mz_zip_open(handle, stream, MZ_OPEN_MODE_READ);
    if (err != MZ_OK)
    {
        // cout << "Failed to open zip handle" << endl;
        mz_stream_os_close(stream);
        mz_zip_delete(&handle);
        return false;
    }

    err = mz_zip_locate_entry(handle, filename, 0);
    if (err != MZ_OK)
    {
        // cout << "Failed to locate zip entry" << endl;
        mz_stream_os_close(stream);
        mz_zip_close(handle);
        mz_zip_delete(&handle);
        return false;
    }

    mz_zip_file *file_info = 0;
    err = mz_zip_entry_get_info(handle, &file_info);
    if (err != MZ_OK)
    {
        // cout << "Entry get info failed: " << err << endl;
        mz_stream_os_close(stream);
        mz_zip_close(handle);
        mz_zip_delete(&handle);
        return false;
    }

    /*cout << "Filename: " << file_info->filename << endl;
    cout << "Flags: " << file_info->flag << endl;
    cout << "Encrypted: " << (file_info->flag & MZ_ZIP_FLAG_ENCRYPTED? "true" : "false") << endl;
    cout << "Compression method: " << file_info->compression_method << endl;
    cout << "Compressed size: " << file_info->compressed_size << endl;
    cout << "Uncompressed size: " << file_info->uncompressed_size << endl; */

    err = mz_zip_entry_read_open(handle, 0, nullptr);
    if (err != MZ_OK)
    {
        // cout << "Entry read open failed: " << err << endl;
        mz_stream_os_close(stream);
        mz_zip_close(handle);
        mz_zip_delete(&handle);
        return false;
    }

    int64_t uncompressedSize = file_info->uncompressed_size;

    // char* buffer = new char[uncompressedSize];
    std::unique_ptr<char[]> buffer(new char[uncompressedSize]);
    int32_t bytesRead = mz_zip_entry_read(handle, buffer.get(), static_cast<int32_t>(uncompressedSize));
    if (bytesRead != uncompressedSize)
    {
        // cout << "Read entry failed: " << bytesRead << endl;
        mz_zip_close(handle);
        mz_zip_delete(&handle);
        mz_stream_os_close(stream);
        mz_stream_os_delete(&stream);

        return false;
    }

    *outBuffer = buffer.release();
    *outSize = static_cast<size_t>(uncompressedSize);

    mz_zip_close(handle);
    mz_zip_delete(&handle);
    mz_stream_os_close(stream);
    mz_stream_os_delete(&stream);

    return true;
}

ResStringPoolPtr parseResStringPool(buffered_stream &bs, bool skip, uint64_t &currentsize)
{
    ResStringPoolPtr pPool = std::make_shared<ResStringPool>();
    bs.read(reinterpret_cast<uint8_t *>(&pPool->header), sizeof(ResStringPool_header));

    currentsize += pPool->header.header.size;
    uint32_t seek = 0;
    if (skip)
    {
        seek = pPool->header.header.size - sizeof(ResStringPool_header);
        bs.skip(seek);
        return nullptr;
    }

    if (pPool->header.header.type != RES_STRING_POOL_TYPE)
        return nullptr;

    pPool->pOffsets = std::shared_ptr<uint32_t>(new uint32_t[pPool->header.stringCount], std::default_delete<uint32_t[]>());

    const uint32_t offsetSize = sizeof(uint32_t) * pPool->header.stringCount;
    bs.read(reinterpret_cast<uint8_t *>(pPool->pOffsets.get()), offsetSize);

    seek = pPool->header.stringsStart - pPool->header.header.headerSize - offsetSize;
    bs.skip(seek);

    const uint32_t strBuffSize = pPool->header.styleCount > 0 ? pPool->header.stylesStart - pPool->header.stringsStart : pPool->header.header.size - pPool->header.stringsStart;

    pPool->pStrings = std::shared_ptr<byte>(new byte[strBuffSize], std::default_delete<byte[]>());
    bs.read(reinterpret_cast<uint8_t *>(pPool->pStrings.get()), strBuffSize);

    if (pPool->header.styleCount > 0)
    {
        seek = pPool->header.header.size - pPool->header.stringsStart - strBuffSize;
        bs.skip(seek);
    }

    return pPool;
}

EntryPool parseEntryPool(buffered_stream &bs, uint32_t entryCount, uint32_t dataStart, uint32_t dataSize)
{
    EntryPool pool;
    pool.pOffsets = std::shared_ptr<uint32_t>(new uint32_t[entryCount], std::default_delete<uint32_t[]>());

    const uint32_t offsetSize = sizeof(uint32_t) * entryCount;
    bs.read(reinterpret_cast<uint8_t *>(pool.pOffsets.get()), offsetSize);

    pool.offsetCount = entryCount;
    pool.dataSize = dataSize;

    uint32_t seek = dataStart - offsetSize;
    if (seek)
        bs.skip(seek);

    pool.pData = std::shared_ptr<byte>(new byte[pool.dataSize], std::default_delete<byte[]>());
    bs.read(reinterpret_cast<uint8_t *>(pool.pData.get()), pool.dataSize);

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

string getStringFromResStringPool(ResStringPoolPtr pPool, uint32_t index)
{
    if (index > pPool->header.stringCount)
        return "???";
    uint32_t offset = *(pPool->pOffsets.get() + index);
    char *str = ((char *)(pPool->pStrings.get() + offset + 2));
    return (pPool->header.flags & ResStringPool_header::UTF8_FLAG) ? str : toUtf8((char16_t *)str);
}
string stringOfValue(ResStringPoolPtr pPool, const Res_value *value)
{
    stringstream ss;
    if (value->dataType == Res_value::TYPE_NULL)
        ss << "";
    else if (value->dataType == Res_value::TYPE_STRING)
        ss << getStringFromResStringPool(pPool, value->data);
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

bool extractRES(const char *path, string &label, string &icon)
{
    bool lbl_found = 0,
         icon_found = 0;

    uint32_t lbl_id = 0;
    uint8_t lbl_pkg_id = 0xFF;
    uint8_t lbl_type_id = 0xFF;
    uint16_t lbl_entry_id = 0xFFFF;

    if (!label.empty() && label.find('/') != string::npos)
    {
        lbl_id = getNumber(label);
        lbl_pkg_id = lbl_id >> 24;
        lbl_type_id = (lbl_id >> 16) & 0xFF;
        lbl_entry_id = lbl_id & 0xFFFF;
        label.clear();
    }
    else
    {
        lbl_found = 1;
    }

    uint32_t icon_id = 0;
    uint8_t icon_pkg_id = 0xFF;
    uint8_t icon_type_id = 0xFF;
    uint16_t icon_entry_id = 0xFFFF;
    if (!icon.empty() && icon.find('/') != string::npos)
    {
        icon_id = getNumber(icon);
        icon_pkg_id = icon_id >> 24;
        icon_type_id = (icon_id >> 16) & 0xFF;
        icon_entry_id = icon_id & 0xFFFF;
        icon.clear();
    }
    else 
    {
        icon_found = 1;
    }
    
    void *zip = mz_zip_reader_create();
    if (!zip)
    {
        // cout << "Failed to create zip reader";
        return false;
    }

    int32_t err = MZ_OK;

    err = mz_zip_reader_open_file(zip, path);
    if (err != MZ_OK)
    {
        // cout << "Failed to open zip reader";
        mz_zip_reader_delete(&zip);
        return false;
    }

    err = mz_zip_reader_locate_entry(zip, "resources.arsc", 1);
    if (err != MZ_OK)
    {
        // cout << "Failed to locate resources in zip";
        mz_zip_reader_close(zip);
        mz_zip_reader_delete(&zip);
        return false;
    }

    err = mz_zip_reader_entry_open(zip);
    if (err != MZ_OK)
    {
        // cout << "Failed to open resource zip entry";
        mz_zip_reader_close(zip);
        mz_zip_reader_delete(&zip);
        return false;
    }

    try
    {
        buffered_stream bs(zip);
        ResTable_header tableHdr = bs.get<ResTable_header>();

        ResStringPoolPtr strPtr = std::make_shared<ResStringPool>();
        bs.read(reinterpret_cast<uint8_t *>(&strPtr->header), sizeof(ResStringPool_header));
        if (strPtr->header.header.type != RES_STRING_POOL_TYPE)
        {
            // cout << "String pool header type is not RES_STRING_POOL_TYPE" << endl;
            throw;
        }

        strPtr->pOffsets = std::shared_ptr<uint32_t>(new uint32_t[strPtr->header.stringCount], std::default_delete<uint32_t[]>());
        const uint32_t offsetSize = sizeof(uint32_t) * strPtr->header.stringCount;
        bs.read(reinterpret_cast<uint8_t *>(strPtr->pOffsets.get()), offsetSize);

        uint32_t seek = strPtr->header.stringsStart - strPtr->header.header.headerSize - offsetSize;
        bs.skip(seek);

        const uint32_t strBuffSize = strPtr->header.styleCount > 0 ? strPtr->header.stylesStart - strPtr->header.stringsStart : strPtr->header.header.size - strPtr->header.stringsStart;

        strPtr->pStrings = std::shared_ptr<byte>(new byte[strBuffSize], std::default_delete<byte[]>());
        bs.read(reinterpret_cast<uint8_t *>(strPtr->pStrings.get()), strBuffSize);

        if (strPtr->header.styleCount > 0)
        {
            seek = strPtr->header.header.size - strPtr->header.stringsStart - strBuffSize;
            bs.skip(seek);
        }

        for (uint32_t i = 0; i < tableHdr.packageCount; i++)
        {
            PackageResourcePtr resPtr = std::make_shared<PackageResource>();
            bs.read(reinterpret_cast<uint8_t *>(&resPtr->header), sizeof(ResTable_package));

            if (resPtr->header.id != lbl_pkg_id && resPtr->header.id != icon_pkg_id)
            {
                seek = resPtr->header.header.size - sizeof(ResTable_package);
                bs.skip(seek);
                continue;
            }

            uint64_t totalsize = resPtr->header.header.size;
            uint64_t currentsize = resPtr->header.header.headerSize;

            resPtr->pTypes = parseResStringPool(bs, true, currentsize);
            resPtr->pKeys = parseResStringPool(bs, true, currentsize);

            ResChunk_header chunkHdr{};
            while (currentsize < totalsize)
            {
                if (lbl_found && icon_found)
                    break;

                bs.read(reinterpret_cast<uint8_t *>(&chunkHdr), sizeof(chunkHdr));
                currentsize += chunkHdr.size;

                if (chunkHdr.type == RES_TABLE_PACKAGE_TYPE)
                {
                    break;
                }
                else if (chunkHdr.type == RES_TABLE_TYPE_TYPE)
                {
                    // because zip reader has no backward compatible seek
                    ResTableTypePtr tablePtr = std::make_shared<ResTableType>();
                    uint8_t tmpbuff[sizeof(ResTable_type)] = {0};
                    {
                        memcpy(tmpbuff, &chunkHdr, sizeof(chunkHdr));
                        bs.read(reinterpret_cast<uint8_t *>(tmpbuff + sizeof(chunkHdr)), sizeof(ResTable_type) - sizeof(chunkHdr));
                        memcpy(&tablePtr->header, tmpbuff, sizeof(ResTable_type));
                    }

                    // just need label and icon tablePtr
                    if (tablePtr->header.id != lbl_type_id && tablePtr->header.id != icon_type_id)
                    {
                        seek = chunkHdr.size - sizeof(ResTable_type);
                        bs.skip(seek);
                        continue;
                    }

                    // skip if label is already found
                    if (tablePtr->header.id == lbl_type_id && lbl_found)
                    {
                        seek = chunkHdr.size - sizeof(ResTable_type);
                        bs.skip(seek);
                        continue;
                    }

                    // skip if icon is already found
                    if (tablePtr->header.id == icon_type_id && icon_found)
                    {
                        seek = chunkHdr.size - sizeof(ResTable_type);
                        bs.skip(seek);
                        continue;
                    }

                    seek = tablePtr->header.header.headerSize - sizeof(ResTable_type);
                    bs.skip(seek);

                    tablePtr->entryPool = parseEntryPool(bs, tablePtr->header.entryCount,
                                                         tablePtr->header.entriesStart - tablePtr->header.header.headerSize,
                                                         tablePtr->header.header.size - tablePtr->header.entriesStart);

                    ResTable_entry *entry = 0;
                    if (tablePtr->header.id == lbl_type_id)
                        entry = getEntryFromEntryPool(tablePtr->entryPool, lbl_entry_id);
                    else
                        entry = getEntryFromEntryPool(tablePtr->entryPool, icon_entry_id);

                    if (entry != nullptr)
                    {
                        Res_value *value = getValueFromEntry(entry);
                        if (tablePtr->header.id == lbl_type_id)
                        {
                            label = stringOfValue(strPtr, value);
                            lbl_found = 1;
                        }
                        else if (tablePtr->header.id == icon_type_id)
                        {
                            icon = stringOfValue(strPtr, value);
                            icon_found = 1;
                        }

                        if (lbl_found && icon_found)
                            break;
                    }
                }
                else
                {
                    seek = chunkHdr.size - sizeof(chunkHdr);
                    bs.skip(seek);
                }
            }
        }
    }
    catch (...)
    {
        return false;
    }

    mz_zip_reader_entry_close(zip);
    mz_zip_reader_close(zip);
    mz_zip_reader_delete(&zip);

    return true;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "© copyright by crystal ray: all rights reversed." << std::endl;
        std::cerr << "contact me with telegram via @RMA1308." << std::endl;
        return 1;
    }

    char *data = nullptr;
    size_t size = 0;

    int ret = 0;
    try
    {
        bool success = 0;

        success = extractFile(argv[1], "AndroidManifest.xml", &data, &size);
        if (!success)
            throw;

        string label, icon;
        success = jitana::read_label_icon(data, size, label, icon);
        if (!success)
            throw;

        /*string label_ = label;
        string icon_ = icon;

        cout << "Label: " << label << endl;
        cout << "Icon: " << icon << endl; */

        if (label.find('/') != string::npos || icon.find('/') != string::npos)
        {
            success = extractRES(argv[1], label, icon);
            if (!success)
                throw;
        }

        cout << "label: " << label << endl;
        cout << "icon: " << icon << endl;
    }
    catch (...)
    {
        std::cerr << "Error: failed to extract or parse AndroidManifest.xml" << std::endl;
        ret = -1;
    }

    if (data)
    {
        delete[] data;
        data = nullptr;
    }

    return ret;
}
