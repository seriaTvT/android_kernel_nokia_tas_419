// SPDX-License-Identifier: GPL-2.0-only
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#define CONFIG_FIH_TAISHAN
#define USBIN_500MA 500000
#define USBIN_100MA 100000
#define USBIN_25MA 25000
#define USBIN_50MA 50000
#define CMD_HVDCP_2_REG 0x1343
#define RESTART_AICL_BIT 128
#define POWER_SUPPLY_TYPE_USB 1
#define POWER_SUPPLY_HEALTH_GOOD 1
#define pr_info(...) do { if (0) printf(__VA_ARGS__); } while (0)
struct smb_charger {
	int pd_active, otg_en, pr_swap_in_progress, is_hdc, real_charger_type;
	int usb_icl_votable, chg_disable_votable, client;
	int tas_low_samples, tas_retried, tas_resume_samples,
	    system_suspend_supported;
};
union power_supply_propval {
	int intval;
};
/* A failed PMIC write still consumes the single retry. */
int calls, failed = -1;
enum {
	PRESENT,
	SETTLED,
	SUSPEND,
	ONLINE,
	TEMP,
	HEALTH,
	CAPACITY,
	CURRENT,
	VOLTAGE,
	FAST,
	DONE,
	N
};
int values[N] = {1, 25000, 0, 1, 0, 1, 74, 90000, 4550000, 1, 0};
#define get_effective_result(x) (x)
#define get_client_vote(x, y) (chg->client)
#define readval(i)                                                             \
	((v->intval = values[i]), failed == (i) ? -1 : ((i) == VOLTAGE ? 1 : 0))
#define GET(f, i)                                                              \
	static int smblib_get_prop_##f(struct smb_charger *c,                  \
				       union power_supply_propval *v)          \
	{                                                                      \
		(void)c;                                                       \
		return readval(i);                                             \
	}
GET(usb_present, PRESENT)
GET(input_current_settled, SETTLED)
GET(input_suspend, SUSPEND)
GET(usb_online, ONLINE)
GET(system_temp_level, TEMP)
GET(batt_health, HEALTH)
GET(batt_capacity, CAPACITY)
GET(usb_voltage_now, VOLTAGE)
GET(current, CURRENT)
#define smblib_get_prop_from_bms(c, p, v) smblib_get_prop_current(c, v)
static int smblib_masked_write(struct smb_charger *c, int addr, int mask,
			       int val)
{
	assert(addr == 0x1343 && mask == 128 && val == 128);
	(void)c;
	calls++;
	return -5;
}
#define POWER_SUPPLY_CHARGE_TYPE_FAST 1
GET(batt_charge_type, FAST)
GET(batt_charge_done, DONE)
static int smblib_handle_usb_current(struct smb_charger *c, int ua)
{
	c->client = ua;
	return 0;
}
#define vote(...) 0
#include "sdp-check.inc"
#include "sdp-current.inc"
static struct smb_charger normal = {
    .real_charger_type = 1, .usb_icl_votable = 500000, .client = 500000};
static void blocked(struct smb_charger c)
{
	for (int i = 0; i < 6; i++)
		tas_check_sdp(&c);
	assert(!calls);
}
void run(int current)
{
	calls = 0;
	values[SETTLED] = current;
	/* Check read errors at high and normal state of charge. */
	int bad[N] = {0, 500000, 1, 0, 2, 3, 95, -100, 4400000};
	for (int i = 0; i < N; i++) {
		struct smb_charger r = normal;
		r.tas_resume_samples = 6;
		values[CAPACITY] = 100;
		failed = i;
		blocked(r);
		failed = -1;
		if (i >= FAST) {
			values[i] ^= 1;
			blocked(r);
			values[i] ^= 1;
			values[CAPACITY] = 74;
			continue;
		}
		values[CAPACITY] = 74;
		failed = i;
		blocked(normal);
		failed = -1;
		int old = values[i];
		values[i] = bad[i];
		blocked(normal);
		values[i] = old;
	}
#define TEST(k, v)                                                             \
	do {                                                                   \
		struct smb_charger t = normal;                                 \
		t.k = v;                                                       \
		blocked(t);                                                    \
	} while (0)
	TEST(pd_active, 1);
	TEST(otg_en, 1);
	TEST(pr_swap_in_progress, 1);
	TEST(is_hdc, 1);
	TEST(real_charger_type, 2);
	TEST(usb_icl_votable, 100000);
	TEST(client, 900000);
	TEST(chg_disable_votable, 1);
	values[SETTLED] = 75000;
	blocked(normal);
	values[SETTLED] = 0;
	blocked(normal);
	values[SETTLED] = current;
	struct smb_charger t = normal;
	tas_check_sdp(&t);
	tas_check_sdp(&t);
	assert(!calls);
	failed = ONLINE;
	tas_check_sdp(&t);
	failed = -1;
	tas_check_sdp(&t);
	tas_check_sdp(&t);
	assert(!calls);
	for (int i = 0; i < 100; i++)
		tas_check_sdp(&t);
	assert(calls == 1);
	values[PRESENT] = 0;
	tas_check_sdp(&t);
	values[PRESENT] = 1;
	for (int i = 0; i < 3; i++)
		tas_check_sdp(&t);
	assert(calls == 2);
	calls = 0;
	values[CAPACITY] = 100;
	/* USB enumeration, duplicate notifications and successive bus resumes.
	 */
	union power_supply_propval low = {2000}, high = {500000},
				   init = {100000};
	smblib_set_prop_sdp_current_max(&t, &init);
	smblib_set_prop_sdp_current_max(&t, &high);
	assert(t.tas_resume_samples == 6 && !t.tas_retried);
	for (int i = 0; i < 3; i++)
		tas_check_sdp(&t);
	assert(calls == 1 && t.tas_retried);
	smblib_set_prop_sdp_current_max(&t, &high);
	for (int i = 0; i < 6; i++)
		tas_check_sdp(&t);
	assert(calls == 1);
	calls = 0;
	smblib_set_prop_sdp_current_max(&t, &low);
	smblib_set_prop_sdp_current_max(&t, &high);
	assert(t.tas_resume_samples == 6 && !t.tas_retried);
	values[CURRENT] = -1;
	for (int i = 0; i < 6; i++)
		tas_check_sdp(&t);
	values[CURRENT] = 90000;
	blocked(t);
	for (int j = 1; j <= 2; j++) {
		smblib_set_prop_sdp_current_max(&t, &low);
		smblib_set_prop_sdp_current_max(&t, &high);
		tas_check_sdp(&t);
		tas_check_sdp(&t);
		assert(calls == j - 1);
		for (int i = 0; i < 10; i++)
			tas_check_sdp(&t);
		assert(calls == j);
	}
	values[CAPACITY] = 74;
	puts("TAS SDP guard tests passed");
}

int main(void)
{
	run(25000);
	run(50000);
}
