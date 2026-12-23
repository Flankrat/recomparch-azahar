// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.
// Changed for RecompArch, December 2026: installable packages, bundles and loading from a console over the network taken out.

#include <algorithm>
#include <memory>
#include <string>
#include "common/file_derived.h"
#include "common/logging/log.h"
#include "common/string_util.h"
#include "common/tar_file.h"
#include "common/zstd_compression.h"
#include "core/core.h"
#include "core/hle/kernel/process.h"
#include "core/loader/3dsx.h"
#include "core/loader/elf.h"
#include "core/loader/ncch.h"

namespace Loader {

FileType IdentifyFile(FileUtil::IOFile& file) {
    FileType type;

#define CHECK_TYPE(loader)                                                                         \
    type = AppLoader_##loader::IdentifyType(&file);                                                \
    if (FileType::Error != type)                                                                   \
        return type;

    CHECK_TYPE(THREEDSX)
    CHECK_TYPE(ELF)
    CHECK_TYPE(NCCH)

#undef CHECK_TYPE

    return FileType::Unknown;
}

FileType IdentifyFile(const std::string& file_name) {
    FileUtil::IOFile file(file_name, "rb");
    if (!file.IsOpen()) {
        LOG_ERROR(Loader, "Failed to load file {}", file_name);
        return FileType::Unknown;
    }

    return IdentifyFile(file);
}

FileType GuessFromExtension(const std::string& extension_) {
    std::string extension = Common::ToLower(extension_);

    if (extension == ".elf" || extension == ".axf")
        return FileType::ELF;

    if (extension == ".cci" || extension == ".bcci" || extension == ".zcci" || extension == ".3ds")
        return FileType::CCI;

    if (extension == ".cxi" || extension == ".app" || extension == ".bcxi" || extension == ".zcxi")
        return FileType::CXI;

    if (extension == ".3dsx" || extension == ".z3dsx")
        return FileType::THREEDSX;

    return FileType::Unknown;
}

const char* GetFileTypeString(FileType type, bool is_compressed, bool is_bundle) {
    switch (type) {
    case FileType::CCI:
        return is_bundle ? "NCSD (B)" : (is_compressed ? "NCSD (Z)" : "NCSD");
    case FileType::CXI:
        return is_bundle ? "NCCH (B)" : (is_compressed ? "NCCH (Z)" : "NCCH");
    case FileType::CIA:
        return is_bundle ? "CIA (B)" : (is_compressed ? "CIA (Z)" : "CIA");
    case FileType::ELF:
        return "ELF";
    case FileType::THREEDSX:
        return is_compressed ? "3DSX (Z)" : "3DSX";
    case FileType::ARTIC:
        return "ARTIC";
    case FileType::Error:
    case FileType::Unknown:
        break;
    }

    return "unknown";
}

/**
 * Get a loader for a file with a specific type
 * @param file The file to load
 * @param type The type of the file
 * @param filename the file name (without path)
 * @param filepath the file full path (with name)
 * @return std::unique_ptr<AppLoader> a pointer to a loader object;  nullptr for unsupported type
 */
static std::unique_ptr<AppLoader> GetFileLoader(Core::System& system, FileUtil::IOFile&& file,
                                                FileType type, const std::string& filename,
                                                const std::string& filepath) {
    switch (type) {

    // 3DSX file format.
    case FileType::THREEDSX:
        return std::make_unique<AppLoader_THREEDSX>(system, std::move(file), filename, filepath);

    // Standard ELF file format.
    case FileType::ELF:
        return std::make_unique<AppLoader_ELF>(system, std::move(file), filename);

    // NCCH/NCSD container formats.
    case FileType::CXI:
    case FileType::CCI:
        return std::make_unique<AppLoader_NCCH>(system, std::move(file), filepath);

    default:
        return nullptr;
    }
}

std::unique_ptr<AppLoader> GetLoader(const std::string& filename) {
    FileUtil::IOFile file(filename, "rb");
    if (!file.IsOpen()) {
        LOG_ERROR(Loader, "Failed to load file {}", filename);
        return nullptr;
    }

    std::string filename_filename, filename_extension;
    Common::SplitPath(filename, nullptr, &filename_filename, &filename_extension);

    FileType type = IdentifyFile(file);
    FileType filename_type = GuessFromExtension(filename_extension);

    if (type != filename_type) {
        LOG_WARNING(Loader, "File {} has a different type than its extension.", filename);

        if (FileType::Unknown == type)
            type = filename_type;
    }

    LOG_DEBUG(Loader, "Loading file {} as {}...", filename, GetFileTypeString(type));

    auto& system = Core::System::GetInstance();
    return GetFileLoader(system, std::move(file), type, filename_filename, filename);
}

Loader::AppLoader::LoaderFileInfo GetLoaderFileInfo(const std::string& filepath) {
    Loader::AppLoader::LoaderFileInfo loader_info{};
    auto loader = Loader::GetLoader(filepath);
    if (loader) {
        loader_info = loader->GetLoaderFileInfo();
        loader_info.default_compress_frame_size = FileUtil::Z3DSWriteIOFile::DEFAULT_FRAME_SIZE;
    }

    return loader_info;
}

ResultStatus CreateBundleFile(const std::string&, const std::string&,
                              const std::vector<std::string>&,
                              std::function<FileUtil::ProgressCallback>&&) {
    return ResultStatus::ErrorNotUsed; // not supported in this copy
}

} // namespace Loader
