#include "Log.hpp"

#include <stdexcept>
#include <string_view>
#include <fstream>

#ifdef _WIN32
    #include <io.h>
#else
    #include <unistd.h>
#endif

Log::Log(const std::filesystem::path& path, FlushMode flushMode)
    : m_Failed(false), m_FlushMode(flushMode)
{
    bool isNew = !std::filesystem::exists(path) || std::filesystem::file_size(path) == 0;

    m_File.reset(std::fopen(path.string().c_str(), "ab"));
    if (!m_File)
    {
        throw std::runtime_error("Failed to open file: " + path.string());
    }

    if (isNew)
    {
        std::size_t bytesWritten = std::fwrite(Header.data(), sizeof(char), Header.size(), m_File.get());
        if (bytesWritten != Header.size())
        {
            throw std::runtime_error("Failed to write " + std::string(Header) + " to file: " + path.string());
        }
    }
}

void Log::Append(const Record& record)
{
    if (m_Failed)
    {
        throw std::runtime_error("Failed to append to file, or it failed to save to disk!");
    }

    std::string encoded = EncodeRecord(record);
    std::size_t bytesWritten = std::fwrite(encoded.data(), sizeof(char), encoded.size(), m_File.get());

    if (bytesWritten != encoded.size())
    {
        m_Failed = true;
        throw std::runtime_error("Failed to append to file, or it failed to save to disk!");
    }

    if (m_FlushMode == FlushMode::Always)
    {
        bool success = FlushToDisk(m_File.get());
        if (!success)
        {
            m_Failed = true;
            throw std::runtime_error("Failed to save to disk!");
        }
    }
    else
    {
        bool success = std::fflush(m_File.get()) == 0;
        if (!success)
        {
            m_Failed = true;
            throw std::runtime_error("Failed to flush file!");
        }
    }
}

ReadResult Log::Recover(const std::filesystem::path &path)
{
    std::vector<Record> records;

    std::ifstream in(path, std::ios::binary);
    std::string bytes = std::string(std::istreambuf_iterator<char>(in), {});

    std::size_t pos = Header.size();

    if (bytes.empty())
    {
        return { std::move(records), 0, 0 };
    }

    if (bytes.size() < Header.size())
    {
        if (Header.starts_with(bytes))
        {
            // resize file to the last good record
            in.close();
            std::filesystem::resize_file(path, static_cast<uintmax_t>(0));
            return { std::move(records), 0, bytes.size() };
        }
        else
            throw std::runtime_error("Incorrect header in file: " + path.string());
    }

    if (bytes.substr(0, pos) != Header)
    {
        throw std::runtime_error("Incorrect header in file: " + path.string());
    }
    
    while (true)
    {
        auto decodeResult = DecodeRecord(bytes, pos);
        if (decodeResult.Status != DecodeStatus::Good)
            break;

        records.push_back(std::move(decodeResult.Data));
    }

    in.close();

    // resize file to the last good record
    std::filesystem::resize_file(path, static_cast<uintmax_t>(pos));

    return { std::move(records), pos, bytes.size() - pos };
}

bool Log::FlushToDisk(std::FILE *file)
{
    if (std::fflush(file) != 0) return false; // program -> OS
#ifdef _WIN32
    return _commit(_fileno(file)) == 0; // OS -> disk
#else
    return fsync(fileno(file)) == 0;
#endif
}
