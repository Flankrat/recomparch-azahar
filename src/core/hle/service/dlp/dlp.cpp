// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.
// Changed for RecompArch, December 2026: written anew: Download Play answers "not supported".

#include <memory>
#include "common/archives.h"
#include "common/logging/log.h"
#include "core/core.h"
#include "core/hle/ipc_helpers.h"
#include "core/hle/service/dlp/dlp.h"
#include "core/hle/service/service.h"

namespace Service::DLP {

class DLP_CLNT final : public ServiceFramework<DLP_CLNT> {
public:
    DLP_CLNT() : ServiceFramework("dlp:CLNT", 1) {
        static const FunctionInfo functions[] = {
            // clang-format off
            {0x0001, &DLP_CLNT::NotSupported, "Initialize"},
            {0x0002, &DLP_CLNT::NotSupported, "Finalize"},
            {0x0003, &DLP_CLNT::NotSupported, "GetEventDescription"},
            {0x0004, &DLP_CLNT::NotSupported, "GetChannel"},
            {0x0005, &DLP_CLNT::NotSupported, "StartScan"},
            {0x0006, &DLP_CLNT::NotSupported, "StopScan"},
            {0x0007, &DLP_CLNT::NotSupported, "GetServerInfo"},
            {0x0008, &DLP_CLNT::NotSupported, "GetTitleInfo"},
            {0x0009, &DLP_CLNT::NotSupported, "GetTitleInfoInOrder"},
            {0x000A, &DLP_CLNT::NotSupported, "DeleteScanInfo"},
            {0x000B, &DLP_CLNT::NotSupported, "PrepareForSystemDownload"},
            {0x000C, &DLP_CLNT::NotSupported, "StartSystemDownload"},
            {0x000D, &DLP_CLNT::NotSupported, "StartTitleDownload"},
            {0x000E, &DLP_CLNT::NotSupported, "GetMyStatus"},
            {0x000F, &DLP_CLNT::NotSupported, "GetConnectingNodes"},
            {0x0010, &DLP_CLNT::NotSupported, "GetNodeInfo"},
            {0x0011, &DLP_CLNT::NotSupported, "GetWirelessRebootPassphrase"},
            {0x0012, &DLP_CLNT::NotSupported, "StopSession"},
            {0x0013, &DLP_CLNT::NotSupported, "GetCupVersion"},
            {0x0014, &DLP_CLNT::NotSupported, "GetDupAvailability"},
            // clang-format on
        };
        RegisterHandlers(functions);
    }

private:
    void NotSupported(Kernel::HLERequestContext& ctx) {
        LOG_WARNING(Service_DLP, "{} is not supported", GetFunctionName(ctx.CommandHeader()));
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(Result(ErrorDescription::NotImplemented, ErrorModule::DLP, ErrorSummary::NotSupported,
                       ErrorLevel::Permanent));
    }

    SERVICE_SERIALIZATION_SIMPLE
};

class DLP_FKCL final : public ServiceFramework<DLP_FKCL> {
public:
    DLP_FKCL() : ServiceFramework("dlp:FKCL", 1) {
        static const FunctionInfo functions[] = {
            // clang-format off
            {0x0001, &DLP_FKCL::NotSupported, "Initialize"},
            {0x0002, &DLP_FKCL::NotSupported, "Finalize"},
            {0x0003, &DLP_FKCL::NotSupported, "GetEventDescription"},
            {0x0004, &DLP_FKCL::NotSupported, "GetChannels"},
            {0x0005, &DLP_FKCL::NotSupported, "StartScan"},
            {0x0006, &DLP_FKCL::NotSupported, "StopScan"},
            {0x0007, &DLP_FKCL::NotSupported, "GetServerInfo"},
            {0x0008, &DLP_FKCL::NotSupported, "GetTitleInfo"},
            {0x0009, &DLP_FKCL::NotSupported, "GetTitleInfoInOrder"},
            {0x000A, &DLP_FKCL::NotSupported, "DeleteScanInfo"},
            {0x000B, &DLP_FKCL::NotSupported, "StartFakeSession"},
            {0x000C, &DLP_FKCL::NotSupported, "GetMyStatus"},
            {0x000D, &DLP_FKCL::NotSupported, "GetConnectingNodes"},
            {0x000E, &DLP_FKCL::NotSupported, "GetNodeInfo"},
            {0x000F, &DLP_FKCL::NotSupported, "GetWirelessRebootPassphrase"},
            {0x0010, &DLP_FKCL::NotSupported, "StopSession"},
            {0x0011, &DLP_FKCL::NotSupported, "InitializeWithName"},
            // clang-format on
        };
        RegisterHandlers(functions);
    }

private:
    void NotSupported(Kernel::HLERequestContext& ctx) {
        LOG_WARNING(Service_DLP, "{} is not supported", GetFunctionName(ctx.CommandHeader()));
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(Result(ErrorDescription::NotImplemented, ErrorModule::DLP, ErrorSummary::NotSupported,
                       ErrorLevel::Permanent));
    }

    SERVICE_SERIALIZATION_SIMPLE
};

class DLP_SRVR final : public ServiceFramework<DLP_SRVR> {
public:
    DLP_SRVR() : ServiceFramework("dlp:SRVR", 1) {
        static const FunctionInfo functions[] = {
            // clang-format off
            {0x0001, &DLP_SRVR::NotSupported, "Initialize"},
            {0x0002, &DLP_SRVR::NotSupported, "Finalize"},
            {0x0003, &DLP_SRVR::NotSupported, "GetServerState"},
            {0x0004, &DLP_SRVR::NotSupported, "GetEventDescription"},
            {0x0005, &DLP_SRVR::NotSupported, "StartHosting"},
            {0x0006, &DLP_SRVR::NotSupported, "EndHosting"},
            {0x0007, &DLP_SRVR::NotSupported, "StartDistribution"},
            {0x0008, &DLP_SRVR::NotSupported, "BeginGame"},
            {0x0009, &DLP_SRVR::NotSupported, "AcceptClient"},
            {0x000A, &DLP_SRVR::NotSupported, "DisconnectClient"},
            {0x000B, &DLP_SRVR::NotSupported, "GetConnectingClients"},
            {0x000C, &DLP_SRVR::NotSupported, "GetClientInfo"},
            {0x000D, &DLP_SRVR::NotSupported, "GetClientState"},
            {0x000E, &DLP_SRVR::IsChild, "IsChild"},
            {0x000F, &DLP_SRVR::NotSupported, "InitializeWithName"},
            {0x0010, &DLP_SRVR::NotSupported, "GetDupNoticeNeed"},
            // clang-format on
        };
        RegisterHandlers(functions);
    }

private:
    void NotSupported(Kernel::HLERequestContext& ctx) {
        LOG_WARNING(Service_DLP, "{} is not supported", GetFunctionName(ctx.CommandHeader()));
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(Result(ErrorDescription::NotImplemented, ErrorModule::DLP, ErrorSummary::NotSupported,
                       ErrorLevel::Permanent));
    }

    /// Whether the program was itself sent over by another console. Games ask this when they start.
    void IsChild(Kernel::HLERequestContext& ctx) {
        IPC::RequestBuilder rb(ctx, 2, 0);
        rb.Push(ResultSuccess);
        rb.Push(false);
    }

    SERVICE_SERIALIZATION_SIMPLE
};

void InstallInterfaces(Core::System& system) {
    auto& service_manager = system.ServiceManager();
    std::make_shared<DLP_CLNT>()->InstallAsService(service_manager);
    std::make_shared<DLP_FKCL>()->InstallAsService(service_manager);
    std::make_shared<DLP_SRVR>()->InstallAsService(service_manager);
}

} // namespace Service::DLP

BOOST_CLASS_EXPORT_KEY(Service::DLP::DLP_CLNT)
SERIALIZE_EXPORT_IMPL(Service::DLP::DLP_CLNT)
BOOST_CLASS_EXPORT_KEY(Service::DLP::DLP_FKCL)
SERIALIZE_EXPORT_IMPL(Service::DLP::DLP_FKCL)
BOOST_CLASS_EXPORT_KEY(Service::DLP::DLP_SRVR)
SERIALIZE_EXPORT_IMPL(Service::DLP::DLP_SRVR)
