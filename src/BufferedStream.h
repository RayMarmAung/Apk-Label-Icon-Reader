#include <iostream>
#include <vector>

#include "mz.h"
#include "mz_strm.h"
#include "mz_strm_buf.h"
#include "mz_strm_mem.h"
#include "mz_strm_os.h"
#include "mz_zip.h"
#include "mz_zip_rw.h"

class buffered_stream
{
public:
    buffered_stream() 
    {

    }
    
    buffered_stream(void *zip, size_t buffer_size = 4096)
        : zip_(zip), buf_len_(buffer_size), buf_pos_(0)
    {
        if (zip != nullptr)
        {
            mz_zip_file *info = 0;
            int32_t err = mz_zip_reader_entry_get_info(zip_, &info);
            if (err != MZ_OK || info == nullptr)
                total_ = 0;
            total_ = info->uncompressed_size;
            buffer_.resize(total_);
        }
    }

    void set_zip(void *zip) 
    {
        if (zip != nullptr) 
        {
            zip_ = zip;
            buf_len_ = 4096;
            buf_pos_ = 0;

            mz_zip_file *info = 0;
            int32_t err = mz_zip_reader_entry_get_info(zip_, &info);
            if (err != MZ_OK || info == nullptr)
                total_ = 0;
            total_ = info->uncompressed_size;
            buffer_.resize(total_);
        }
    }

    // current pos moved
    template <typename T>
    T get()
    {
        ensure(sizeof(T));
        refill(sizeof(T));
        T val;
        std::memcpy(&val, buffer_.data() + buf_pos_, sizeof(T));
        buf_pos_ += sizeof(T);

        return val;
    }

    // current pos not moved
    template <typename T>
    T peek()
    {
        ensure(sizeof(T));
        refill(sizeof(T));
        T val;
        std::memcpy(&val, buffer_.data() + buf_pos_, sizeof(T));

        return val;
    }

    // move_head from beginning
    void seek(size_t pos = 0)
    {
        buf_pos_ = 0;
        ensure(pos);
        refill(pos);
        buf_pos_ = pos;
    }

    // move_head_forward from current postion, negative value accept
    void skip(int offset)
    {
        if (buf_pos_ + offset < 0)
            throw std::runtime_error("Invalid offset");

        if (offset <= 0)
        {
            buf_pos_ += offset;
        }
        else
        {
            ensure(offset);
            refill(offset);
            buf_pos_ += offset;
        }
    }

    // current pos moved
    void read(uint8_t *dst, size_t size)
    {
        if (total_ == 0)
            throw std::runtime_error("Invalid size");

        refill(size);

        if (dst)
            std::memcpy(dst, buffer_.data() + buf_pos_, size);

        buf_pos_ += size;
    }

    // current pos not moved
    void readN(uint8_t *dst, size_t size)
    {
        if (total_ == 0)
            throw std::runtime_error("Invalid size");

        refill(size);

        if (dst)
            std::memcpy(dst, buffer_.data() + buf_pos_, size);
    }

    uint32_t get_uleb128()
    {
        uint32_t decoded = 0;
        for (int i = 0; i < 5; i++)
        {
            const uint8_t byte_read = get<uint8_t>();
            decoded |= (byte_read & 0x7f) << (7 * i);
            if (!(byte_read & 0x80))
                break;
        }

        return decoded;
    }

    int32_t get_sleb128()
    {
        uint32_t decoded = 0;

        for (int i = 0; i < 5; ++i)
        {
            const uint8_t byte_read = get<uint8_t>();
            decoded |= (byte_read & 0x7f) << (7 * i);

            if (!(byte_read & 0x80))
            {
                if (byte_read & 0x40)
                {
                    for (++i; i < 5; ++i)
                    {
                        decoded |= 0x7f << (7 * i);
                    }
                }
                break;
            }
        }

        return int32_t(decoded);
    }

    uint32_t get_uleb128p1()
    {
        return get_uleb128() - 1;
    }

    const char *get_c_str()
    {
        str_buf_.clear();
        while (true)
        {
            ensure(1);
            refill(1);
            char c = buffer_[buf_pos_++];
            if (c == '\0')
            {
                str_buf_.push_back('\0');
                break;
            }
            str_buf_.push_back(c);
        }
        return str_buf_.data();
    }

    bool get_array(uint8_t *array, size_t length)
    {
        for (size_t i = 0; i < length; ++i)
        {
            array[i] = get<uint8_t>();
        }

        return true;
    }

    size_t size() const
    {
        return total_;
    }

    size_t tell() const
    {
        return buf_pos_;
    }

private:
    void *zip_;
    std::vector<uint8_t> buffer_;
    size_t buf_len_ = 0;
    size_t buf_pos_ = 0;
    size_t total_ = 0;
    size_t total_read_ = 0;
    std::vector<char> str_buf_;

    void refill(size_t n)
    {
        while (buf_pos_ + n > total_read_)
        {
            if (buffer_.size() < total_read_ + buf_len_)
                buffer_.resize(total_read_ + buf_len_);

            size_t read = mz_zip_reader_entry_read(zip_, buffer_.data() + total_read_, buf_len_);
            if (read <= 0)
                throw std::runtime_error("EOF or failed to refill stream");

            total_read_ += read;
        }
    }

    void ensure(size_t n)
    {
        if (total_ == 0)
            throw std::runtime_error("Invalid size");

        if (buf_pos_ + n > total_)
            throw std::runtime_error("Invalid offset");
    }
};
