#include <iostream>
#include <vector>

#include "mz_zip_rw.h"

class buffered_stream
{
    void *zip_;
    std::vector<uint8_t> buffer_;
    size_t buf_pos_ = 0;
    size_t buf_fill_ = 0;
    uint64_t total_offset_ = 0;

public:
    buffered_stream(void *zip, size_t buffer_size = 512) : zip_(zip), buffer_(buffer_size)
    {
        refill();
    }

    void refill()
    {
        buf_fill_ = mz_zip_reader_entry_read(zip_, buffer_.data(), buffer_.size());
        buf_pos_ = 0;
        if (buf_fill_ <= 0)
            throw std::runtime_error("EOF or failed to refill stream");
    }

    template <typename T>
    T get()
    {
        if (buf_pos_ + sizeof(T) > buf_fill_)
            refill();
        T val;
        std::memcpy(&val, buffer_.data() + buf_pos_, sizeof(T));
        buf_pos_ += sizeof(T);
        total_offset_ += sizeof(T);
        return val;
    }

    void read(uint8_t *dst, size_t size)
    {
        while (size > 0)
        {
            if (buf_pos_ == buf_fill_)
                refill();
            size_t chunk = std::min(size, buf_fill_ - buf_pos_);
            if (dst)
                std::memcpy(dst, buffer_.data() + buf_pos_, chunk);
            buf_pos_ += chunk;
            total_offset_ += chunk;
            if (dst)
                dst += chunk;
            size -= chunk;
        }
    }

    void skip(int64_t size)
    {
        if (size < 0)
            throw std::invalid_argument("Negative skip not supported");

        uint8_t discard[256];
        while (size > 0)
        {
            size_t chunk = std::min<size_t>(size, sizeof(discard));
            read(discard, chunk);
            size -= chunk;
        }
    }

    bool try_skip(int64_t size)
    {
        try
        {
            skip(size);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    uint64_t tell() const
    {
        return total_offset_;
    }
};