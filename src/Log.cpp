#include "Log.hpp"

#include <stdexcept>
#include <string_view>
#include <fstream>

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

std::vector<Record> Log::ReadAll(const std::filesystem::path &path)
{
    std::vector<Record> records;

    std::ifstream in(path, std::ios::binary);
    std::string bytes = std::string(std::istreambuf_iterator<char>(in), {});

    if (bytes.empty())
        return records;

    if (bytes.substr(0, Header.size()) != Header)
        throw std::runtime_error("Incorrect file header in file: " + path.string());

    std::size_t pos = Header.size();
    while (pos < bytes.size())
    {
        auto record = DecodeRecord(bytes, pos);
        if (!record)
            break;

        records.push_back(std::move(*record));
    }

    if (pos != bytes.size())
        throw std::runtime_error("Last record is incomplete in file: " + path.string());

    return records;
}
