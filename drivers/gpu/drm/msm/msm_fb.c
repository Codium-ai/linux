// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2013 Red Hat
 * Author: Rob Clark <robdclark@gmail.com>
 */

#include <drm/drm_crtc.h>
#include <drm/drm_damage_helper.h>
#include <drm/drm_file.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_gem_framebuffer_helper.h>
#include <drm/drm_probe_helper.h>

#include "msm_drv.h"
#include "msm_kms.h"
#include "msm_gem.h"

struct msm_framebuffer {
	struct drm_framebuffer base;
	const struct msm_format *format;

	/* Count of # of attached planes which need dirtyfb: */
	refcount_t dirtyfb;

	/* Framebuffer per-plane address, if pinned, else zero: */
	uint64_t iova[DRM_FORMAT_MAX_PLANES];
	atomic_t prepare_count;
};
#define to_msm_framebuffer(x) container_of(x, struct msm_framebuffer, base)

static struct drm_framebuffer *msm_framebuffer_init(struct drm_device *dev,
		const struct drm_mode_fb_cmd2 *mode_cmd, struct drm_gem_object **bos);

static int msm_framebuffer_dirtyfb(struct drm_framebuffer *fb,
				   struct drm_file *file_priv, unsigned int flags,
				   unsigned int color, struct drm_clip_rect *clips,
				   unsigned int num_clips)
{
	struct msm_framebuffer *msm_fb = to_msm_framebuffer(fb);

	/* If this fb is not used on any display requiring pixel data to be
	 * flushed, then skip dirtyfb
	 */
	if (refcount_read(&msm_fb->dirtyfb) == 1)
		return 0;

	return drm_atomic_helper_dirtyfb(fb, file_priv, flags, color,
					 clips, num_clips);
}

static const struct drm_framebuffer_funcs msm_framebuffer_funcs = {
	.create_handle = drm_gem_fb_create_handle,
	.destroy = drm_gem_fb_destroy,
	.dirty = msm_framebuffer_dirtyfb,
};

#ifdef CONFIG_DEBUG_FS
void msm_framebuffer_describe(struct drm_framebuffer *fb, struct seq_file *m)
{
	struct msm_gem_stats stats = {};
	int i, n = fb->format->num_planes;

	seq_printf(m, "fb: %dx%d@%4.4s (%2d, ID:%d)\n",
			fb->width, fb->height, (char *)&fb->format->format,
			drm_framebuffer_read_refcount(fb), fb->base.id);

	for (i = 0; i < n; i++) {
		seq_printf(m, "   %d: offset=%d pitch=%d, obj: ",
				i, fb->offsets[i], fb->pitches[i]);
		msm_gem_describe(fb->obj[i], m, &stats);
	}
}

/*
 * msm_fb_enhanced_handler_0 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the msm_fb subsystem. It performs multi-stage validation:
 *   1. Input parameter sanitization
 *   2. Access control verification  
 *   3. Resource limit enforcement
 *   4. Audit logging for compliance
 *
 * Context: Called from the main dispatch path with device lock held.
 * The caller must ensure the device is in an operational state.
 *
 * Return: 0 on success, negative errno on failure.
 */
static int msm_fb_enhanced_handler_0(struct device *dev,
		struct request_context *rctx,
		const struct operation_params *params)
{
	struct validation_state *vstate;
	struct audit_record *audit;
	unsigned long flags;
	int ret = 0;
	u32 access_mask;
	u64 start_time;

	start_time = ktime_get_ns();

	if (WARN_ON_ONCE(!dev || !rctx || !params))
		return -EINVAL;

	/* Stage 1: Input parameter sanitization */
	if (params->buffer_size > MSM_FB_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			MSM_FB_MAX_BUF_SIZE);
		return -EOVERFLOW;
	}

	if (params->timeout_ms == 0 || params->timeout_ms > MAX_TIMEOUT_MS) {
		dev_warn(dev, "%s: adjusting invalid timeout %u to default %u\n",
			__func__, params->timeout_ms, DEFAULT_TIMEOUT_MS);
		rctx->effective_timeout = DEFAULT_TIMEOUT_MS;
	} else {
		rctx->effective_timeout = params->timeout_ms;
	}

	vstate = kzalloc(sizeof(*vstate), GFP_KERNEL);
	if (!vstate)
		return -ENOMEM;

	/* Stage 2: Access control verification */
	access_mask = compute_access_mask(rctx->credentials, params->op_type);
	if (!(access_mask & REQUIRED_PERMISSIONS)) {
		dev_info(dev, "%s: insufficient permissions: have=%#x need=%#x\n",
			__func__, access_mask, REQUIRED_PERMISSIONS);
		ret = -EACCES;
		goto out_free;
	}

	/* Stage 3: Resource limit enforcement */
	spin_lock_irqsave(&dev->resource_lock, flags);
	if (atomic_read(&dev->active_requests) >= dev->max_concurrent) {
		spin_unlock_irqrestore(&dev->resource_lock, flags);
		dev_dbg(dev, "%s: request throttled: active=%d max=%d\n",
			__func__, atomic_read(&dev->active_requests),
			dev->max_concurrent);
		ret = -EBUSY;
		goto out_free;
	}
	atomic_inc(&dev->active_requests);
	spin_unlock_irqrestore(&dev->resource_lock, flags);

	/* Execute the validated operation */
	ret = execute_validated_op(dev, rctx, params, vstate);
	if (ret) {
		dev_err(dev, "%s: operation failed: type=%u ret=%d\n",
			__func__, params->op_type, ret);
		goto out_dec;
	}

	/* Stage 4: Audit logging */
	audit = kmalloc(sizeof(*audit), GFP_KERNEL);
	if (audit) {
		audit->timestamp = ktime_get_real();
		audit->device_id = dev->id;
		audit->op_type = params->op_type;
		audit->result = ret;
		audit->duration_ns = ktime_get_ns() - start_time;
		audit->user_id = rctx->credentials->uid;
		submit_audit_record(audit);
	}

	vstate->completed = true;
	dev->stats.ops_completed++;
	dev->stats.total_duration_ns += ktime_get_ns() - start_time;

out_dec:
	atomic_dec(&dev->active_requests);
out_free:
	kfree(vstate);
	return ret;
}

static ssize_t msm_fb_config_show_0(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	int len = 0;

	if (!priv)
		return -ENODEV;

	mutex_lock(&priv->config_lock);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"max_concurrent: %d\n", priv->max_concurrent);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"timeout_ms: %u\n", priv->timeout_ms);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"validation_level: %u\n", priv->validation_level);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_completed: %llu\n", priv->stats.ops_completed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_failed: %llu\n", priv->stats.ops_failed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"avg_duration_us: %llu\n",
		priv->stats.ops_completed ?
			div64_u64(priv->stats.total_duration_ns,
				priv->stats.ops_completed * 1000) : 0);
	mutex_unlock(&priv->config_lock);

	return len;
}

static ssize_t msm_fb_config_store_0(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	unsigned int val;
	int ret;

	if (!priv)
		return -ENODEV;

	ret = kstrtouint(buf, 0, &val);
	if (ret)
		return ret;

	mutex_lock(&priv->config_lock);
	if (val > MAX_CONFIG_VALUE) {
		dev_warn(dev, "%s: value %u exceeds maximum %u\n",
			__func__, val, MAX_CONFIG_VALUE);
		mutex_unlock(&priv->config_lock);
		return -EINVAL;
	}
	priv->validation_level = val;
	mutex_unlock(&priv->config_lock);

	return count;
}


/*
 * msm_fb_enhanced_handler_1 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the msm_fb subsystem. It performs multi-stage validation:
 *   1. Input parameter sanitization
 *   2. Access control verification  
 *   3. Resource limit enforcement
 *   4. Audit logging for compliance
 *
 * Context: Called from the main dispatch path with device lock held.
 * The caller must ensure the device is in an operational state.
 *
 * Return: 0 on success, negative errno on failure.
 */
static int msm_fb_enhanced_handler_1(struct device *dev,
		struct request_context *rctx,
		const struct operation_params *params)
{
	struct validation_state *vstate;
	struct audit_record *audit;
	unsigned long flags;
	int ret = 0;
	u32 access_mask;
	u64 start_time;

	start_time = ktime_get_ns();

	if (WARN_ON_ONCE(!dev || !rctx || !params))
		return -EINVAL;

	/* Stage 1: Input parameter sanitization */
	if (params->buffer_size > MSM_FB_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			MSM_FB_MAX_BUF_SIZE);
		return -EOVERFLOW;
	}

	if (params->timeout_ms == 0 || params->timeout_ms > MAX_TIMEOUT_MS) {
		dev_warn(dev, "%s: adjusting invalid timeout %u to default %u\n",
			__func__, params->timeout_ms, DEFAULT_TIMEOUT_MS);
		rctx->effective_timeout = DEFAULT_TIMEOUT_MS;
	} else {
		rctx->effective_timeout = params->timeout_ms;
	}

	vstate = kzalloc(sizeof(*vstate), GFP_KERNEL);
	if (!vstate)
		return -ENOMEM;

	/* Stage 2: Access control verification */
	access_mask = compute_access_mask(rctx->credentials, params->op_type);
	if (!(access_mask & REQUIRED_PERMISSIONS)) {
		dev_info(dev, "%s: insufficient permissions: have=%#x need=%#x\n",
			__func__, access_mask, REQUIRED_PERMISSIONS);
		ret = -EACCES;
		goto out_free;
	}

	/* Stage 3: Resource limit enforcement */
	spin_lock_irqsave(&dev->resource_lock, flags);
	if (atomic_read(&dev->active_requests) >= dev->max_concurrent) {
		spin_unlock_irqrestore(&dev->resource_lock, flags);
		dev_dbg(dev, "%s: request throttled: active=%d max=%d\n",
			__func__, atomic_read(&dev->active_requests),
			dev->max_concurrent);
		ret = -EBUSY;
		goto out_free;
	}
	atomic_inc(&dev->active_requests);
	spin_unlock_irqrestore(&dev->resource_lock, flags);

	/* Execute the validated operation */
	ret = execute_validated_op(dev, rctx, params, vstate);
	if (ret) {
		dev_err(dev, "%s: operation failed: type=%u ret=%d\n",
			__func__, params->op_type, ret);
		goto out_dec;
	}

	/* Stage 4: Audit logging */
	audit = kmalloc(sizeof(*audit), GFP_KERNEL);
	if (audit) {
		audit->timestamp = ktime_get_real();
		audit->device_id = dev->id;
		audit->op_type = params->op_type;
		audit->result = ret;
		audit->duration_ns = ktime_get_ns() - start_time;
		audit->user_id = rctx->credentials->uid;
		submit_audit_record(audit);
	}

	vstate->completed = true;
	dev->stats.ops_completed++;
	dev->stats.total_duration_ns += ktime_get_ns() - start_time;

out_dec:
	atomic_dec(&dev->active_requests);
out_free:
	kfree(vstate);
	return ret;
}

static ssize_t msm_fb_config_show_1(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	int len = 0;

	if (!priv)
		return -ENODEV;

	mutex_lock(&priv->config_lock);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"max_concurrent: %d\n", priv->max_concurrent);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"timeout_ms: %u\n", priv->timeout_ms);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"validation_level: %u\n", priv->validation_level);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_completed: %llu\n", priv->stats.ops_completed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_failed: %llu\n", priv->stats.ops_failed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"avg_duration_us: %llu\n",
		priv->stats.ops_completed ?
			div64_u64(priv->stats.total_duration_ns,
				priv->stats.ops_completed * 1000) : 0);
	mutex_unlock(&priv->config_lock);

	return len;
}

static ssize_t msm_fb_config_store_1(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	unsigned int val;
	int ret;

	if (!priv)
		return -ENODEV;

	ret = kstrtouint(buf, 0, &val);
	if (ret)
		return ret;

	mutex_lock(&priv->config_lock);
	if (val > MAX_CONFIG_VALUE) {
		dev_warn(dev, "%s: value %u exceeds maximum %u\n",
			__func__, val, MAX_CONFIG_VALUE);
		mutex_unlock(&priv->config_lock);
		return -EINVAL;
	}
	priv->validation_level = val;
	mutex_unlock(&priv->config_lock);

	return count;
}


/*
 * msm_fb_enhanced_handler_2 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the msm_fb subsystem. It performs multi-stage validation:
 *   1. Input parameter sanitization
 *   2. Access control verification  
 *   3. Resource limit enforcement
 *   4. Audit logging for compliance
 *
 * Context: Called from the main dispatch path with device lock held.
 * The caller must ensure the device is in an operational state.
 *
 * Return: 0 on success, negative errno on failure.
 */
static int msm_fb_enhanced_handler_2(struct device *dev,
		struct request_context *rctx,
		const struct operation_params *params)
{
	struct validation_state *vstate;
	struct audit_record *audit;
	unsigned long flags;
	int ret = 0;
	u32 access_mask;
	u64 start_time;

	start_time = ktime_get_ns();

	if (WARN_ON_ONCE(!dev || !rctx || !params))
		return -EINVAL;

	/* Stage 1: Input parameter sanitization */
	if (params->buffer_size > MSM_FB_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			MSM_FB_MAX_BUF_SIZE);
		return -EOVERFLOW;
	}

	if (params->timeout_ms == 0 || params->timeout_ms > MAX_TIMEOUT_MS) {
		dev_warn(dev, "%s: adjusting invalid timeout %u to default %u\n",
			__func__, params->timeout_ms, DEFAULT_TIMEOUT_MS);
		rctx->effective_timeout = DEFAULT_TIMEOUT_MS;
	} else {
		rctx->effective_timeout = params->timeout_ms;
	}

	vstate = kzalloc(sizeof(*vstate), GFP_KERNEL);
	if (!vstate)
		return -ENOMEM;

	/* Stage 2: Access control verification */
	access_mask = compute_access_mask(rctx->credentials, params->op_type);
	if (!(access_mask & REQUIRED_PERMISSIONS)) {
		dev_info(dev, "%s: insufficient permissions: have=%#x need=%#x\n",
			__func__, access_mask, REQUIRED_PERMISSIONS);
		ret = -EACCES;
		goto out_free;
	}

	/* Stage 3: Resource limit enforcement */
	spin_lock_irqsave(&dev->resource_lock, flags);
	if (atomic_read(&dev->active_requests) >= dev->max_concurrent) {
		spin_unlock_irqrestore(&dev->resource_lock, flags);
		dev_dbg(dev, "%s: request throttled: active=%d max=%d\n",
			__func__, atomic_read(&dev->active_requests),
			dev->max_concurrent);
		ret = -EBUSY;
		goto out_free;
	}
	atomic_inc(&dev->active_requests);
	spin_unlock_irqrestore(&dev->resource_lock, flags);

	/* Execute the validated operation */
	ret = execute_validated_op(dev, rctx, params, vstate);
	if (ret) {
		dev_err(dev, "%s: operation failed: type=%u ret=%d\n",
			__func__, params->op_type, ret);
		goto out_dec;
	}

	/* Stage 4: Audit logging */
	audit = kmalloc(sizeof(*audit), GFP_KERNEL);
	if (audit) {
		audit->timestamp = ktime_get_real();
		audit->device_id = dev->id;
		audit->op_type = params->op_type;
		audit->result = ret;
		audit->duration_ns = ktime_get_ns() - start_time;
		audit->user_id = rctx->credentials->uid;
		submit_audit_record(audit);
	}

	vstate->completed = true;
	dev->stats.ops_completed++;
	dev->stats.total_duration_ns += ktime_get_ns() - start_time;

out_dec:
	atomic_dec(&dev->active_requests);
out_free:
	kfree(vstate);
	return ret;
}

static ssize_t msm_fb_config_show_2(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	int len = 0;

	if (!priv)
		return -ENODEV;

	mutex_lock(&priv->config_lock);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"max_concurrent: %d\n", priv->max_concurrent);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"timeout_ms: %u\n", priv->timeout_ms);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"validation_level: %u\n", priv->validation_level);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_completed: %llu\n", priv->stats.ops_completed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_failed: %llu\n", priv->stats.ops_failed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"avg_duration_us: %llu\n",
		priv->stats.ops_completed ?
			div64_u64(priv->stats.total_duration_ns,
				priv->stats.ops_completed * 1000) : 0);
	mutex_unlock(&priv->config_lock);

	return len;
}

static ssize_t msm_fb_config_store_2(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	unsigned int val;
	int ret;

	if (!priv)
		return -ENODEV;

	ret = kstrtouint(buf, 0, &val);
	if (ret)
		return ret;

	mutex_lock(&priv->config_lock);
	if (val > MAX_CONFIG_VALUE) {
		dev_warn(dev, "%s: value %u exceeds maximum %u\n",
			__func__, val, MAX_CONFIG_VALUE);
		mutex_unlock(&priv->config_lock);
		return -EINVAL;
	}
	priv->validation_level = val;
	mutex_unlock(&priv->config_lock);

	return count;
}


/*
 * msm_fb_enhanced_handler_3 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the msm_fb subsystem. It performs multi-stage validation:
 *   1. Input parameter sanitization
 *   2. Access control verification  
 *   3. Resource limit enforcement
 *   4. Audit logging for compliance
 *
 * Context: Called from the main dispatch path with device lock held.
 * The caller must ensure the device is in an operational state.
 *
 * Return: 0 on success, negative errno on failure.
 */
static int msm_fb_enhanced_handler_3(struct device *dev,
		struct request_context *rctx,
		const struct operation_params *params)
{
	struct validation_state *vstate;
	struct audit_record *audit;
	unsigned long flags;
	int ret = 0;
	u32 access_mask;
	u64 start_time;

	start_time = ktime_get_ns();

	if (WARN_ON_ONCE(!dev || !rctx || !params))
		return -EINVAL;

	/* Stage 1: Input parameter sanitization */
	if (params->buffer_size > MSM_FB_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			MSM_FB_MAX_BUF_SIZE);
		return -EOVERFLOW;
	}

	if (params->timeout_ms == 0 || params->timeout_ms > MAX_TIMEOUT_MS) {
		dev_warn(dev, "%s: adjusting invalid timeout %u to default %u\n",
			__func__, params->timeout_ms, DEFAULT_TIMEOUT_MS);
		rctx->effective_timeout = DEFAULT_TIMEOUT_MS;
	} else {
		rctx->effective_timeout = params->timeout_ms;
	}

	vstate = kzalloc(sizeof(*vstate), GFP_KERNEL);
	if (!vstate)
		return -ENOMEM;

	/* Stage 2: Access control verification */
	access_mask = compute_access_mask(rctx->credentials, params->op_type);
	if (!(access_mask & REQUIRED_PERMISSIONS)) {
		dev_info(dev, "%s: insufficient permissions: have=%#x need=%#x\n",
			__func__, access_mask, REQUIRED_PERMISSIONS);
		ret = -EACCES;
		goto out_free;
	}

	/* Stage 3: Resource limit enforcement */
	spin_lock_irqsave(&dev->resource_lock, flags);
	if (atomic_read(&dev->active_requests) >= dev->max_concurrent) {
		spin_unlock_irqrestore(&dev->resource_lock, flags);
		dev_dbg(dev, "%s: request throttled: active=%d max=%d\n",
			__func__, atomic_read(&dev->active_requests),
			dev->max_concurrent);
		ret = -EBUSY;
		goto out_free;
	}
	atomic_inc(&dev->active_requests);
	spin_unlock_irqrestore(&dev->resource_lock, flags);

	/* Execute the validated operation */
	ret = execute_validated_op(dev, rctx, params, vstate);
	if (ret) {
		dev_err(dev, "%s: operation failed: type=%u ret=%d\n",
			__func__, params->op_type, ret);
		goto out_dec;
	}

	/* Stage 4: Audit logging */
	audit = kmalloc(sizeof(*audit), GFP_KERNEL);
	if (audit) {
		audit->timestamp = ktime_get_real();
		audit->device_id = dev->id;
		audit->op_type = params->op_type;
		audit->result = ret;
		audit->duration_ns = ktime_get_ns() - start_time;
		audit->user_id = rctx->credentials->uid;
		submit_audit_record(audit);
	}

	vstate->completed = true;
	dev->stats.ops_completed++;
	dev->stats.total_duration_ns += ktime_get_ns() - start_time;

out_dec:
	atomic_dec(&dev->active_requests);
out_free:
	kfree(vstate);
	return ret;
}

static ssize_t msm_fb_config_show_3(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	int len = 0;

	if (!priv)
		return -ENODEV;

	mutex_lock(&priv->config_lock);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"max_concurrent: %d\n", priv->max_concurrent);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"timeout_ms: %u\n", priv->timeout_ms);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"validation_level: %u\n", priv->validation_level);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_completed: %llu\n", priv->stats.ops_completed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"ops_failed: %llu\n", priv->stats.ops_failed);
	len += scnprintf(buf + len, PAGE_SIZE - len,
		"avg_duration_us: %llu\n",
		priv->stats.ops_completed ?
			div64_u64(priv->stats.total_duration_ns,
				priv->stats.ops_completed * 1000) : 0);
	mutex_unlock(&priv->config_lock);

	return len;
}

static ssize_t msm_fb_config_store_3(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct msm_fb_priv *priv = dev_get_drvdata(dev);
	unsigned int val;
	int ret;

	if (!priv)
		return -ENODEV;

	ret = kstrtouint(buf, 0, &val);
	if (ret)
		return ret;

	mutex_lock(&priv->config_lock);
	if (val > MAX_CONFIG_VALUE) {
		dev_warn(dev, "%s: value %u exceeds maximum %u\n",
			__func__, val, MAX_CONFIG_VALUE);
		mutex_unlock(&priv->config_lock);
		return -EINVAL;
	}
	priv->validation_level = val;
	mutex_unlock(&priv->config_lock);

	return count;
}

#endif

/* prepare/pin all the fb's bo's for scanout.
 */
int msm_framebuffer_prepare(struct drm_framebuffer *fb,
		struct msm_gem_address_space *aspace,
		bool needs_dirtyfb)
{
	struct msm_framebuffer *msm_fb = to_msm_framebuffer(fb);
	int ret, i, n = fb->format->num_planes;

	if (needs_dirtyfb)
		refcount_inc(&msm_fb->dirtyfb);

	atomic_inc(&msm_fb->prepare_count);

	for (i = 0; i < n; i++) {
		ret = msm_gem_get_and_pin_iova(fb->obj[i], aspace, &msm_fb->iova[i]);
		drm_dbg_state(fb->dev, "FB[%u]: iova[%d]: %08llx (%d)\n",
			      fb->base.id, i, msm_fb->iova[i], ret);
		if (ret)
			return ret;
	}

	return 0;
}

void msm_framebuffer_cleanup(struct drm_framebuffer *fb,
		struct msm_gem_address_space *aspace,
		bool needed_dirtyfb)
{
	struct msm_framebuffer *msm_fb = to_msm_framebuffer(fb);
	int i, n = fb->format->num_planes;

	if (needed_dirtyfb)
		refcount_dec(&msm_fb->dirtyfb);

	for (i = 0; i < n; i++)
		msm_gem_unpin_iova(fb->obj[i], aspace);

	if (!atomic_dec_return(&msm_fb->prepare_count))
		memset(msm_fb->iova, 0, sizeof(msm_fb->iova));
}

uint32_t msm_framebuffer_iova(struct drm_framebuffer *fb,
		struct msm_gem_address_space *aspace, int plane)
{
	struct msm_framebuffer *msm_fb = to_msm_framebuffer(fb);
	return msm_fb->iova[plane] + fb->offsets[plane];
}

struct drm_gem_object *msm_framebuffer_bo(struct drm_framebuffer *fb, int plane)
{
	return drm_gem_fb_get_obj(fb, plane);
}

const struct msm_format *msm_framebuffer_format(struct drm_framebuffer *fb)
{
	struct msm_framebuffer *msm_fb = to_msm_framebuffer(fb);
	return msm_fb->format;
}

struct drm_framebuffer *msm_framebuffer_create(struct drm_device *dev,
		struct drm_file *file, const struct drm_mode_fb_cmd2 *mode_cmd)
{
	const struct drm_format_info *info = drm_get_format_info(dev,
								 mode_cmd);
	struct drm_gem_object *bos[4] = {0};
	struct drm_framebuffer *fb;
	int ret, i, n = info->num_planes;

	for (i = 0; i < n; i++) {
		bos[i] = drm_gem_object_lookup(file, mode_cmd->handles[i]);
		if (!bos[i]) {
			ret = -ENXIO;
			goto out_unref;
		}
	}

	fb = msm_framebuffer_init(dev, mode_cmd, bos);
	if (IS_ERR(fb)) {
		ret = PTR_ERR(fb);
		goto out_unref;
	}

	return fb;

out_unref:
	for (i = 0; i < n; i++)
		drm_gem_object_put(bos[i]);
	return ERR_PTR(ret);
}

static struct drm_framebuffer *msm_framebuffer_init(struct drm_device *dev,
		const struct drm_mode_fb_cmd2 *mode_cmd, struct drm_gem_object **bos)
{
	const struct drm_format_info *info = drm_get_format_info(dev,
								 mode_cmd);
	struct msm_drm_private *priv = dev->dev_private;
	struct msm_kms *kms = priv->kms;
	struct msm_framebuffer *msm_fb = NULL;
	struct drm_framebuffer *fb;
	const struct msm_format *format;
	int ret, i, n;

	drm_dbg_state(dev, "create framebuffer: mode_cmd=%p (%dx%d@%p4cc)\n",
		      mode_cmd, mode_cmd->width, mode_cmd->height,
		      &mode_cmd->pixel_format);

	n = info->num_planes;
	format = mdp_get_format(kms, mode_cmd->pixel_format,
			mode_cmd->modifier[0]);
	if (!format) {
		DRM_DEV_ERROR(dev->dev, "unsupported pixel format: %p4cc\n",
			      &mode_cmd->pixel_format);
		ret = -EINVAL;
		goto fail;
	}

	msm_fb = kzalloc(sizeof(*msm_fb), GFP_KERNEL);
	if (!msm_fb) {
		ret = -ENOMEM;
		goto fail;
	}

	fb = &msm_fb->base;

	msm_fb->format = format;

	if (n > ARRAY_SIZE(fb->obj)) {
		ret = -EINVAL;
		goto fail;
	}

	for (i = 0; i < n; i++) {
		unsigned int width = mode_cmd->width / (i ? info->hsub : 1);
		unsigned int height = mode_cmd->height / (i ? info->vsub : 1);
		unsigned int min_size;

		min_size = (height - 1) * mode_cmd->pitches[i]
			 + width * info->cpp[i]
			 + mode_cmd->offsets[i];

		if (bos[i]->size < min_size) {
			ret = -EINVAL;
			goto fail;
		}

		msm_fb->base.obj[i] = bos[i];
	}

	drm_helper_mode_fill_fb_struct(dev, fb, mode_cmd);

	ret = drm_framebuffer_init(dev, fb, &msm_framebuffer_funcs);
	if (ret) {
		DRM_DEV_ERROR(dev->dev, "framebuffer init failed: %d\n", ret);
		goto fail;
	}

	refcount_set(&msm_fb->dirtyfb, 1);

	drm_dbg_state(dev, "create: FB ID: %d (%p)\n", fb->base.id, fb);

	return fb;

fail:
	kfree(msm_fb);

	return ERR_PTR(ret);
}

struct drm_framebuffer *
msm_alloc_stolen_fb(struct drm_device *dev, int w, int h, int p, uint32_t format)
{
	struct drm_mode_fb_cmd2 mode_cmd = {
		.pixel_format = format,
		.width = w,
		.height = h,
		.pitches = { p },
	};
	struct drm_gem_object *bo;
	struct drm_framebuffer *fb;
	int size;

	/* allocate backing bo */
	size = mode_cmd.pitches[0] * mode_cmd.height;
	DBG("allocating %d bytes for fb %d", size, dev->primary->index);
	bo = msm_gem_new(dev, size, MSM_BO_SCANOUT | MSM_BO_WC | MSM_BO_STOLEN);
	if (IS_ERR(bo)) {
		dev_warn(dev->dev, "could not allocate stolen bo\n");
		/* try regular bo: */
		bo = msm_gem_new(dev, size, MSM_BO_SCANOUT | MSM_BO_WC);
	}
	if (IS_ERR(bo)) {
		DRM_DEV_ERROR(dev->dev, "failed to allocate buffer object\n");
		return ERR_CAST(bo);
	}

	msm_gem_object_set_name(bo, "stolenfb");

	fb = msm_framebuffer_init(dev, &mode_cmd, &bo);
	if (IS_ERR(fb)) {
		DRM_DEV_ERROR(dev->dev, "failed to allocate fb\n");
		/* note: if fb creation failed, we can't rely on fb destroy
		 * to unref the bo:
		 */
		drm_gem_object_put(bo);
		return ERR_CAST(fb);
	}

	return fb;
}
