// SPDX-License-Identifier: GPL-2.0-only
/* Exercise both SMB2 ONLINE switch cases with the same simulated input. */
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum {
	POWER_SUPPLY_TYPE_UNKNOWN, POWER_SUPPLY_TYPE_USB,
	POWER_SUPPLY_TYPE_USB_PD, POWER_SUPPLY_TYPE_USB_CDP,
	POWER_SUPPLY_TYPE_USB_DCP, POWER_SUPPLY_TYPE_USB_FLOAT, TYPE_COUNT
};
enum {
	NONE, POWER_SUPPLY_TYPEC_SOURCE_DEFAULT,
	POWER_SUPPLY_TYPEC_SOURCE_MEDIUM, POWER_SUPPLY_TYPEC_SOURCE_HIGH,
	SINK, MODE_COUNT
};
#define POWER_SUPPLY_CONNECTOR_MICRO_USB 1
#define POWER_SUPPLY_PROP_ONLINE 1

struct smb_charger {
	int real_charger_type, typec_mode, connector_type, pd_active, online;
};

struct result { int intval; };

static int smblib_get_prop_usb_online(struct smb_charger *chg, struct result *val)
{
	if (chg->online < 0)
		return chg->online;
	val->intval = chg->online;
	return 0;
}

#include "route.inc"

static int read_supply(struct smb_charger *chg, bool pc)
{
	struct result result = { -1 }, *val = &result;
	int rc;

	if (pc) {
		switch (POWER_SUPPLY_PROP_ONLINE) {
#include "pc.inc"
		}
	} else {
		switch (POWER_SUPPLY_PROP_ONLINE) {
#include "usb.inc"
		}
	}
	return rc ? rc : result.intval;
}

static void check(struct smb_charger *chg)
{
	bool pc = chg->connector_type || chg->typec_mode == POWER_SUPPLY_TYPEC_SOURCE_DEFAULT;
#ifdef CONFIG_FIH_TAISHAN
	if (!chg->pd_active && (chg->typec_mode == POWER_SUPPLY_TYPEC_SOURCE_MEDIUM ||
			       chg->typec_mode == POWER_SUPPLY_TYPEC_SOURCE_HIGH))
		pc = true;
#endif
	pc = pc && chg->real_charger_type == POWER_SUPPLY_TYPE_USB;
	for (int i = -1; i <= 0; i++) {
		chg->online = i;
		assert(read_supply(chg, true) == i);
		assert(read_supply(chg, false) == i);
	}
	chg->online = 1;
	assert(read_supply(chg, true) == pc);
	assert(read_supply(chg, false) == (!pc && chg->real_charger_type != POWER_SUPPLY_TYPE_UNKNOWN));
}

int main(void)
{
	struct smb_charger c = { 0 };

	for (int type = 0; type < TYPE_COUNT; type++)
		for (int mode = 0; mode < MODE_COUNT; mode++)
			for (int flags = 0; flags < 4; flags++) {
				c.real_charger_type = type;
				c.typec_mode = mode;
				c.connector_type = flags & 1;
				c.pd_active = flags >> 1;
				check(&c);
			}
	puts("SMB2 supply routing tests passed");
}
