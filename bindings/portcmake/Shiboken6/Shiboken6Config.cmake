# Synthesized for the port profile (see PROVENANCE.md). Minimal stand-in
# for the shiboken6 wheel's Shiboken6Config of the 6.12 era; the 6.7.x
# wheel carries none - on ANY platform (measured at CAR WIN's opening:
# the win_amd64 wheels carry zero .cmake files either, but they DO carry
# MSVC import libs, which is what the WIN32 branch below links against).
if(TARGET Shiboken6::libshiboken)
    return()
endif()

add_library(Shiboken6::libshiboken SHARED IMPORTED)
if(WIN32)
    # Windows names measured from the 6.7.3 win_amd64 shiboken6 wheel:
    # shiboken6/shiboken6.abi3.dll + shiboken6.abi3.lib (no versioned
    # SONAME - the ~= pin is what holds the pairing there, the CAR WIN
    # opening records that as weaker than the Linux SONAME law).
    set_target_properties(Shiboken6::libshiboken PROPERTIES
        IMPORTED_IMPLIB "__SITE_PACKAGES__/shiboken6/shiboken6.abi3.lib"
        IMPORTED_LOCATION "__SITE_PACKAGES__/shiboken6/shiboken6.abi3.dll"
        INTERFACE_INCLUDE_DIRECTORIES "__SITE_PACKAGES__/shiboken6_generator/include"
        INTERFACE_COMPILE_DEFINITIONS "Py_LIMITED_API=0x030a0000"
        INTERFACE_LINK_LIBRARIES "Python::Module"
    )
else()
    set_target_properties(Shiboken6::libshiboken PROPERTIES
        IMPORTED_LOCATION "__SITE_PACKAGES__/shiboken6/libshiboken6.abi3.so.6.7"
        INTERFACE_INCLUDE_DIRECTORIES "__SITE_PACKAGES__/shiboken6_generator/include"
        # The abi3 promise, the way the 6.12 wheel's own config carries it:
        # every TU that links libshiboken compiles against the limited API.
        INTERFACE_COMPILE_DEFINITIONS "Py_LIMITED_API=0x030a0000"
        INTERFACE_LINK_LIBRARIES "Python::Module"
    )
endif()

# What Shiboken6ToolsMacros.cmake reads from the package scope:
set(SHIBOKEN_PYTHON_EXTENSION_SUFFIX ".abi3")
set(SHIBOKEN_PYTHON_INCLUDE_DIRS "__PY_INCLUDE__")
