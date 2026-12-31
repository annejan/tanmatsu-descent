idf_component_register(
	SRCS
		"src/badge_hid_host.c"
		"src/badge_hid_drivers.c"
	INCLUDE_DIRS
		"include"
	PRIV_REQUIRES
		esp_timer
	REQUIRES
		usb
		badge-bsp
		usb_host_hid
		hid-host
)

# Descent reads the mouse and the gamepad from badge_hid_get_state(), not from
# the BSP's navigation events (see src/badge_hid_host.c).
target_compile_definitions(${COMPONENT_LIB} PRIVATE BADGE_HID_NO_NAVIGATION)

# Unattended runs send reports of a gamepad (components/dxx/port/autorun.c).
if(NOT DXX_RELEASE OR DXX_RELEASE_TEST)
    target_compile_definitions(${COMPONENT_LIB} PUBLIC BADGE_HID_TEST)
endif()
