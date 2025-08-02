#ifndef ARSC_PARSER_HPP
#define ARSC_PARSER_HPP

namespace arsc
{
    class arsc_parser
    {
    public:
        arsc_parser()
        {
        }

        void set_buffered_stream(buffered_stream *bs)
        {
            reader_ = bs;
        }

        bool is_valid() 
        {
            return valid_;
        }

        bool parse()
        {
            tablehdr_ = reader_->get<ResTable_header>();
            strPtr_ = std::make_shared<ResStringPool>();
            reader_->read(reinterpret_cast<uint8_t *>(&strPtr_->header), sizeof(ResStringPool_header));
            if (strPtr_->header.header.type != RES_STRING_POOL_TYPE)
                return false;

            strPtr_->pOffsets = std::shared_ptr<uint32_t>(new uint32_t[strPtr_->header.stringCount],
                                                          std::default_delete<uint32_t[]>());
            const uint32_t offsetSize = sizeof(uint32_t) * strPtr_->header.stringCount;
            reader_->read(reinterpret_cast<uint8_t *>(strPtr_->pOffsets.get()), offsetSize);

            uint32_t seek = strPtr_->header.stringsStart - strPtr_->header.header.headerSize - offsetSize;
            reader_->skip(seek);

            const uint32_t strBuffSize = strPtr_->header.styleCount > 0 ? strPtr_->header.stylesStart - strPtr_->header.stringsStart : strPtr_->header.header.size - strPtr_->header.stringsStart;

            strPtr_->pStrings = std::shared_ptr<byte>(new byte[strBuffSize], std::default_delete<byte[]>());
            reader_->read(reinterpret_cast<uint8_t *>(strPtr_->pStrings.get()), strBuffSize);

            if (strPtr_->header.styleCount > 0)
            {
                seek = strPtr_->header.header.size - strPtr_->header.stringsStart - strBuffSize;
                reader_->skip(seek);
            }

            pos_ = reader_->tell();
            valid_ = true;
            
            return true;
        }

        std::string get_value(uint32_t id, bool icon = false)
        {
            bool found = 0;
            std::string result;

            uint8_t pkg_id = id >> 24;
            uint8_t type_id = (id >> 16) & 0xFF;
            uint16_t entry_id = id & 0xFFFF;

            size_t tmp_pos = pos_;
            reader_->seek(tmp_pos);

            uint32_t seek = 0;

            std::map<int, std::string> map;

            for (uint32_t i = 0; i < tablehdr_.packageCount; i++)
            {
                if (found)
                    break;

                PackageResourcePtr resPtr = std::make_shared<PackageResource>();
                reader_->read(reinterpret_cast<uint8_t *>(&resPtr->header), sizeof(ResTable_package));

                if (resPtr->header.id != pkg_id)
                {
                    seek = resPtr->header.header.size - sizeof(ResTable_package);
                    reader_->skip(seek);
                    continue;
                }

                uint64_t totalsize = resPtr->header.header.size;
                uint64_t currentsize = resPtr->header.header.headerSize;

                // no need information from pTypes, so skip it
                resPtr->pTypes = parseResStringPool(true, currentsize);

                // no need information from pKeys, so skip it, if need key string important to unskip
                resPtr->pKeys = parseResStringPool(true, currentsize);

                ResChunk_header chunkHdr = {};
                while (currentsize < totalsize)
                {
                    if (found)
                        break;

                    chunkHdr = reader_->peek<ResChunk_header>();
                    currentsize += chunkHdr.size;

                    if (chunkHdr.type == RES_TABLE_PACKAGE_TYPE)
                        break;
                    else if (chunkHdr.type == RES_TABLE_TYPE_TYPE)
                    {
                        ResTableTypePtr tablePtr = std::make_shared<ResTableType>();
                        reader_->readN(reinterpret_cast<uint8_t *>(&tablePtr->header), sizeof(ResTable_type));

                        // just need label and icon tablePtr
                        if (tablePtr->header.id != type_id)
                        {
                            reader_->skip(chunkHdr.size);
                            continue;
                        }

                        reader_->skip(tablePtr->header.header.headerSize);
                        tablePtr->entryPool = parseEntryPool(tablePtr->header.entryCount,
                                                             tablePtr->header.entriesStart - tablePtr->header.header.headerSize,
                                                             tablePtr->header.header.size - tablePtr->header.entriesStart);
                        ResTable_entry *entry = 0;
                        if (tablePtr->header.id == type_id)
                            entry = getEntryFromEntryPool(tablePtr->entryPool, entry_id);
                        
                        if (entry != nullptr)
                        {
                            Res_value *value = getValueFromEntry(entry);
                            if (tablePtr->header.id == type_id)
                            {
                                if (!icon) 
                                {
                                    result = stringOfValue(value);
                                    found = 1;
                                }
                                else 
                                {
                                    std::string type = tablePtr->header.config.toString();
                                    if (type.find("anydpi") != std::string::npos)
                                        map.insert(std::make_pair(0, stringOfValue(value)));
                                    else if (type.find("xxxhdpi") != std::string::npos)
                                        map.insert(std::make_pair(1, stringOfValue(value)));
                                    else if (type.find("xxhdpi") != std::string::npos)
                                        map.insert(std::make_pair(2, stringOfValue(value)));
                                    else if (type.find("xhdpi") != std::string::npos)
                                        map.insert(std::make_pair(3, stringOfValue(value)));
                                    else if (type.find("hdpi") != std::string::npos)
                                        map.insert(std::make_pair(4, stringOfValue(value)));
                                    else if (type.find("mdpi") != std::string::npos)
                                        map.insert(std::make_pair(5, stringOfValue(value)));
                                    else if (type.find("ldpi") != std::string::npos)
                                        map.insert(std::make_pair(6, stringOfValue(value)));
                                    else
                                        map.insert(std::make_pair(7, stringOfValue(value)));
                                }
                            }

                            if (found)
                                break;
                        }
                    }
                    else
                        reader_->skip(chunkHdr.size);
                }
            }

            if (icon) 
            {
                for (int i = 0; i < 8; i++)
                {
                    if (!map[i].empty())
                        return map[i];
                }
            }
            return result;
        }

    private:
        ResStringPoolPtr parseResStringPool(bool skip, uint64_t &currentsize)
        {
            ResStringPoolPtr pPool = std::make_shared<ResStringPool>();
            reader_->read(reinterpret_cast<uint8_t *>(&pPool->header), sizeof(ResStringPool_header));

            currentsize += pPool->header.header.size;
            uint32_t seek = 0;
            if (skip)
            {
                seek = pPool->header.header.size - sizeof(ResStringPool_header);
                reader_->skip(seek);
                return nullptr;
            }

            if (pPool->header.header.type != RES_STRING_POOL_TYPE)
                return nullptr;

            pPool->pOffsets = std::shared_ptr<uint32_t>(new uint32_t[pPool->header.stringCount], std::default_delete<uint32_t[]>());

            const uint32_t offsetSize = sizeof(uint32_t) * pPool->header.stringCount;
            reader_->read(reinterpret_cast<uint8_t *>(pPool->pOffsets.get()), offsetSize);

            seek = pPool->header.stringsStart - pPool->header.header.headerSize - offsetSize;
            reader_->skip(seek);

            const uint32_t strBuffSize = pPool->header.styleCount > 0 ? pPool->header.stylesStart - pPool->header.stringsStart : pPool->header.header.size - pPool->header.stringsStart;

            pPool->pStrings = std::shared_ptr<byte>(new byte[strBuffSize], std::default_delete<byte[]>());
            reader_->read(reinterpret_cast<uint8_t *>(pPool->pStrings.get()), strBuffSize);

            if (pPool->header.styleCount > 0)
            {
                seek = pPool->header.header.size - pPool->header.stringsStart - strBuffSize;
                reader_->skip(seek);
            }

            return pPool;
        }

        EntryPool parseEntryPool(uint32_t entryCount, uint32_t dataStart, uint32_t dataSize)
        {
            EntryPool pool;
            pool.pOffsets = std::shared_ptr<uint32_t>(new uint32_t[entryCount], std::default_delete<uint32_t[]>());

            const uint32_t offsetSize = sizeof(uint32_t) * entryCount;

            reader_->read(reinterpret_cast<uint8_t *>(pool.pOffsets.get()), offsetSize);

            pool.offsetCount = entryCount;
            pool.dataSize = dataSize;

            uint32_t seek = dataStart - offsetSize;
            if (seek)
                reader_->skip(seek);

            pool.pData = std::shared_ptr<byte>(new byte[pool.dataSize], std::default_delete<byte[]>());
            reader_->read(reinterpret_cast<uint8_t *>(pool.pData.get()), pool.dataSize);

            return pool;
        }

        ResTable_entry *getEntryFromEntryPool(EntryPool pool, uint32_t index)
        {
            if (index >= pool.offsetCount)
                return nullptr;

            uint32_t offset = *(pool.pOffsets.get() + index);
            if (offset == ResTable_type::NO_ENTRY)
                return nullptr;

            if (offset + sizeof(ResTable_entry) > pool.dataSize)
                return nullptr;

            return ((ResTable_entry *)(pool.pData.get() + offset));
        }
    
        Res_value *getValueFromEntry(const ResTable_entry *entry)
        {
            return (Res_value *)(((byte *)entry) + entry->size);
        }

        std::string stringOfValue(const Res_value *value)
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

        std::string getStringFromResStringPool(uint32_t index)
        {
            if (index > strPtr_->header.stringCount)
                return "???";
            uint32_t offset = *(strPtr_->pOffsets.get() + index);
            char *str = ((char *)(strPtr_->pStrings.get() + offset + 2));
            return (strPtr_->header.flags & ResStringPool_header::UTF8_FLAG) ? str : misc::toUtf8((char16_t *)str);
        }
    private:
        buffered_stream *reader_ = nullptr;
        ResTable_header tablehdr_;
        ResStringPoolPtr strPtr_;
        size_t pos_ = 0;
        bool valid_ = 0;
    };

    // bool read_label_icon(const std::string path, std::string &label, std::string &icon);
    // bool read_icon_data(const std::string apk, const std::string path, void **outbuff, size_t *outsize);
}

#endif