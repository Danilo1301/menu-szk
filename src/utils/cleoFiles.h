#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

struct CleoMoveResult
{
    int moved = 0;
    int alreadyExists = 0; // same name in the destination: nothing is overwritten
    int failed = 0;
};

inline bool IsCleoFile(const std::filesystem::path& path)
{
    std::string extension = path.extension().string();

    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return std::tolower(c); });

    return extension == ".csa" || extension == ".csi" || extension == ".fxt";
}

// only looks at the folder itself, not at subfolders
inline std::vector<std::filesystem::path> FindCleoFiles(const std::string& folder)
{
    namespace fs = std::filesystem;

    std::vector<fs::path> result;
    std::error_code error;

    for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
    {
        std::error_code fileError;

        if (it->is_regular_file(fileError) && IsCleoFile(it->path())) result.push_back(it->path());
    }

    return result;
}

inline CleoMoveResult MoveCleoFiles(const std::vector<std::filesystem::path>& files, const std::string& destinationFolder)
{
    namespace fs = std::filesystem;

    CleoMoveResult result;

    std::error_code folderError;
    fs::create_directories(destinationFolder, folderError);

    for (const auto& source : files)
    {
        const fs::path destination = fs::path(destinationFolder) / source.filename();

        std::error_code error;
        const bool exists = fs::exists(destination, error);

        if (error)
        {
            result.failed++;
            continue;
        }

        if (exists)
        {
            result.alreadyExists++;
            continue;
        }

        fs::rename(source, destination, error);

        if (error)
        {
            // rename does not work between different mount points, so copy and then remove
            error.clear();

            if (fs::copy_file(source, destination, error)) fs::remove(source, error);

            if (error)
            {
                // keep the original and get rid of the partial or duplicated copy
                std::error_code cleanupError;
                if (fs::exists(source, cleanupError)) fs::remove(destination, cleanupError);

                result.failed++;
                continue;
            }
        }

        result.moved++;
    }

    return result;
}
