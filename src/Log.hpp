#pragma once

#include <string>
#include <vector>
#include <cstdio>
#include <filesystem>
#include <memory>
#include "Record.hpp"

class Log
{
public:
    explicit Log(const std::filesystem::path& path);

    void Append(const Record& record);
    static std::vector<Record> ReadAll(const std::filesystem::path& path);

public:
    static constexpr std::string_view Header = "KVS1";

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