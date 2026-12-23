# Copyright 2026 RecompArch contributors
# Licensed under GPLv3 or any later version
# Refer to the LICENSE.txt file included.
#
# Only for GenerateSettingKeys: it reads common/setting_keys.h.in from the folder it is called in and writes
# common/setting_keys.h into that folder's build folder. The library itself is described one folder up.
include(${PROJECT_SOURCE_DIR}/CMakeModules/GenerateSettingKeys.cmake)
