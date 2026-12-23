// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.
// Changed for RecompArch, December 2026: written anew: encrypted connections answer "not supported".

#include <memory>
#include <vector>
#include "common/archives.h"
#include "common/digest.h"
#include "common/logging/log.h"
#include "core/core.h"
#include "core/hle/ipc_helpers.h"
#include "core/hle/service/ssl/ssl_c.h"
#include "core/hle/service/service.h"

namespace Service::SSL {

class SSL_C final : public ServiceFramework<SSL_C> {
public:
    SSL_C() : ServiceFramework("ssl:C") {
        static const FunctionInfo functions[] = {
            // clang-format off
            {0x0001, &SSL_C::Initialize, "Initialize"},
            {0x0002, &SSL_C::NotSupported, "CreateContext"},
            {0x0003, &SSL_C::NotSupported, "CreateRootCertChain"},
            {0x0004, &SSL_C::NotSupported, "DestroyRootCertChain"},
            {0x0005, &SSL_C::NotSupported, "AddTrustedRootCA"},
            {0x0006, &SSL_C::NotSupported, "RootCertChainAddDefaultCert"},
            {0x0007, &SSL_C::NotSupported, "RootCertChainRemoveCert"},
            {0x000D, &SSL_C::NotSupported, "OpenClientCertContext"},
            {0x000E, &SSL_C::NotSupported, "OpenDefaultClientCertContext"},
            {0x000F, &SSL_C::NotSupported, "CloseClientCertContext"},
            {0x0011, &SSL_C::GenerateRandomData, "GenerateRandomData"},
            {0x0012, &SSL_C::NotSupported, "InitializeConnectionSession"},
            {0x0013, &SSL_C::NotSupported, "StartConnection"},
            {0x0014, &SSL_C::NotSupported, "StartConnectionGetOut"},
            {0x0015, &SSL_C::NotSupported, "Read"},
            {0x0016, &SSL_C::NotSupported, "ReadPeek"},
            {0x0017, &SSL_C::NotSupported, "Write"},
            {0x0018, &SSL_C::NotSupported, "ContextSetRootCertChain"},
            {0x0019, &SSL_C::NotSupported, "ContextSetClientCert"},
            {0x001B, &SSL_C::NotSupported, "ContextClearOpt"},
            {0x001C, &SSL_C::NotSupported, "ContextGetProtocolCipher"},
            {0x001E, &SSL_C::NotSupported, "DestroyContext"},
            {0x001F, &SSL_C::NotSupported, "ContextInitSharedmem"},
            // clang-format on
        };
        RegisterHandlers(functions);
    }

private:
    void NotSupported(Kernel::HLERequestContext& ctx) {
        LOG_WARNING(Service, "{} is not supported", GetFunctionName(ctx.CommandHeader()));
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(Result(ErrorDescription::NotImplemented, ErrorModule::SSL, ErrorSummary::NotSupported,
                       ErrorLevel::Permanent));
    }

    void Initialize(Kernel::HLERequestContext& ctx) {
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(ResultSuccess);
    }

    void GenerateRandomData(Kernel::HLERequestContext& ctx) {
        IPC::RequestParser rp(ctx);
        const u32 size = rp.Pop<u32>();
        auto& buffer = rp.PopMappedBuffer();
        std::vector<u8> data(std::min<std::size_t>(size, buffer.GetSize()));
        Common::RandomBytes(data);
        buffer.Write(data.data(), 0, data.size());
        IPC::RequestBuilder rb = rp.MakeBuilder(1, 2);
        rb.Push(ResultSuccess);
        rb.PushMappedBuffer(buffer);
    }

    SERVICE_SERIALIZATION_SIMPLE
};

void InstallInterfaces(Core::System& system) {
    auto& service_manager = system.ServiceManager();
    std::make_shared<SSL_C>()->InstallAsService(service_manager);
}

} // namespace Service::SSL

BOOST_CLASS_EXPORT_KEY(Service::SSL::SSL_C)
SERIALIZE_EXPORT_IMPL(Service::SSL::SSL_C)
