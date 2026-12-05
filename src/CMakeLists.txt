# This file was automatically generated for projects
# without default 'CMakeLists.txt' file.

FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)

#idf_component_register(SRCS ${app_sources})
idf_component_register(
    SRCS
        "main.cpp"
        "BaseTask.cpp"
        "StoveControlTask.cpp"
        "KtyEspWrapper.cpp"
        "WebPanel.cpp"
        "WebPanelTask.cpp"
        "oneWire.c"
        "ds18b20.c"
        "kty81.c"
    INCLUDE_DIRS "." "../include"
    EMBED_TXTFILES "index.html"
)