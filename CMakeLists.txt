cmake_minimum_required(VERSION 3.10)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Embed only the OPL3 instrument banks Descent uses (components/adlmidi):
# 2 to 5 are the HMI banks of Descent (port/music_tanmatsu.cpp).
idf_build_set_property(ADLMIDI_BANKS "2;3;4;5")
# Descent plays HMP songs, converted to MIDI: no XMI.
idf_build_set_property(ADLMIDI_XMI OFF)
# make build RELEASE=1: leave out the debugging aids (see the Makefile)
if(DXX_RELEASE)
    idf_build_set_property(COMPILE_DEFINITIONS "DXX_RELEASE" APPEND)
endif()
if(DXX_RELEASE_TEST)
    idf_build_set_property(COMPILE_DEFINITIONS "DXX_RELEASE_TEST" APPEND)
endif()
project(application)
