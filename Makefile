# Imposter - NumWorks Edition (Epsilon 23.2.6 / N0120)
# Build system using arm-none-eabi-g++ and nwlink

APP_NAME    := imposter
BUILD_DIR   := build
SRC_DIR     := src
ASSETS_DIR  := assets

CXX         := arm-none-eabi-g++
NWLINK      := nwlink

EADK_CFLAGS := $(shell $(NWLINK) eadk-cflags-device)
EADK_LDFLAGS:= $(shell $(NWLINK) eadk-ldflags-device)

CXXFLAGS    := $(EADK_CFLAGS) \
               -std=c++17 \
               -Os \
               -Wall -Wextra \
               -fno-exceptions \
               -fno-rtti \
               -fno-threadsafe-statics \
               -ffunction-sections \
               -fdata-sections

LDFLAGS     := $(EADK_LDFLAGS) \
               -lm

SRCS        := $(SRC_DIR)/main.cpp $(SRC_DIR)/ui.cpp
OBJS        := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))
ICON_PNG    := $(ASSETS_DIR)/icon.png
ICON_OBJ    := $(BUILD_DIR)/icon.o
TARGET_NWA  := $(BUILD_DIR)/$(APP_NAME).nwa

.PHONY: all clean run verify

all: $(TARGET_NWA)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp $(SRC_DIR)/game_data.h $(SRC_DIR)/ui.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ICON_OBJ): $(ICON_PNG) | $(BUILD_DIR)
	$(NWLINK) png-icon-o $< $@

$(TARGET_NWA): $(OBJS) $(ICON_OBJ)
	$(CXX) $(CXXFLAGS) $(OBJS) $(ICON_OBJ) $(LDFLAGS) -o $@
	@echo "Built $(TARGET_NWA) successfully."

# Verify the .nwa links cleanly against Epsilon's flash/RAM layout
verify: $(TARGET_NWA)
	$(NWLINK) nwa-name $(TARGET_NWA)
	$(NWLINK) nwa-elf $(TARGET_NWA) $(BUILD_DIR)/$(APP_NAME).elf
	@echo "Verified $(TARGET_NWA) links cleanly for NumWorks N0120."

# Flash/install directly to a USB-connected NumWorks calculator
run: $(TARGET_NWA)
	$(NWLINK) install-nwa $(TARGET_NWA)

clean:
	rm -rf $(BUILD_DIR)
