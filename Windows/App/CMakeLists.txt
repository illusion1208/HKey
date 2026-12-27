# HKey.exe: tray app + hooks. Built on Windows (MSVC or MinGW/GCC).
# Single version source: /VERSION at repo root.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../../VERSION" HKEY_VERSION_RAW)
string(STRIP "${HKEY_VERSION_RAW}" HKEY_VERSION)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$" _hkey_ver_ok "${HKEY_VERSION}")
if(NOT _hkey_ver_ok)
  message(FATAL_ERROR "Invalid VERSION: '${HKEY_VERSION}' (expected X.Y.Z)")
endif()
set(HKEY_VER_MAJOR ${CMAKE_MATCH_1})
set(HKEY_VER_MINOR ${CMAKE_MATCH_2})
set(HKEY_VER_PATCH ${CMAKE_MATCH_3})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../../VERSION")
message(STATUS "HKey version ${HKEY_VERSION}")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/HKeyVersion.h.in" "${CMAKE_CURRENT_BINARY_DIR}/HKeyVersion.h" @ONLY)

if(MSVC)
  set(HKEY_RC_SRC HKey.rc)
else()
  file(RELATIVE_PATH _hkey_rc_inc "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/HKey_rc.obj
    COMMAND windres -O coff -I . -I "${_hkey_rc_inc}" "${CMAKE_CURRENT_SOURCE_DIR}/HKey.rc" -o "${CMAKE_CURRENT_BINARY_DIR}/HKey_rc.obj"
    DEPENDS
      ${CMAKE_CURRENT_SOURCE_DIR}/HKey.rc
      ${CMAKE_CURRENT_BINARY_DIR}/HKeyVersion.h
      ${CMAKE_CURRENT_SOURCE_DIR}/resource.h
      ${CMAKE_CURRENT_SOURCE_DIR}/HKey.ico
      ${CMAKE_CURRENT_SOURCE_DIR}/HKey.manifest
      ${CMAKE_CURRENT_SOURCE_DIR}/Emoji.json
      ${CMAKE_CURRENT_SOURCE_DIR}/Sounds/SwitchToVietnamese.wav
      ${CMAKE_CURRENT_SOURCE_DIR}/Sounds/SwitchToEnglish.wav
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  )
  set(HKEY_RC_SRC ${CMAKE_CURRENT_BINARY_DIR}/HKey_rc.obj)
endif()

add_executable(hkey WIN32 main.cpp Core.cpp Macro.cpp Prefs.cpp Site.cpp Settings.cpp Emoji.cpp Updater.cpp ${HKEY_RC_SRC})
if(MSVC)
  target_link_options(hkey PRIVATE /MANIFEST:NO)
else()
  target_link_options(hkey PRIVATE -static -static-libgcc -static-libstdc++ -mwindows -municode)
endif()
set_target_properties(hkey PROPERTIES OUTPUT_NAME HKey)
target_include_directories(hkey PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_compile_definitions(hkey PRIVATE UNICODE _UNICODE)
# H7: Ed25519 public key(s) the updater requires on update.txt. Commit them in update_pubkey.txt (one 64-hex key
# per line, '#' comments allowed) or pass -DHKEY_UPDATE_PUBKEY="<hex>[,<backup_hex>]".
# With no key, updates are checked by SHA-256 only.
set(HKEY_UPDATE_PUBKEY "" CACHE STRING "Ed25519 public key(s) (64 hex, ',' or ';'-separated) for signed updates; empty = Windows/App/update_pubkey.txt")
set(_hkey_pubkey_raw "${HKEY_UPDATE_PUBKEY}")
if(_hkey_pubkey_raw STREQUAL "" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/update_pubkey.txt")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/update_pubkey.txt" _hkey_pubkey_raw)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/update_pubkey.txt")
endif()
string(REPLACE "\r\n" "\n" _hkey_pubkey_raw "${_hkey_pubkey_raw}")
string(REPLACE "\r" "\n" _hkey_pubkey_raw "${_hkey_pubkey_raw}")
string(REPLACE "," "\n" _hkey_pubkey_raw "${_hkey_pubkey_raw}")
string(REPLACE ";" "\n" _hkey_pubkey_raw "${_hkey_pubkey_raw}")
string(REPLACE "\n" ";" _hkey_pubkey_lines "${_hkey_pubkey_raw}")
set(_hkey_pubkeys "")
foreach(_line IN LISTS _hkey_pubkey_lines)
  string(STRIP "${_line}" _k)
  if(_k STREQUAL "" OR _k MATCHES "^#")
    continue()
  endif()
  if(NOT _k MATCHES "^[0-9a-fA-F]+$")
    message(FATAL_ERROR "Update public key must be 64 hex characters: '${_k}'")
  endif()
  string(LENGTH "${_k}" _k_len)
  if(NOT _k_len EQUAL 64)
    message(FATAL_ERROR "Update public key must be 64 hex characters: '${_k}'")
  endif()
  list(APPEND _hkey_pubkeys "${_k}")
endforeach()
list(LENGTH _hkey_pubkeys _hkey_pubkey_count)
if(_hkey_pubkey_count GREATER 0)
  string(JOIN "," _hkey_pubkeys_joined ${_hkey_pubkeys})
  target_compile_definitions(hkey PRIVATE HKEY_UPDATE_PUBKEY="${_hkey_pubkeys_joined}")
  message(STATUS "HKey updater: signed updates required (Ed25519, ${_hkey_pubkey_count} key(s))")
else()
  message(STATUS "HKey updater: no update_pubkey.txt, SHA-256 checks only")
endif()

target_link_libraries(hkey PRIVATE hkey_update_manifest vikey_engine user32 shell32 gdi32 advapi32 imm32 psapi ole32 oleaut32 comctl32 comdlg32 gdiplus winhttp winmm d2d1 dwrite dwmapi normaliz wintrust bcrypt)

# Alias vikey target to hkey for compatibility
add_custom_target(vikey DEPENDS hkey)

# Live test runner: a window with an edit control, types through SendInput while HKey runs, reads the text back.
add_executable(hkey_livetest ../Tests/livetest.cpp Prefs.cpp)
if(NOT MSVC)
  target_link_options(hkey_livetest PRIVATE -static -static-libgcc -static-libstdc++ -municode)
endif()
target_include_directories(hkey_livetest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(hkey_livetest PRIVATE vikey_engine user32 advapi32 shell32)
target_compile_definitions(hkey_livetest PRIVATE UNICODE _UNICODE)

# Key timing probe for the terminal delay: prints Backspace -> first new character gaps (run by hand on Windows).
add_executable(hkey_keytiming ../Tests/keytiming.cpp)
if(NOT MSVC)
  target_link_options(hkey_keytiming PRIVATE -static -static-libgcc -static-libstdc++ -municode)
endif()
target_link_libraries(hkey_keytiming PRIVATE user32 gdi32)
target_compile_definitions(hkey_keytiming PRIVATE UNICODE _UNICODE)

# Macro test runner
add_executable(macro_test ../Tests/macro_test.cpp Macro.cpp Prefs.cpp)
if(NOT MSVC)
  target_link_options(macro_test PRIVATE -static -static-libgcc -static-libstdc++ -municode)
endif()
target_include_directories(macro_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(macro_test PRIVATE vikey_engine user32 advapi32 shell32)
target_compile_definitions(macro_test PRIVATE UNICODE _UNICODE)

# Unit test runner
add_executable(unit_test ../Tests/unit_test.cpp Prefs.cpp)
if(NOT MSVC)
  target_link_options(unit_test PRIVATE -static -static-libgcc -static-libstdc++ -municode)
endif()
target_include_directories(unit_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../../Engine)
target_link_libraries(unit_test PRIVATE vikey_engine user32 advapi32 shell32 ole32)
target_compile_definitions(unit_test PRIVATE UNICODE _UNICODE)

set(_hkey_app_warnings
  $<$<CXX_COMPILER_ID:MSVC>:/W3>
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wno-unknown-pragmas -Wno-missing-field-initializers>
)
foreach(_t hkey hkey_livetest macro_test unit_test)
  target_compile_options(${_t} PRIVATE ${_hkey_app_warnings})
endforeach()
