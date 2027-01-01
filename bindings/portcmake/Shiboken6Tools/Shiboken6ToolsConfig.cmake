# Synthesized for the port profile (see PROVENANCE.md).
if(NOT TARGET Shiboken6::shiboken6)
    add_executable(Shiboken6::shiboken6 IMPORTED)
    # The macro reads IMPORTED_LOCATION_RELEASE / _DEBUG explicitly,
    # so set the RELEASE location (the wheel ships one binary).
    set_target_properties(Shiboken6::shiboken6 PROPERTIES
        IMPORTED_CONFIGURATIONS "RELEASE"
        IMPORTED_LOCATION_RELEASE "__SITE_PACKAGES__/shiboken6_generator/shiboken6"
    )
endif()
include("${CMAKE_CURRENT_LIST_DIR}/Shiboken6ToolsMacros.cmake")
