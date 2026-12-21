#pragma once

#include <string>
#include <vector>
#include <cstdio>
#include <filesystem>
#include <memory>
#include "Record.hpp"

struct ReadResult
{
    std::vector<Record> Records;
    std::size_t GoodBytes;
    std::size_t DroppedBytes;
};

class Log
{
public:
    explicit Log(const std::filesystem::path& path);

    void Append(const Record& record);
    static ReadResult Recover(const std::filesystem::path& path);

public:
    static constexpr std::string_view Header = "KVS2";

private:
    struct FileCloser
    {
        void operator()(std::FILE* f) const
        {
            std::fclose(f);
        }
    };

    std::unique_ptr<std::FILE, FileCloser> m_File;

};