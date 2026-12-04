# Copyright (C) 2026 Enos Takanaka. AGPL-3.0-or-later.
# Included after JUCE and the plugin target have been created. No shared runtime library.
include_guard(GLOBAL)
set(VOCALIS_BRANDING_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(vocalis_add_branding target)
 juce_add_binary_data(${target}_BrandResources HEADER_NAME VocalisBrandData.h NAMESPACE VocalisBrandData
  SOURCES "${VOCALIS_BRANDING_SOURCE_DIR}/Fonts/DejaVuSans.ttf"
          "${VOCALIS_BRANDING_SOURCE_DIR}/Fonts/DejaVuSans-Bold.ttf"
          "${VOCALIS_BRANDING_SOURCE_DIR}/Fonts/DejaVuSerif.ttf")
 set_target_properties(${target}_BrandResources PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
 target_include_directories(${target} PUBLIC "${VOCALIS_BRANDING_SOURCE_DIR}")
 target_link_libraries(${target} PUBLIC ${target}_BrandResources)
endfunction()
