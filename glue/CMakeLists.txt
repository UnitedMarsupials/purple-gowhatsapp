set(TARGET_NAME whatsmeow)
add_library(${TARGET_NAME} SHARED 
    "gowhatsapp.h"
    "init.c"
    "login.c"
    "qrcode.c"
    "bridge.c"
    "../bridge.c" # this needs to be compiled again since go's c-archive mode does not include the C object
    "../bridge.h"
    "process_message.c"
    "display_message.c"
    "groups.c"
    "blist.c"
    "send_message.c"
    "handle_attachment.c"
    "pidgin_progress.c"
    "pidgin_progress.h"
    "send_file.c"
    "presence.c"
    "options.c"
    "receipt.c"
    "history.c"
    "pixbuf.c"
    "pixbuf.h"
    "commands.c"
    "media.c"
    "account_removal.c"
    "pidgin_ui.c"
    "pidgin_ui.h"
    "message_store.c"
    "edit.c"
    "forward.c"
    "invite.c"
    "invite.h"
    "invitee_chooser.c"
    "invitee_chooser.h"
    "pidgin_edit.c"
    "pidgin_poll.c"
    "pidgin_edit.h"
    "info.c"
    "log_time.c"
    "log_time.h"
    "log_wipe.c"
    "log_wipe.h"
    "message_versions.c"
    "message_versions.h"
    "blocking.c"
    "pidgin_paste.c"
    "pidgin_paste.h"
    "wa_links.c"
    "pidgin_check_items.c"
    "pidgin_check_items.h"
    "pidgin_tab_menu.c"
    "pidgin_tab_menu.h"
    "member_mute.c"
    "member_mute.h"
    "pidgin_member_menu.c"
    "pidgin_member_menu.h"
    "pidgin_tray.c"
    "pidgin_tray.h"
    "pidgin_reply.c"
    "pidgin_reply.h"
    "pidgin_jump.c"
    "pidgin_jump.h"
    "poll.c"
    "poll.h"
    "poll_draft.c"
    "poll_draft.h"
    "pidgin_poll_window.c"
    "pidgin_poll_window.h"
)
add_dependencies(${TARGET_NAME} libwhatsmeow)

target_compile_definitions(${TARGET_NAME} PRIVATE PLUGIN_VERSION=${VERSION})

# Pidgin's headers, for writing pictures over their stand-ins and edits over their messages in its conversation window.
# Pidgin and GTK are not linked against: their functions are looked up at run time.
if (${PKG_CONFIG_FOUND})
    pkg_check_modules(PIDGIN pidgin)
endif()
if (PIDGIN_FOUND)
    target_compile_definitions(${TARGET_NAME} PRIVATE GOWHATSAPP_PIDGIN_UI)
    target_include_directories(${TARGET_NAME} PRIVATE ${PIDGIN_INCLUDE_DIRS})
    # GLib's D-Bus, for the screen lockers: Pidgin has it loaded, but macOS wants it when linking
    pkg_check_modules(GIO REQUIRED gio-2.0)
    target_link_directories(${TARGET_NAME} PRIVATE ${GIO_LIBRARY_DIRS})
    target_link_libraries(${TARGET_NAME} PRIVATE ${GIO_LIBRARIES})
else()
    message(STATUS "Pidgin's headers not found: media are shown as before, and edits as notices.")
endif()
target_include_directories(${TARGET_NAME} PRIVATE ${GO_WHATSAPP_INCLUDE_DIRS} ${PURPLE_INCLUDE_DIRS} ${PIXBUF_INCLUDE_DIRS} ${OPUSFILE_INCLUDE_DIRS})
target_link_directories(${TARGET_NAME} PRIVATE ${PURPLE_LIBRARY_DIRS} ${GMODULE_LIBRARY_DIRS} ${PIXBUF_LIBRARY_DIRS})
target_link_libraries(${TARGET_NAME} PRIVATE ${GO_WHATSAPP_LIBRARIES} ${PURPLE_LIBRARIES} ${GMODULE_LIBRARIES} ${PIXBUF_LIBRARIES} ${OPUSFILE_LINK_LIBRARIES})
set_target_properties(${TARGET_NAME} PROPERTIES PREFIX "lib")
if (WIN32 AND CMAKE_C_COMPILER_ID STREQUAL GNU AND CMAKE_C_COMPILER_VERSION VERSION_GREATER 4.7.2) # might actually work without this up to 7.1.0, but I did not check
    target_link_options(${TARGET_NAME} PRIVATE "-static-libgcc")
endif()
if (APPLE)
    target_link_libraries(${TARGET_NAME} PRIVATE "-framework CoreFoundation" "-framework Security" resolv)
    target_compile_definitions(${TARGET_NAME} PRIVATE GOWHATSAPP_INLINE_ALL_IMAGES)
    # libpurple only loads plugins named with G_MODULE_SUFFIX, which is "so" on macOS too
    set_target_properties(${TARGET_NAME} PROPERTIES SUFFIX ".so")
endif()

if (WIN32)
    install(TARGETS ${TARGET_NAME} RUNTIME DESTINATION "${PURPLE_PLUGIN_DIR}")
else()
    install(TARGETS ${TARGET_NAME} DESTINATION "${PURPLE_PLUGIN_DIR}")
endif()
