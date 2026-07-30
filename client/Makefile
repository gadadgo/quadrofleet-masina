# Build the Masina client for one of two targets:
#
#   make                  cross-compile for the OpenIPC/SigmaStar camera (default)
#   make PLATFORM=rpi5    native build on a Raspberry Pi 5 companion computer
#
# See rpi5/README.md for the Raspberry Pi 5 setup.

PLATFORM ?= openipc

COMMON_CXXFLAGS = -std=c++17 -O2 -flto -fdata-sections -ffunction-sections
PTHREAD = -pthread

ifeq ($(PLATFORM),openipc)
CXX = arm-linux-gnueabihf-g++
STRIP = arm-linux-gnueabihf-strip
CXXFLAGS = -march=armv7-a -mfpu=neon -mfloat-abi=hard -mtune=cortex-a9 $(COMMON_CXXFLAGS)
OUTPUT_DIR = drop/general/package/sigmastar-osdrv-infinity6e/files/script
else ifeq ($(PLATFORM),rpi5)
CXX = g++
STRIP = strip
CXXFLAGS = -mcpu=cortex-a76 $(COMMON_CXXFLAGS)
OUTPUT_DIR = build/rpi5
else
$(error Unknown PLATFORM '$(PLATFORM)', expected 'openipc' or 'rpi5')
endif

ifeq ($(filter install,$(MAKECMDGOALS)),install)
ifneq ($(PLATFORM),rpi5)
$(error install is only supported for PLATFORM=rpi5)
endif
endif

CLIENT_SRCS = client.cpp utils.cpp platform_$(PLATFORM).cpp
CLIENT_HDRS = platform.h utils.h

TARGETS = $(OUTPUT_DIR)/masinaclient $(OUTPUT_DIR)/at_command

all: $(TARGETS)

$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

$(OUTPUT_DIR)/masinaclient: $(CLIENT_SRCS) $(CLIENT_HDRS) | $(OUTPUT_DIR)
	$(CXX) $(CXXFLAGS) $(CLIENT_SRCS) -o $@ $(PTHREAD) -Wl,--gc-sections

$(OUTPUT_DIR)/at_command: at_command.cpp | $(OUTPUT_DIR)
	$(CXX) $(CXXFLAGS) at_command.cpp -o $@ -Wl,--gc-sections

clean:
	rm -f $(TARGETS)

strip: $(TARGETS)
	$(STRIP) $(TARGETS)

# Installs the systemd service; only meaningful for PLATFORM=rpi5.
install: $(TARGETS)
	install -D -m 0755 $(OUTPUT_DIR)/masinaclient $(DESTDIR)/usr/bin/masinaclient
	install -D -m 0755 $(OUTPUT_DIR)/at_command $(DESTDIR)/usr/bin/at_command
	install -D -m 0644 rpi5/masinaclient.service $(DESTDIR)/lib/systemd/system/masinaclient.service
	install -d $(DESTDIR)/etc/masina
	test -f $(DESTDIR)/etc/masina/config.txt || install -m 0644 rpi5/config.txt $(DESTDIR)/etc/masina/config.txt

.PHONY: all clean strip install
