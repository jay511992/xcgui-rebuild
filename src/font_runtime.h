#pragma once

namespace xcgui::fonts {
// Core and independent fonts share one GDI+ startup/notification registration.
// Live fonts retain it across XExit; the last owner releases it.
bool StartCoreRuntime();
void ReleaseCoreRuntime();
}
