# Shared helpers and the platform's serial transport.
if(WIN32)
    set(_nur_transport common/transport_win32.c)
elseif(UNIX)
    set(_nur_transport common/transport_posix.c)
else()
    message(FATAL_ERROR "The samples support Windows (MinGW-w64) and POSIX systems only")
endif()

add_library(nur_sample_common STATIC
    common/sample_common.c
    common/sample_common.h
    common/transport.h
    ${_nur_transport}
)
target_include_directories(nur_sample_common PUBLIC common)
target_link_libraries(nur_sample_common PUBLIC nurmicroapi)
nur_strict_warnings(nur_sample_common)

# nur_add_example(<name> <source>) builds example_<name>.
function(nur_add_example name source)
    add_executable(example_${name} ${source})
    target_link_libraries(example_${name} PRIVATE nur_sample_common)
    nur_strict_warnings(example_${name})
endfunction()

nur_add_example(connect 01_connect/connect.c)
nur_add_example(inventory 02_inventory/inventory.c)
nur_add_example(select 03_select/select.c)
nur_add_example(inventory_read 04_inventory_read/inventory_read.c)
nur_add_example(tag_memory 05_tag_memory/tag_memory.c)
nur_add_example(lock_kill 06_lock_kill/lock_kill.c)
nur_add_example(events 07_events/events.c)
nur_add_example(module_setup 08_module_setup/module_setup.c)
nur_add_example(fw_update 09_fw_update/fw_update.c)
nur_add_example(hid_keyboard 10_hid_keyboard/hid_keyboard.c)
