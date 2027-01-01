# Synthesized for the port profile (see PROVENANCE.md). Minimal stand-in
# for the shiboken6 wheel's Shiboken6Config of the 6.12 era; the 6.7.x
# wheel carries none.
if(TARGET Shiboken6::libshiboken)
    return()
endif()

add_library(Shiboken6::libshiboken SHARED IMPORTED)
set_target_properties(Shiboken6::libshiboken PROPERTIES
    IMPORTED_LOCATION "__SITE_PACKAGES__/shiboken6/libshiboken6.abi3.so.6.7"
    INTERFACE_INCLUDE_DIRECTORIES "__SITE_PACKAGES__/shiboken6_generator/include"
    # The abi3 promise, the way the 6.12 wheel's own config carries it:
    # every TU that links libshiboken compiles against the limited API.
    INTERFACE_COMPILE_DEFINITIONS "Py_LIMITED_API=0x030a0000"
    INTERFACE_LINK_LIBRARIES "Python::Module"
)

# What Shiboken6ToolsMacros.cmake reads from the package scope:
set(SHIBOKEN_PYTHON_EXTENSION_SUFFIX ".abi3")
set(SHIBOKEN_PYTHON_INCLUDE_DIRS "__PY_INCLUDE__")
