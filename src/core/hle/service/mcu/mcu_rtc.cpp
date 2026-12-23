// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.
// Changed for RecompArch, December 2026: the notification light is left out. Every pattern is taken and has "finished" at once.

#include "common/archives.h"
#include "core/core.h"
#include "core/hle/ipc_helpers.h"
#include "core/hle/service/mcu/mcu.h"
#include "core/hle/service/mcu/mcu_rtc.h"

SERVICE_CONSTRUCT_IMPL(Service::MCU::RTC)
SERIALIZE_EXPORT_IMPL(Service::MCU::RTC)

namespace Service::MCU {

RTC::RTC(Core::System& _system) : ServiceFramework("mcu::RTC", 1), system(_system) {
    static const FunctionInfo functions[] = {
        // clang-format off
        {0x003B, &RTC::SetInfoLEDPattern, "SetInfoLEDPattern"},
        {0x003C, &RTC::SetInfoLEDPatternHeader, "SetInfoLEDPattern"},
        {0x003D, &RTC::GetInfoLEDStatus, "SetInfoLEDPattern"},
        {0x0042, &RTC::SetBatteryEmptyLEDPattern, "SetBatteryEmptyLEDPattern"},
        // clang-format on
    };
    RegisterHandlers(functions);

}

RTC::~RTC() {}

void RTC::UpdateInfoLEDPattern(const InfoLedPattern&) {}

void RTC::UpdateInfoLEDHeader(const InfoLedPattern::Header&) {}

void RTC::UpdateInfoLEDEmptyBatteryPattern(u32) {}

bool RTC::GetInfoLEDStatusFinished() {
    return true;
}

std::shared_ptr<RTC> RTC::GetService(Core::System& system) {
    return system.ServiceManager().GetService<RTC>("mcu::RTC");
}

void RTC::SetInfoLEDPattern(Kernel::HLERequestContext& ctx) {
    IPC::RequestParser rp(ctx);
    auto pat = rp.PopRaw<InfoLedPattern>();

    UpdateInfoLEDPattern(pat);

    IPC::RequestBuilder rb = rp.MakeBuilder(1, 0);
    rb.Push(ResultSuccess);
}

void RTC::SetInfoLEDPatternHeader(Kernel::HLERequestContext& ctx) {
    IPC::RequestParser rp(ctx);
    auto head = rp.PopRaw<InfoLedPattern::Header>();

    UpdateInfoLEDHeader(head);

    IPC::RequestBuilder rb = rp.MakeBuilder(1, 0);
    rb.Push(ResultSuccess);
}

void RTC::GetInfoLEDStatus(Kernel::HLERequestContext& ctx) {
    IPC::RequestParser rp(ctx);

    IPC::RequestBuilder rb = rp.MakeBuilder(2, 0);
    rb.Push(ResultSuccess);
    rb.Push(static_cast<u8>(GetInfoLEDStatusFinished()));
}

void RTC::SetBatteryEmptyLEDPattern(Kernel::HLERequestContext& ctx) {
    IPC::RequestParser rp(ctx);
    u32 pattern = rp.Pop<u32>();

    UpdateInfoLEDEmptyBatteryPattern(pattern);

    IPC::RequestBuilder rb = rp.MakeBuilder(1, 0);
    rb.Push(ResultSuccess);
}

template <class Archive>
void RTC::serialize(Archive& ar, const unsigned int) {
    DEBUG_SERIALIZATION_POINT;
    ar& boost::serialization::base_object<Kernel::SessionRequestHandler>(*this);
}

} // namespace Service::MCU
