ifeq ($(CONFIG_HISI_HI6250_CLK),y)
obj-$(CONFIG_HISI_CLK)                  += clk-hi3xxx.o
else
obj-$(CONFIG_HISI_CLK)                  += clk-kirin-common.o
obj-$(CONFIG_HISI_CLK)                  += hisi-clkgate.o
obj-$(CONFIG_HISI_CLK)                  += hisi-kirin-ppll.o
obj-$(CONFIG_HISI_CLK)                  += hisi-kirin-fast-dvfs.o
endif
obj-$(CONFIG_HISI_CLK_DEBUG)            += debug/
obj-$(CONFIG_HISI_CLK_MAILBOX_SUPPORT)	+= hisi-clk-mailbox.o

ifneq ($(CONFIG_HISI_HI6250_CLK),y)
obj-$(CONFIG_HISI_CLK)                  += clk-dvfs.o
endif
obj-$(CONFIG_HISI_CLK_PM_MONITOR)       += hisi-clk-pm-monitor.o
ifneq ($(CONFIG_HISI_HI6250_CLK),y)
obj-$(CONFIG_HISI_CLK)                  += hisi-clk-intr.o
endif

obj-$(CONFIG_HISI_PERIDVFS)             += dvfs/
obj-$(CONFIG_HISI_CKM_MODULE)	        += hisi-clk-monitor.o
obj-$(CONFIG_HISI_CLK_SMC_SUPPORT)      += hisi-clk-smc.o
