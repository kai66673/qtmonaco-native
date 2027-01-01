# Synthesized for the port profile (see PROVENANCE.md). Note the 6.7.x
# include layout: PySide6/include/QtCore (NOT include/PySide6/QtCore -
# that nesting is a later series' shape; port_pins rewrites the paths in
# bindings/CMakeLists.txt that assume it). The WIN32 branch carries the
# names measured from the 6.7.3 win_amd64 wheel: PySide6/pyside6.abi3.dll
# + .lib (MSVC links the import lib; the DLL resolves at runtime from the
# PySide6 package dir the same way every PySide6 extension works there).
if(TARGET PySide6::pyside6)
    return()
endif()
find_dependency(Qt6 COMPONENTS Core Gui Widgets Network)
add_library(PySide6::pyside6 SHARED IMPORTED)
if(WIN32)
    set_target_properties(PySide6::pyside6 PROPERTIES
        IMPORTED_IMPLIB "__SITE_PACKAGES__/PySide6/pyside6.abi3.lib"
        IMPORTED_LOCATION "__SITE_PACKAGES__/PySide6/pyside6.abi3.dll"
        INTERFACE_INCLUDE_DIRECTORIES "__SITE_PACKAGES__/PySide6/include"
        INTERFACE_LINK_LIBRARIES
            "Shiboken6::libshiboken;Qt6::Core;Qt6::Gui;Qt6::Widgets;Qt6::Network"
    )
else()
    set_target_properties(PySide6::pyside6 PROPERTIES
        IMPORTED_LOCATION "__SITE_PACKAGES__/PySide6/libpyside6.abi3.so.6.7"
        INTERFACE_INCLUDE_DIRECTORIES "__SITE_PACKAGES__/PySide6/include"
        INTERFACE_LINK_LIBRARIES
            "Shiboken6::libshiboken;Qt6::Core;Qt6::Gui;Qt6::Widgets;Qt6::Network"
    )
endif()
set(PYSIDE_TYPESYSTEMS "__SITE_PACKAGES__/PySide6/typesystems")
