// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2016-2017, The Linux Foundation. All rights reserved.
 */

#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/notifier.h>
#include <linux/slab.h>
#include <soc/qcom/service-locator.h>
#include <soc/qcom/service-notifier.h>
#include "audio_pdr.h"

static struct pd_qmi_client_data audio_pdr_services[AUDIO_PDR_DOMAIN_MAX] = {
	{	/* AUDIO_PDR_DOMAIN_ADSP */
		.client_name = "audio_pdr_adsp",
		.service_name = "avs/audio"
	}
};

static struct servreg_loc_entry_v01 audio_pdr_adsp_domain;
SRCU_NOTIFIER_HEAD_STATIC(audio_pdr_cb_list);
static DEFINE_MUTEX(audio_pdr_state_lock);
static int audio_pdr_state = -EINPROGRESS;

static void audio_pdr_notify(int state)
{
	mutex_lock(&audio_pdr_state_lock);
	audio_pdr_state = state;
	srcu_notifier_call_chain(&audio_pdr_cb_list, state, NULL);
	mutex_unlock(&audio_pdr_state_lock);
}

static int audio_pdr_locator_callback(struct notifier_block *this,
				      unsigned long opcode, void *data)
{
	const struct pd_qmi_client_data *result = data;

	if (opcode == LOCATOR_DOWN) {
		pr_debug("%s: Service %s is down!\n", __func__,
			 audio_pdr_services[AUDIO_PDR_DOMAIN_ADSP].service_name);
		audio_pdr_notify(AUDIO_PDR_FRAMEWORK_DOWN);
		return NOTIFY_OK;
	}

	if (result->total_domains != 1 || !result->domain_list) {
		pr_err("%s: Service %s returned invalid domain list (%d domains)\n",
		       __func__, result->service_name, result->total_domains);
		audio_pdr_notify(AUDIO_PDR_FRAMEWORK_DOWN);
		return NOTIFY_OK;
	}

	audio_pdr_adsp_domain = result->domain_list[0];
	audio_pdr_notify(AUDIO_PDR_FRAMEWORK_UP);
	return NOTIFY_OK;
}

static struct notifier_block audio_pdr_locator_nb = {
	.notifier_call = audio_pdr_locator_callback,
	.priority = 0,
};

/**
 * audio_pdr_register -
 *        register to PDR framework
 *
 * @nb: notifier block
 *
 * Returns 0 on success or error on failure
 */
int audio_pdr_register(struct notifier_block *nb)
{
	int ret;

	if (!nb || !nb->notifier_call)
		return -EINVAL;

	mutex_lock(&audio_pdr_state_lock);
	ret = srcu_notifier_chain_register(&audio_pdr_cb_list, nb);
	if (!ret && audio_pdr_state != -EINPROGRESS)
		nb->notifier_call(nb, audio_pdr_state, NULL);
	mutex_unlock(&audio_pdr_state_lock);

	return ret;
}
EXPORT_SYMBOL(audio_pdr_register);

/**
 * audio_pdr_deregister -
 *        Deregister from PDR framework
 *
 * @nb: notifier block
 *
 * Returns 0 on success or error on failure
 */
int audio_pdr_deregister(struct notifier_block *nb)
{
	if (nb == NULL) {
		pr_err("%s: Notifier block is NULL\n", __func__);
		return -EINVAL;
	}
	return srcu_notifier_chain_unregister(&audio_pdr_cb_list, nb);
}
EXPORT_SYMBOL(audio_pdr_deregister);

void *audio_pdr_service_register(int domain_id,
				 struct notifier_block *nb, int *curr_state)
{
	void *handle;

	if ((domain_id < 0) ||
	    (domain_id >= AUDIO_PDR_DOMAIN_MAX)) {
		pr_err("%s: Invalid service ID %d\n", __func__, domain_id);
		return ERR_PTR(-EINVAL);
	}

	handle = service_notif_register_notifier(audio_pdr_adsp_domain.name,
				audio_pdr_adsp_domain.instance_id, nb, curr_state);
	if (IS_ERR_OR_NULL(handle))
		pr_err("%s: Failed to register for service %s, instance %d\n",
		       __func__, audio_pdr_adsp_domain.name,
		       audio_pdr_adsp_domain.instance_id);
	return handle;
}
EXPORT_SYMBOL(audio_pdr_service_register);

int audio_pdr_service_deregister(void *service_handle,
	struct notifier_block *nb)
{
	int ret;

	if (service_handle == NULL) {
		pr_err("%s: service handle is NULL\n", __func__);
		ret = -EINVAL;
		goto done;
	}

	ret = service_notif_unregister_notifier(
		service_handle, nb);
	if (ret < 0)
		pr_err("%s: Failed to deregister service ret %d\n",
			__func__, ret);
done:
	return ret;
}
EXPORT_SYMBOL(audio_pdr_service_deregister);

static int __init audio_pdr_late_init(void)
{
	int ret;

	ret = get_service_location(
		audio_pdr_services[AUDIO_PDR_DOMAIN_ADSP].client_name,
		audio_pdr_services[AUDIO_PDR_DOMAIN_ADSP].service_name,
		&audio_pdr_locator_nb);
	if (ret < 0) {
		pr_err("%s get_service_location failed ret %d\n",
			__func__, ret);
		audio_pdr_notify(AUDIO_PDR_FRAMEWORK_DOWN);
	}

	return ret;
}
module_init(audio_pdr_late_init);

static void __exit audio_pdr_late_exit(void)
{
}
module_exit(audio_pdr_late_exit);

MODULE_DESCRIPTION("PDR framework driver");
MODULE_LICENSE("GPL v2");
