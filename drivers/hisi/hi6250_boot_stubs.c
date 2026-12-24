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

/* Display ESD recovery hook (drivers/video/fbdev/hisi/dss not ported;
 * called from the touch-panel adapter glue when a reset occurs). */
int hisifb_esd_recover_disable(int value)
{
	return 0;
}

/* Charger stack (not ported) */
unsigned int charge_get_charger_type(void)
{
	return 0;
}

bool get_sysfs_wdt_disable_flag(void)
{
	return false;
}
