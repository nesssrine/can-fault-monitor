CAN_MONITOR_VERSION = 1.0
CAN_MONITOR_SITE = $(BR2_EXTERNAL_CAN_MONITOR_PATH)/package/can-monitor/src
CAN_MONITOR_SITE_METHOD = local

define CAN_MONITOR_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) -Wall -Wextra -o $(@D)/can_monitor $(@D)/can_monitor.c
endef

define CAN_MONITOR_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/can_monitor $(TARGET_DIR)/usr/bin/can_monitor
endef
define CAN_MONITOR_INSTALL_INIT_SYSV
	$(INSTALL) -D -m 0755 $(CAN_MONITOR_PKGDIR)/S99canmonitor $(TARGET_DIR)/etc/init.d/S99canmonitor
endef

$(eval $(generic-package))
