/*
 * hi6250_boot_stubs.c
 *
 * Minimal no-op stand-ins for symbols whose real providers are not
 * ported/enabled yet on the hi6250 4.14 minimum-boot config, but
 * which a handful of still-enabled files call unconditionally
 * (not guarded by the same Kconfig symbol as the real provider).
 *
 * None of these paths are needed to boot to a shell; they only let
 * the kernel link. Remove an entry here once the real feature
 * (TrustZone, modem/CP reset, camera PMIC, inputhub DSM client,
 * charger stack) is actually ported for hi6250.
 */
#include <linux/types.h>
#include <linux/err.h>
#include <linux/notifier.h>
#include <linux/device.h>

struct hisi_pmic_ctrl_t;
struct dsm_client;

/* TrustZone (tzdriver) */
int TC_NS_RegisterServiceCallbackFunc(char *uuid, void *func, void *private_data)
{
	return -ENODEV;
}

/* Modem/CP reset (drivers/hisi/modem/drv) */
int bsp_reset_ccpu_status_get(void)
{
	return 0;
}

int bsp_cp_reset(void)
{
	return -ENODEV;
}

int bsp_reset_cb_func_register(const char *name, void *func, int user_data, int prior)
{
	return -ENODEV;
}

/*
 * bsp_reset.h normally provides a static inline fallback for this one
 * when CONFIG_BALONG_MODEM_RESET is off, but at least one translation
 * unit (dump_modem_rdr.c) still links to it as an external symbol.
 */
unsigned int bsp_reset_is_successful(unsigned int timeout_ms)
{
	return 1;
}

/* Camera PMIC (drivers/media/huawei/camera, camera not ported) */
struct hisi_pmic_ctrl_t *hisi_get_pmic_ctrl(void)
{
	return NULL;
}

int pmic_enable_boost(int value)
{
	return -ENODEV;
}

/* Inputhub/contexthub DSM client (sensor hub not ported) */
struct dsm_client *shb_dclient;

/* efuse: real driver needs a kirin970-only header we don't have for
 * hi6250 yet (soc_efuse_interface.h); stub it out instead. */
int get_efuse_dieid_value(unsigned char *buf, unsigned int size, unsigned int timeout)
{
	return 0;
}

int get_efuse_chipid_value(unsigned char *buf, unsigned int size, unsigned int timeout)
{
	return 0;
}

/* hisifb_esd_recover_disable is now provided by the real display
 * driver (drivers/video/fbdev/hisi/dss6250/hisi_fb.c). */

/* Charger stack (not ported) */
unsigned int charge_get_charger_type(void)
{
	return 0;
}

bool get_sysfs_wdt_disable_flag(void)
{
	return false;
}

/*
 * Display-adjacent cross-subsystem hooks surfaced by the dss6250/lcdkit
 * display port. All are optional runtime features (fastboot-handoff
 * charger notification, LCD bias-voltage selection defaults, a couple
 * of vendor sysfs debug nodes, and touch-proximity gating for
 * display-off), not required for SurfaceFlinger/HWC to come up:
 *
 * - scharger_register_notifier: real provider is in the SCHARGER
 *   charger stack, which is off (CONFIG_SCHARGER is unset).
 * - is_normal_lcd/get_vsp_voltage/get_vsn_voltage: real providers
 *   live in drivers/huawei_platform/lcd/hw_lcd_panel.c, which is
 *   never wired into the Kbuild tree from drivers/huawei_platform/
 *   Makefile on either the 4.9 or 4.14 branch (CONFIG_HUAWEI_LCD_PANEL
 *   gates the file's own obj-y, but nothing adds "lcd/" to the parent
 *   Makefile's subdirs, so the directory is orphaned on both
 *   branches). Return safe defaults (treat as a normal panel, default
 *   bias rail selection).
 * - effect_bl_store/lcd_panel_sncode_show: vendor debug sysfs node
 *   backends with no other provider in this minimum-boot config.
 * - tp_get_prox_status: real provider is in the HUAWEI_TS_KIT touch
 *   framework, which is off (we use the simpler HUAWEI_TS/SYNAPTICS_TS
 *   driver instead).
 */
int scharger_register_notifier(struct notifier_block *nb)
{
	return -ENODEV;
}

int is_normal_lcd(void)
{
	return 1;
}

int get_vsp_voltage(void)
{
	return 0;
}

int get_vsn_voltage(void)
{
	return 0;
}

ssize_t effect_bl_store(struct device *dev, struct device_attribute *attr,
			 const char *buf, size_t count)
{
	return count;
}

ssize_t lcd_panel_sncode_show(struct device *dev, char *buf)
{
	return 0;
}

bool tp_get_prox_status(void)
{
	return false;
}
