// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.
// Changed for RecompArch, December 2026: written anew: web access answers "not supported".

#include <memory>
#include "common/archives.h"
#include "common/logging/log.h"
#include "core/core.h"
#include "core/hle/ipc_helpers.h"
#include "core/hle/service/http/http_c.h"
#include "core/hle/service/service.h"

namespace Service::HTTP {

class HTTP_C final : public ServiceFramework<HTTP_C> {
public:
    HTTP_C() : ServiceFramework("http:C", 32) {
        static const FunctionInfo functions[] = {
            // clang-format off
            {0x0001, &HTTP_C::NotSupported, "Initialize"},
            {0x0002, &HTTP_C::NotSupported, "CreateContext"},
            {0x0003, &HTTP_C::NotSupported, "CloseContext"},
            {0x0004, &HTTP_C::NotSupported, "CancelConnection"},
            {0x0005, &HTTP_C::NotSupported, "GetRequestState"},
            {0x0006, &HTTP_C::NotSupported, "GetDownloadSizeState"},
            {0x0007, &HTTP_C::NotSupported, "GetRequestError"},
            {0x0008, &HTTP_C::NotSupported, "InitializeConnectionSession"},
            {0x0009, &HTTP_C::NotSupported, "BeginRequest"},
            {0x000A, &HTTP_C::NotSupported, "BeginRequestAsync"},
            {0x000B, &HTTP_C::NotSupported, "ReceiveData"},
            {0x000C, &HTTP_C::NotSupported, "ReceiveDataTimeout"},
            {0x000D, &HTTP_C::NotSupported, "SetProxy"},
            {0x000E, &HTTP_C::NotSupported, "SetProxyDefault"},
            {0x000F, &HTTP_C::NotSupported, "SetBasicAuthorization"},
            {0x0010, &HTTP_C::NotSupported, "SetSocketBufferSize"},
            {0x0011, &HTTP_C::NotSupported, "AddRequestHeader"},
            {0x0012, &HTTP_C::NotSupported, "AddPostDataAscii"},
            {0x0013, &HTTP_C::NotSupported, "AddPostDataBinary"},
            {0x0014, &HTTP_C::NotSupported, "AddPostDataRaw"},
            {0x0015, &HTTP_C::NotSupported, "SetPostDataType"},
            {0x0016, &HTTP_C::NotSupported, "SendPostDataAscii"},
            {0x0017, &HTTP_C::NotSupported, "SendPostDataAsciiTimeout"},
            {0x0018, &HTTP_C::NotSupported, "SendPostDataBinary"},
            {0x0019, &HTTP_C::NotSupported, "SendPostDataBinaryTimeout"},
            {0x001A, &HTTP_C::NotSupported, "SendPostDataRaw"},
            {0x001B, &HTTP_C::NotSupported, "SendPostDataRawTimeout"},
            {0x001C, &HTTP_C::NotSupported, "SetPostDataEncoding"},
            {0x001D, &HTTP_C::NotSupported, "NotifyFinishSendPostData"},
            {0x001E, &HTTP_C::NotSupported, "GetResponseHeader"},
            {0x001F, &HTTP_C::NotSupported, "GetResponseHeaderTimeout"},
            {0x0020, &HTTP_C::NotSupported, "GetResponseData"},
            {0x0021, &HTTP_C::NotSupported, "GetResponseDataTimeout"},
            {0x0022, &HTTP_C::NotSupported, "GetResponseStatusCode"},
            {0x0023, &HTTP_C::NotSupported, "GetResponseStatusCodeTimeout"},
            {0x0024, &HTTP_C::NotSupported, "AddTrustedRootCA"},
            {0x0025, &HTTP_C::NotSupported, "AddDefaultCert"},
            {0x0026, &HTTP_C::NotSupported, "SelectRootCertChain"},
            {0x0027, &HTTP_C::NotSupported, "SetClientCert"},
            {0x0028, &HTTP_C::NotSupported, "SetDefaultClientCert"},
            {0x0029, &HTTP_C::NotSupported, "SetClientCertContext"},
            {0x002A, &HTTP_C::NotSupported, "GetSSLError"},
            {0x002B, &HTTP_C::NotSupported, "SetSSLOpt"},
            {0x002C, &HTTP_C::NotSupported, "SetSSLClearOpt"},
            {0x002D, &HTTP_C::NotSupported, "CreateRootCertChain"},
            {0x002E, &HTTP_C::NotSupported, "DestroyRootCertChain"},
            {0x002F, &HTTP_C::NotSupported, "RootCertChainAddCert"},
            {0x0030, &HTTP_C::NotSupported, "RootCertChainAddDefaultCert"},
            {0x0031, &HTTP_C::NotSupported, "RootCertChainRemoveCert"},
            {0x0032, &HTTP_C::NotSupported, "OpenClientCertContext"},
            {0x0033, &HTTP_C::NotSupported, "OpenDefaultClientCertContext"},
            {0x0034, &HTTP_C::NotSupported, "CloseClientCertContext"},
            {0x0035, &HTTP_C::NotSupported, "SetDefaultProxy"},
            {0x0036, &HTTP_C::NotSupported, "ClearDNSCache"},
            {0x0037, &HTTP_C::NotSupported, "SetKeepAlive"},
            {0x0038, &HTTP_C::NotSupported, "SetPostDataTypeSize"},
            {0x0039, &HTTP_C::NotSupported, "Finalize"},
            // clang-format on
        };
        RegisterHandlers(functions);
    }

private:
    void NotSupported(Kernel::HLERequestContext& ctx) {
        LOG_WARNING(Service_HTTP, "{} is not supported", GetFunctionName(ctx.CommandHeader()));
        IPC::RequestBuilder rb(ctx, 1, 0);
        rb.Push(Result(ErrorDescription::NotImplemented, ErrorModule::HTTP, ErrorSummary::NotSupported,
                       ErrorLevel::Permanent));
    }

    SERVICE_SERIALIZATION_SIMPLE
};

void InstallInterfaces(Core::System& system) {
    auto& service_manager = system.ServiceManager();
    std::make_shared<HTTP_C>()->InstallAsService(service_manager);
}

} // namespace Service::HTTP

BOOST_CLASS_EXPORT_KEY(Service::HTTP::HTTP_C)
SERIALIZE_EXPORT_IMPL(Service::HTTP::HTTP_C)
