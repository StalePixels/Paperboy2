# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := play show
SP_BANK_play := 16
SP_BANK_show := 17
SP_PAGE_NAMES := boot disk setup
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_setup := 31

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_15_H=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_play := 
SP_ASSETS_show := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_setup := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank play: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_play)),$(TMP_DIR)/bank_play.o)
$(TMP_DIR)/bank_play.o: $(call sp_lst_files,src/play/play.lst) $(SP_ASSETS_play) $(DEPS) | dirs
	$(SAY) "  CC    bank play (src/play/play.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_play) -o$@

# Bank show: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_show)),$(TMP_DIR)/bank_show.o)
$(TMP_DIR)/bank_show.o: $(call sp_lst_files,src/show/show.lst) $(SP_ASSETS_show) $(DEPS) | dirs
	$(SAY) "  CC    bank show (src/show/show.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_show) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page setup: 8K page 31 (second half of 16K bank 15), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_setup)),$(TMP_DIR)/page_setup.o)
$(TMP_DIR)/page_setup.o: $(call sp_lst_files,src/setup/setup.lst) $(SP_ASSETS_setup) $(DEPS) | dirs
	$(SAY) "  CC    page setup (src/setup/setup.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_15_H --constsegBANK_15_H \
		--datasegBANK_15_H --bsssegBANK_15_H \
		$(SP_SRCS_setup) -o$@
