// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.
// Changed for RecompArch, December 2026: written anew: a small title manager with nothing installed.

#include <algorithm>
#include <cstring>
#include <memory>
#include "common/archives.h"
#include "common/logging/log.h"
#include "core/core.h"
#include "core/file_sys/ncch_container.h"
#include "core/hle/ipc_helpers.h"
#include "core/hle/service/am/am.h"
#include "core/hle/service/fs/fs_user.h"
#include "core/hle/service/service.h"
#include "core/hle/service/sm/sm.h"

namespace Service::AM {
namespace {

constexpr u32 TID_HIGH_UPDATE = 0x0004000E;
constexpr u32 TID_HIGH_DLC = 0x0004008C;

constexpr Result ResultTitleNotFound(ErrorDescription::NotFound, ErrorModule::AM,
                                     ErrorSummary::InvalidState, ErrorLevel::Permanent);
constexpr Result ResultNotSupported(ErrorDescription::NotImplemented, ErrorModule::AM,
                                    ErrorSummary::NotSupported, ErrorLevel::Permanent);
constexpr Result ResultInvalidTID(static_cast<ErrorDescription>(31), ErrorModule::AM,
                                  ErrorSummary::InvalidArgument, ErrorLevel::Usage);
constexpr Result ResultInvalidTIDInList(static_cast<ErrorDescription>(60), ErrorModule::AM,
                                        ErrorSummary::InvalidArgument, ErrorLevel::Usage);

} // Anonymous namespace

std::string GetTitleContentPath(FS::MediaType media_type, u64 tid, std::size_t index, bool update) {
    if (media_type != FS::MediaType::GameCard) {
        return {};
    }
    auto fs_user =
        Core::System::GetInstance().ServiceManager().GetService<FS::FS_USER>("fs:USER");
    return fs_user ? fs_user->GetRegisteredGamecardPath() : std::string{};
}

std::unique_ptr<FileUtil::IOFileBase> GetTitleContent(FS::MediaType media_type, u64 tid,
                                                      std::size_t index, bool update) {
    const std::string path = GetTitleContentPath(media_type, tid, index, update);
    return std::make_unique<FileUtil::IOFile>(path, "rb");
}

FS::MediaType GetTitleMediaType(u64 title_id) {
    constexpr u16 platform_ctr = 0x0004;
    constexpr u16 category_system = 0x0010;
    constexpr u16 category_dlp = 0x0001;
    constexpr u8 variation_system = 0x02;
    const u16 platform = static_cast<u16>(title_id >> 48);
    const u16 category = static_cast<u16>(title_id >> 32);
    const u8 variation = static_cast<u8>(title_id);
    if (platform != platform_ctr || (category & (category_system | category_dlp)) != 0 ||
        (variation & variation_system) != 0) {
        return FS::MediaType::NAND;
    }
    return FS::MediaType::SDMC;
}

u64 GetTitleUpdateId(u64 title_id) {
    // Real services seem to just discard and replace the whole high word.
    return (title_id & 0xFFFFFFFF) | (static_cast<u64>(TID_HIGH_UPDATE) << 32);
}

Result GetTitleInfoFromList(Core::System& system, std::span<const u64> title_id_list,
                            FS::MediaType media_type, std::vector<TitleInfo>& title_info_out) {
    for (const u64 title_id : title_id_list) {
        if (media_type != FS::MediaType::GameCard || system.GetCartridge().empty()) {
            return ResultTitleNotFound;
        }
        FileSys::NCCHContainer card(system.GetCartridge());
        if (card.Load() != Loader::ResultStatus::Success || !card.IsNCSD() ||
            card.exheader_header.arm11_system_local_caps.program_id != title_id) {
            return ResultTitleNotFound;
        }
        u16_le remaster_version;
        std::memcpy(&remaster_version, card.exheader_header.codeset_info.flags.remaster_version,
                    sizeof(remaster_version));
        TitleInfo info{};
        info.tid = title_id;
        info.version = static_cast<u16>(remaster_version << 10);
        info.type = 0x40;
        title_info_out.push_back(info);
    }
    return ResultSuccess;
}

/// All four services of the title manager. Each command that asks what is there gets "nothing"; each that would
/// install, sign, export or name this console gets "not supported".
class AM_Base : public ServiceFramework<AM_Base> {
public:
    AM_Base(Core::System& system_, const char* name) : ServiceFramework(name, 5), system(system_) {
        static const FunctionInfo functions[] = {
            // clang-format off
            {0x0001, &AM_Base::NoneInstalled, "GetNumPrograms"},
            {0x0002, &AM_Base::NoneInstalled, "GetProgramList"},
            {0x0003, &AM_Base::TitleInfos, "GetProgramInfos"},
            {0x0004, &AM_Base::NotFound, "DeleteUserProgram"},
            {0x0005, &AM_Base::NotFound, "GetProductCode"},
            {0x0007, &AM_Base::NotFound, "DeleteTicket"},
            {0x0008, &AM_Base::NoneInstalled, "GetNumTickets"},
            {0x0009, &AM_Base::EmptyListWithBuffer, "GetTicketList"},
            {0x000A, &AM_Base::NotSupported, "GetDeviceID"},
            {0x000B, &AM_Base::NoneInstalled, "GetNumImportTitleContexts"},
            {0x000C, &AM_Base::EmptyListWithBuffer, "GetImportTitleContextList"},
            {0x000D, &AM_Base::NotFound, "GetImportTitleContexts"},
            {0x000E, &AM_Base::NotFound, "DeleteImportTitleContext"},
            {0x000F, &AM_Base::NoneInstalled, "GetNumImportContentContexts"},
            {0x0010, &AM_Base::EmptyListWithBuffer, "GetImportContentContextList"},
            {0x0011, &AM_Base::NotFound, "GetImportContentContexts"},
            {0x0013, &AM_Base::NoneInstalled, "NeedsCleanup"},
            {0x0014, &AM_Base::NothingToDo, "DoCleanup"},
            {0x0019, &AM_Base::DatabaseAvailable, "QueryAvailableTitleDatabase"},
            {0x0021, &AM_Base::EmptyListWithBuffer, "GetPersonalizedTicketInfoList"},
            {0x0023, &AM_Base::NoneInstalled, "GetNumImportTitleContextsFiltered"},
            {0x0024, &AM_Base::EmptyListWithBuffer, "GetImportTitleContextListFiltered"},
            {0x0025, &AM_Base::NoneInstalled, "CheckContentRights"},
            {0x002C, &AM_Base::TitleInfos, "GetProgramInfosIgnorePlatform"},
            {0x002D, &AM_Base::NoneInstalled, "CheckContentRightsIgnorePlatform"},
            {0x0402, &AM_Base::NotSupported, "BeginImportProgram"},
            {0x0403, &AM_Base::NotSupported, "BeginImportProgramTemporarily"},
            {0x0404, &AM_Base::NotSupported, "CancelImportProgram"},
            {0x0405, &AM_Base::NotSupported, "EndImportProgram"},
            {0x0406, &AM_Base::NotSupported, "EndImportProgramWithoutCommit"},
            {0x0407, &AM_Base::NotSupported, "CommitImportPrograms"},
            {0x0408, &AM_Base::NotSupported, "GetProgramInfoFromCia"},
            {0x0409, &AM_Base::NotSupported, "GetSystemMenuDataFromCia"},
            {0x040A, &AM_Base::NotSupported, "GetDependencyListFromCia"},
            {0x040B, &AM_Base::NotSupported, "GetTransferSizeFromCia"},
            {0x040C, &AM_Base::NotSupported, "GetCoreVersionFromCia"},
            {0x040D, &AM_Base::NotSupported, "GetRequiredSizeFromCia"},
            {0x040E, &AM_Base::NotSupported, "CommitImportProgramsAndUpdateFirmwareAuto"},
            {0x0410, &AM_Base::NotFound, "DeleteProgram"},
            {0x0412, &AM_Base::NotSupported, "GetSystemUpdaterMutex"},
            {0x0413, &AM_Base::NotSupported, "GetMetaSizeFromCia"},
            {0x0414, &AM_Base::NotSupported, "GetMetaDataFromCia"},
            {0x0801, &AM_Base::NotSupported, "BeginImportTicket"},
            {0x0803, &AM_Base::NotSupported, "EndImportTicket"},
            {0x0804, &AM_Base::NotSupported, "BeginImportTitle"},
            {0x080A, &AM_Base::NotSupported, "BeginImportTmd"},
            {0x080E, &AM_Base::NotSupported, "BeginImportContent"},
            {0x0816, &AM_Base::NotSupported, "Sign"},
            {0x0818, &AM_Base::NotSupported, "GetDeviceCert"},
            {0x0819, &AM_Base::NotSupported, "ImportCertificates"},
            {0x081A, &AM_Base::NotSupported, "ImportCertificate"},
            {0x0829, &AM_Base::NotSupported, "ExportTicketWrapped"},
            {0x1001, &AM_Base::GetDLCContentInfoCount, "GetDLCContentInfoCount"},
            {0x1002, &AM_Base::FindDLCContentInfos, "FindDLCContentInfos"},
            {0x1003, &AM_Base::ListDLCContentInfos, "ListDLCContentInfos"},
            {0x1004, &AM_Base::NotFound, "DeleteContents"},
            {0x1005, &AM_Base::TitleInfos, "GetDLCTitleInfos"},
            {0x1007, &AM_Base::NoneInstalled, "ListDataTitleTicketInfos"},
            {0x100D, &AM_Base::TitleInfos, "GetPatchTitleInfos"},
            // clang-format on
        };
        RegisterHandlers(functions);
    }

private:
    void Reply(Kernel::HLERequestContext& ctx, Result result) {
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(result);
    }

    void NothingToDo(Kernel::HLERequestContext& ctx) {
        Reply(ctx, ResultSuccess);
    }

    void NotFound(Kernel::HLERequestContext& ctx) {
        Reply(ctx, ResultTitleNotFound);
    }

    void NotSupported(Kernel::HLERequestContext& ctx) {
        LOG_WARNING(Service_AM, "{} is not supported", GetFunctionName(ctx.CommandHeader()));
        Reply(ctx, ResultNotSupported);
    }

    /// Success and a number: no titles, no tickets, no rights to them, nothing to clean up.
    void NoneInstalled(Kernel::HLERequestContext& ctx) {
        IPC::RequestBuilder rb(ctx, 2, 0);
        rb.Push(ResultSuccess);
        rb.Push<u32>(0);
    }

    void DatabaseAvailable(Kernel::HLERequestContext& ctx) {
        IPC::RequestBuilder rb(ctx, 2, 0);
        rb.Push(ResultSuccess);
        rb.Push(true);
    }

    void EmptyListWithBuffer(Kernel::HLERequestContext& ctx) {
        IPC::RequestParser rp(ctx);
        rp.Skip(ctx.CommandHeader().normal_params_size, false);
        auto& buffer = rp.PopMappedBuffer();
        IPC::RequestBuilder rb = rp.MakeBuilder(2, 2);
        rb.Push(ResultSuccess);
        rb.Push<u32>(0);
        rb.PushMappedBuffer(buffer);
    }

    /// GetProgramInfos, GetDLCTitleInfos, GetPatchTitleInfos: medium, count, list of numbers, room for the answer.
    void TitleInfos(Kernel::HLERequestContext& ctx) {
        IPC::RequestParser rp(ctx);
        const auto media_type = static_cast<FS::MediaType>(rp.Pop<u8>());
        const u32 count = rp.Pop<u32>();
        auto& list = rp.PopMappedBuffer();
        auto& out = rp.PopMappedBuffer();
        std::vector<u64> titles(std::min<std::size_t>(count, list.GetSize() / sizeof(u64)));
        list.Read(titles.data(), 0, titles.size() * sizeof(u64));
        std::vector<TitleInfo> infos;
        const Result result = GetTitleInfoFromList(system, titles, media_type, infos);
        if (result.IsSuccess()) {
            out.Write(infos.data(), 0, infos.size() * sizeof(TitleInfo));
        }
        IPC::RequestBuilder rb = rp.MakeBuilder(1, 4);
        rb.Push(result);
        rb.PushMappedBuffer(list);
        rb.PushMappedBuffer(out);
    }

    void GetDLCContentInfoCount(Kernel::HLERequestContext& ctx) {
        IPC::RequestParser rp(ctx);
        rp.Skip(1, false);
        const u64 title_id = rp.Pop<u64>();
        const bool dlc = title_id >> 32 == TID_HIGH_DLC;
        IPC::RequestBuilder rb = rp.MakeBuilder(2, 0);
        rb.Push(dlc ? ResultSuccess : ResultInvalidTID);
        rb.Push<u32>(dlc ? 1 : 0); // Number of content infos plus one
    }

    void FindDLCContentInfos(Kernel::HLERequestContext& ctx) {
        IPC::RequestParser rp(ctx);
        rp.Skip(1, false);
        const u64 title_id = rp.Pop<u64>();
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(title_id >> 32 == TID_HIGH_DLC ? ResultSuccess : ResultInvalidTIDInList);
    }

    void ListDLCContentInfos(Kernel::HLERequestContext& ctx) {
        IPC::RequestParser rp(ctx);
        rp.Skip(2, false);
        const u64 title_id = rp.Pop<u64>();
        IPC::RequestBuilder rb(ctx, 2, 0);
        rb.Push(title_id >> 32 == TID_HIGH_DLC ? ResultSuccess : ResultInvalidTIDInList);
        rb.Push<u32>(0);
    }

    Core::System& system;

    template <class Archive>
    void serialize(Archive& ar, const unsigned int) {
        ar& boost::serialization::base_object<Kernel::SessionRequestHandler>(*this);
    }
    friend class boost::serialization::access;
};

class AM_U final : public AM_Base {
public:
    explicit AM_U(Core::System& system) : AM_Base(system, "am:u") {}

private:
    SERVICE_SERIALIZATION_SIMPLE
};

class AM_SYS final : public AM_Base {
public:
    explicit AM_SYS(Core::System& system) : AM_Base(system, "am:sys") {}

private:
    SERVICE_SERIALIZATION_SIMPLE
};

class AM_NET final : public AM_Base {
public:
    explicit AM_NET(Core::System& system) : AM_Base(system, "am:net") {}

private:
    SERVICE_SERIALIZATION_SIMPLE
};

class AM_APP final : public AM_Base {
public:
    explicit AM_APP(Core::System& system) : AM_Base(system, "am:app") {}

private:
    SERVICE_SERIALIZATION_SIMPLE
};

void InstallInterfaces(Core::System& system) {
    auto& service_manager = system.ServiceManager();
    std::make_shared<AM_U>(system)->InstallAsService(service_manager);
    std::make_shared<AM_SYS>(system)->InstallAsService(service_manager);
    std::make_shared<AM_NET>(system)->InstallAsService(service_manager);
    std::make_shared<AM_APP>(system)->InstallAsService(service_manager);
}

} // namespace Service::AM

SERVICE_CONSTRUCT(Service::AM::AM_U)
SERVICE_CONSTRUCT_IMPL(Service::AM::AM_U)
BOOST_CLASS_EXPORT_KEY(Service::AM::AM_U)
SERIALIZE_EXPORT_IMPL(Service::AM::AM_U)
SERVICE_CONSTRUCT(Service::AM::AM_SYS)
SERVICE_CONSTRUCT_IMPL(Service::AM::AM_SYS)
BOOST_CLASS_EXPORT_KEY(Service::AM::AM_SYS)
SERIALIZE_EXPORT_IMPL(Service::AM::AM_SYS)
SERVICE_CONSTRUCT(Service::AM::AM_NET)
SERVICE_CONSTRUCT_IMPL(Service::AM::AM_NET)
BOOST_CLASS_EXPORT_KEY(Service::AM::AM_NET)
SERIALIZE_EXPORT_IMPL(Service::AM::AM_NET)
SERVICE_CONSTRUCT(Service::AM::AM_APP)
SERVICE_CONSTRUCT_IMPL(Service::AM::AM_APP)
BOOST_CLASS_EXPORT_KEY(Service::AM::AM_APP)
SERIALIZE_EXPORT_IMPL(Service::AM::AM_APP)
