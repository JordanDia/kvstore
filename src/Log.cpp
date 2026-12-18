#include "Log.hpp"

#include <stdexcept>
#include <string_view>

Log::Log(const std::filesystem::path& path)
{
    bool isNew = !std::filesystem::exists(path) || std::filesystem::file_size(path) == 0;
    
    m_File.reset(std::fopen(path.string().c_str(), "ab"));
    if (!m_File)
    {
        throw std::runtime_error("Failed to open file: " + path.string());
    }

    constexpr std::string_view header = "KVS1";
    if (isNew)
    {
        std::size_t bytesWritten = std::fwrite(header.data(), sizeof(char), header.size(), m_File.get());
        if (bytesWritten != header.size())
        {
            throw std::runtime_error("Failed to write KVS1 to file: " + path.string());
        }
    }
}

void Log::Append(const Record& record)
{
    std::string encoded = EncodeRecord(record);
    std::size_t bytesWritten = std::fwrite(encoded.data(), sizeof(char), encoded.size(), m_File.get());

    if (bytesWritten != encoded.size())
    {
        throw std::runtime_error("Failed to append to file!");
    }
}