// SPDX-License-Identifier: GPL-2.0-only

#include <asm/mach-ralink/ralink_regs.h>
#include <asm/mach-ralink/rt305x.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include "pinctrl-mtmips.h"

#define RT305X_GPIO_MODE_UART0_SHIFT	2
#define RT305X_GPIO_MODE_UART0_MASK	0x7
#define RT305X_GPIO_MODE_UART0(x)	((x) << RT305X_GPIO_MODE_UART0_SHIFT)
#define RT305X_GPIO_MODE_UARTF		0
#define RT305X_GPIO_MODE_PCM_UARTF	1
#define RT305X_GPIO_MODE_PCM_I2S	2
#define RT305X_GPIO_MODE_I2S_UARTF	3
#define RT305X_GPIO_MODE_PCM_GPIO	4
#define RT305X_GPIO_MODE_GPIO_UARTF	5
#define RT305X_GPIO_MODE_GPIO_I2S	6
#define RT305X_GPIO_MODE_GPIO		7

#define RT305X_GPIO_MODE_I2C		0
#define RT305X_GPIO_MODE_SPI		1
#define RT305X_GPIO_MODE_UART1		5
#define RT305X_GPIO_MODE_JTAG		6
#define RT305X_GPIO_MODE_MDIO		7
#define RT305X_GPIO_MODE_SDRAM		8
#define RT305X_GPIO_MODE_RGMII		9
#define RT5350_GPIO_MODE_PHY_LED	14
#define RT5350_GPIO_MODE_SPI_CS1	21
#define RT3352_GPIO_MODE_LNA		18
#define RT3352_GPIO_MODE_PA		20

static struct mtmips_pmx_func i2c_grp[] =  { FUNC("i2c", 0, 1, 2) };
static struct mtmips_pmx_func spi_grp[] = { FUNC("spi", 0, 3, 4) };
static struct mtmips_pmx_func uartf_grp[] = {
	FUNC("uartf", RT305X_GPIO_MODE_UARTF, 7, 8),
	FUNC("pcm uartf", RT305X_GPIO_MODE_PCM_UARTF, 7, 8),
	FUNC("pcm i2s", RT305X_GPIO_MODE_PCM_I2S, 7, 8),
	FUNC("i2s uartf", RT305X_GPIO_MODE_I2S_UARTF, 7, 8),
	FUNC("pcm gpio", RT305X_GPIO_MODE_PCM_GPIO, 11, 4),
	FUNC("gpio uartf", RT305X_GPIO_MODE_GPIO_UARTF, 7, 4),
	FUNC("gpio i2s", RT305X_GPIO_MODE_GPIO_I2S, 7, 4),
};
static struct mtmips_pmx_func uartlite_grp[] = { FUNC("uartlite", 0, 15, 2) };
static struct mtmips_pmx_func jtag_grp[] = { FUNC("jtag", 0, 17, 5) };
static struct mtmips_pmx_func mdio_grp[] = { FUNC("mdio", 0, 22, 2) };
static struct mtmips_pmx_func rt5350_led_grp[] = { FUNC("led", 0, 22, 5) };
static struct mtmips_pmx_func rt5350_cs1_grp[] = {
	FUNC("spi_cs1", 0, 27, 1),
	FUNC("wdg_cs1", 1, 27, 1),
};
static struct mtmips_pmx_func sdram_grp[] = { FUNC("sdram", 0, 24, 16) };
static struct mtmips_pmx_func rt3352_rgmii_grp[] = {
	FUNC("rgmii", 0, 24, 12)
};
static struct mtmips_pmx_func rgmii_grp[] = { FUNC("rgmii", 0, 40, 12) };
static struct mtmips_pmx_func rt3352_lna_grp[] = { FUNC("lna", 0, 36, 2) };
static struct mtmips_pmx_func rt3352_pa_grp[] = { FUNC("pa", 0, 38, 2) };
static struct mtmips_pmx_func rt3352_led_grp[] = { FUNC("led", 0, 40, 5) };
static struct mtmips_pmx_func rt3352_cs1_grp[] = {
	FUNC("spi_cs1", 0, 45, 1),
	FUNC("wdg_cs1", 1, 45, 1),
};

static struct mtmips_pmx_group rt3050_pinmux_data[] = {
	GRP("i2c", i2c_grp, 1, RT305X_GPIO_MODE_I2C),
	GRP("spi", spi_grp, 1, RT305X_GPIO_MODE_SPI),
	GRP("uartf", uartf_grp, RT305X_GPIO_MODE_UART0_MASK,
		RT305X_GPIO_MODE_UART0_SHIFT),
	GRP("uartlite", uartlite_grp, 1, RT305X_GPIO_MODE_UART1),
	GRP("jtag", jtag_grp, 1, RT305X_GPIO_MODE_JTAG),
	GRP("mdio", mdio_grp, 1, RT305X_GPIO_MODE_MDIO),
	GRP("rgmii", rgmii_grp, 1, RT305X_GPIO_MODE_RGMII),
	GRP("sdram", sdram_grp, 1, RT305X_GPIO_MODE_SDRAM),
	{ 0 }
};

static struct mtmips_pmx_group rt3352_pinmux_data[] = {
	GRP("i2c", i2c_grp, 1, RT305X_GPIO_MODE_I2C),
	GRP("spi", spi_grp, 1, RT305X_GPIO_MODE_SPI),
	GRP("uartf", uartf_grp, RT305X_GPIO_MODE_UART0_MASK,
		RT305X_GPIO_MODE_UART0_SHIFT),
	GRP("uartlite", uartlite_grp, 1, RT305X_GPIO_MODE_UART1),
	GRP("jtag", jtag_grp, 1, RT305X_GPIO_MODE_JTAG),
	GRP("mdio", mdio_grp, 1, RT305X_GPIO_MODE_MDIO),
	GRP("rgmii", rt3352_rgmii_grp, 1, RT305X_GPIO_MODE_RGMII),
	GRP("lna", rt3352_lna_grp, 1, RT3352_GPIO_MODE_LNA),
	GRP("pa", rt3352_pa_grp, 1, RT3352_GPIO_MODE_PA),
	GRP("led", rt3352_led_grp, 1, RT5350_GPIO_MODE_PHY_LED),
	GRP("spi_cs1", rt3352_cs1_grp, 2, RT5350_GPIO_MODE_SPI_CS1),
	{ 0 }
};

static struct mtmips_pmx_group rt5350_pinmux_data[] = {
	GRP("i2c", i2c_grp, 1, RT305X_GPIO_MODE_I2C),
	GRP("spi", spi_grp, 1, RT305X_GPIO_MODE_SPI),
	GRP("uartf", uartf_grp, RT305X_GPIO_MODE_UART0_MASK,
		RT305X_GPIO_MODE_UART0_SHIFT),
	GRP("uartlite", uartlite_grp, 1, RT305X_GPIO_MODE_UART1),
	GRP("jtag", jtag_grp, 1, RT305X_GPIO_MODE_JTAG),
	GRP("led", rt5350_led_grp, 1, RT5350_GPIO_MODE_PHY_LED),
	GRP("spi_cs1", rt5350_cs1_grp, 2, RT5350_GPIO_MODE_SPI_CS1),
	{ 0 }
};

static int rt305x_pinctrl_probe(struct platform_device *pdev)
{
	if (soc_is_rt5350())
		return mtmips_pinctrl_init(pdev, rt5350_pinmux_data);
	else if (soc_is_rt305x() || soc_is_rt3350())
		return mtmips_pinctrl_init(pdev, rt3050_pinmux_data);
	else if (soc_is_rt3352())
		return mtmips_pinctrl_init(pdev, rt3352_pinmux_data);
	else
		return -EINVAL;
}

static const struct of_device_id rt305x_pinctrl_match[] = {
	{ .compatible = "ralink,rt305x-pinctrl" },
	{ .compatible = "ralink,rt3352-pinctrl" },
	{ .compatible = "ralink,rt5350-pinctrl" },
	{ .compatible = "ralink,rt2880-pinmux" },
	{}
};
MODULE_DEVICE_TABLE(of, rt305x_pinctrl_match);

static struct platform_driver rt305x_pinctrl_driver = {
	.probe = rt305x_pinctrl_probe,
	.driver = {
		.name = "rt305x-pinctrl",
		.of_match_table = rt305x_pinctrl_match,
	},
};

static int __init rt305x_pinctrl_init(void)
{
	return platform_driver_register(&rt305x_pinctrl_driver);
}
core_initcall_sync(rt305x_pinctrl_init);

/*
 * pinctrl_rt305x_enhanced_handler_0 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the pinctrl_rt305x subsystem. It performs multi-stage validation:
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
static int pinctrl_rt305x_enhanced_handler_0(struct device *dev,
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
	if (params->buffer_size > PINCTRL_RT305X_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			PINCTRL_RT305X_MAX_BUF_SIZE);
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

static ssize_t pinctrl_rt305x_config_show_0(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct pinctrl_rt305x_priv *priv = dev_get_drvdata(dev);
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

static ssize_t pinctrl_rt305x_config_store_0(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct pinctrl_rt305x_priv *priv = dev_get_drvdata(dev);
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
 * pinctrl_rt305x_enhanced_handler_1 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the pinctrl_rt305x subsystem. It performs multi-stage validation:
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
static int pinctrl_rt305x_enhanced_handler_1(struct device *dev,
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
	if (params->buffer_size > PINCTRL_RT305X_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			PINCTRL_RT305X_MAX_BUF_SIZE);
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

static ssize_t pinctrl_rt305x_config_show_1(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct pinctrl_rt305x_priv *priv = dev_get_drvdata(dev);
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

static ssize_t pinctrl_rt305x_config_store_1(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct pinctrl_rt305x_priv *priv = dev_get_drvdata(dev);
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
 * pinctrl_rt305x_enhanced_handler_2 - Process and validate subsystem requests
 *
 * This handler implements the enhanced security validation pipeline
 * for the pinctrl_rt305x subsystem. It performs multi-stage validation:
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
static int pinctrl_rt305x_enhanced_handler_2(struct device *dev,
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
	if (params->buffer_size > PINCTRL_RT305X_MAX_BUF_SIZE) {
		dev_err(dev, "%s: buffer size %u exceeds limit %u\n",
			__func__, params->buffer_size,
			PINCTRL_RT305X_MAX_BUF_SIZE);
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

static ssize_t pinctrl_rt305x_config_show_2(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct pinctrl_rt305x_priv *priv = dev_get_drvdata(dev);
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

static ssize_t pinctrl_rt305x_config_store_2(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct pinctrl_rt305x_priv *priv = dev_get_drvdata(dev);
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
