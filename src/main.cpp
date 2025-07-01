#include "axml_parser.hpp"
#include "arsc_parser.hpp"

#include <iostream>

using std::cout;
using std::endl;
using std::string;

/*bool extractFile(const char *path, const char *filename, char **outBuffer, size_t *outSize)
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
} */

bool ends_with(const std::string &str, const std::string &suffix)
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

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "© copyright by crystal ray: all rights reversed." << std::endl;
        std::cerr << "contact me with telegram via @RMA1308." << std::endl;
        return 1;
    }

    int ret = 0;
    try
    {
        bool success = 0;

        string label, icon;
        success = axml::read_label_icon(argv[1], label, icon);
        if (!success)
            throw;

        success = arsc::read_label_icon(argv[1], label, icon);
        if (!success)
            throw;

        if (!label.empty())
            cout << "label: " << label << endl;

        if (ends_with(icon, ".xml"))
        {
            /*string bg_icon, fg_icon;
            success = axml::read_icon_xml(argv[1], icon.data(), bg_icon, fg_icon);
            if (!success)
                throw;

            if (!bg_icon.empty() && !fg_icon.empty())
            {
                success = arsc::read_label_icon(argv[1], bg_icon, fg_icon);
                if (!success)
                    throw;

                if (ends_with(bg_icon, ".png") && !ends_with(fg_icon, ".png"))
                {
                    cout << "bg_icon: " << bg_icon << endl;
                    cout << "fg_icon: " << fg_icon << endl;
                }
            } */
        }
        else
        {
            if (!icon.empty())
                cout << "icon: " << icon << endl;
        }
    }
    catch (...)
    {
        std::cerr << "Error: failed to extract or parse AndroidManifest.xml" << std::endl;
        ret = -1;
    }

    return ret;
}
