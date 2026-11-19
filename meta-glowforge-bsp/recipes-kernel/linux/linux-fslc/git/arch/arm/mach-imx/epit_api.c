// SPDX-License-Identifier: GPL-2.0
/**
 * Low-level i.MX6 EPIT API.
 * Copyright 2018-2026 514 LLC d/b/a OpenGlow
 * Written by Scott Wiederhold
 * Portions Copyright (C) 2015-2018 Glowforge, Inc. <opensource@glowforge.com>
 *
 * ForgeFIRM: forward-ported to linux-fslc 6.12, where the platform_driver
 * .remove callback returns void. The API carries what glowforge.ko uses: it
 * offers no interrupt callback and registers no interrupt handler, because
 * the EPIT here paces an SDMA script. The EPIT gate clocks are already
 * provided by 6.12's clk-imx6q.c and imx6qdl-clock.h, so no clock-tree
 * changes are needed here.
 */

#include <linux/platform_data/epit-imx.h>
#include <linux/clk.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/limits.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/mfd/syscon.h>
#include <linux/mfd/syscon/imx6q-iomuxc-gpr.h>

/* Register offsets */
#define EPITCR              0x00  /* control register */
#define EPITSR              0x04  /* status register */
#define EPITLR              0x08  /* load register */
#define EPITCMPR            0x0c  /* compare register */
#define EPITCNR             0x10  /* counter register */

/* Control register bits */
#define EPITCR_EN                 (1 << 0)
#define EPITCR_ENMOD              (1 << 1)
#define EPITCR_OCIEN              (1 << 2)
#define EPITCR_RLD                (1 << 3)
#define EPITCR_PRESC(x)           (((x) & 0xfff) << 4)
#define EPITCR_SWR                (1 << 16)
#define EPITCR_IOVW               (1 << 17)
#define EPITCR_DBGEN              (1 << 18)
#define EPITCR_WAITEN             (1 << 19)
#define EPITCR_RES                (1 << 20)
#define EPITCR_STOPEN             (1 << 21)
#define EPITCR_OM_DISCON          (0 << 22)
#define EPITCR_OM_TOGGLE          (1 << 22)
#define EPITCR_OM_CLEAR           (2 << 22)
#define EPITCR_OM_SET             (3 << 22)
#define EPITCR_CLKSRC_OFF         (0 << 24)
#define EPITCR_CLKSRC_PERIPHERAL  (1 << 24)
#define EPITCR_CLKSRC_REF_HIGH    (2 << 24)
#define EPITCR_CLKSRC_REF_LOW     (3 << 24)

/* Status register bits */
#define EPITSR_OCIF               (1 << 0)

struct epit {
	void __iomem *base;
	struct clk *clk;
	unsigned long rate;
	u32 base_phys;
	int sdma_event;
};

/* The EPIT paces an SDMA script, which clears the status register itself
 * (epit_status_register_address()); no CPU interrupt handler is
 * registered, so there is nothing for a caller to release. */
int epit_init_freerunning(struct epit *epit, epit_cb callback, void *cb_arg)
{
	u32 val;

	if (callback)
		return -EINVAL;
	/* zero out control register */
	__raw_writel(0, epit->base+EPITCR);
	/* clear previous interrupt status */
	__raw_writel(EPITSR_OCIF, epit->base+EPITSR);
	/* set counter reset value */
	__raw_writel(0, epit->base+EPITLR);
	/* zero out compare register */
	__raw_writel(0, epit->base+EPITCMPR);
	/* set mode and clock source; enable interrupt */
	/* peripheral clock is 66MHz */
	val = EPITCR_CLKSRC_REF_HIGH|EPITCR_WAITEN|EPITCR_RLD|EPITCR_OCIEN
		|EPITCR_ENMOD;
	__raw_writel(val, epit->base+EPITCR);
	return 0;
}
EXPORT_SYMBOL(epit_init_freerunning);

u32 epit_hz_to_divisor(struct epit *epit, u32 hz)
{
	u32 divisor;
	/* A 0 Hz request must map to the slowest achievable tick, never a
	 * fast one: EPITLR = 0 is degenerate under RLD with EPITCMPR = 0
	 * (reload equals compare), i.e. the fastest rate the timer can
	 * produce. The same degenerate value falls out of the integer
	 * division for any hz above the clock rate, so clamp that side to
	 * the fastest legal divisor instead. */
	if (hz == 0) {
		return U32_MAX;
	}
	divisor = epit->rate/hz;
	return (divisor > 0) ? divisor : 1;
}
EXPORT_SYMBOL(epit_hz_to_divisor);

void epit_start(struct epit *epit, u32 divisor)
{
	u32 val;
	/* clear previous interrupt status */
	__raw_writel(EPITSR_OCIF, epit->base+EPITSR);
	/* set divisor */
	__raw_writel(divisor, epit->base+EPITLR);
	/* start counting */
	val = __raw_readl(epit->base+EPITCR);
	val |= EPITCR_EN;
	__raw_writel(val, epit->base+EPITCR);
}
EXPORT_SYMBOL(epit_start);

void epit_start_hz(struct epit *epit, u32 hz)
{
	epit_start(epit, epit_hz_to_divisor(epit, hz));
}
EXPORT_SYMBOL(epit_start_hz);

void epit_stop(struct epit *epit)
{
	/* stop counting */
	u32 val = __raw_readl(epit->base+EPITCR);
	val &= ~EPITCR_EN;
	__raw_writel(val, epit->base+EPITCR);
}
EXPORT_SYMBOL(epit_stop);

void epit_set_divisor(struct epit *epit, u32 divisor)
{
	__raw_writel(divisor, epit->base+EPITLR);
}
EXPORT_SYMBOL(epit_set_divisor);

void epit_set_hz(struct epit *epit, u32 hz)
{
	epit_set_divisor(epit, epit_hz_to_divisor(epit, hz));
}
EXPORT_SYMBOL(epit_set_hz);

int epit_sdma_event(struct epit *epit)
{
	return epit->sdma_event;
}
EXPORT_SYMBOL(epit_sdma_event);

u32 epit_status_register_address(struct epit *epit)
{
	return epit->base_phys+EPITSR;
}
EXPORT_SYMBOL(epit_status_register_address);

struct epit *epit_get(struct device_node *np)
{
	struct platform_device *pdev = of_find_device_by_node(np);
	struct epit *epit = NULL;
	if (!pdev) { return NULL; }
	epit = platform_get_drvdata(pdev);
	/* The lookup took a device reference; the epit lives as long as its
	 * driver stays bound, so the reference is not what keeps it alive. */
	put_device(&pdev->dev);
	return epit;
}
EXPORT_SYMBOL(epit_get);

static ssize_t status_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct epit *epit = platform_get_drvdata(pdev);
	return scnprintf(buf, PAGE_SIZE,
		"CR=%04x SR=%04x LR=%04x CMPR=%04x CNR=%04x\n",
		__raw_readl(epit->base+EPITCR),
		__raw_readl(epit->base+EPITSR),
		__raw_readl(epit->base+EPITLR),
		__raw_readl(epit->base+EPITCMPR),
		__raw_readl(epit->base+EPITCNR)
	);
}
static DEVICE_ATTR(status, S_IRUSR, status_show, NULL);

static int epit_probe(struct platform_device *pdev)
{
	struct epit *epit;
	struct device_node *np = pdev->dev.of_node;

	/* allocate driver data */
	epit = devm_kzalloc(&pdev->dev, sizeof(*epit), GFP_KERNEL);
	if (!epit) {
		return -ENOMEM;
	}
	platform_set_drvdata(pdev, epit);

	/* map registers */
	epit->base = devm_ioremap_resource(&pdev->dev, pdev->resource);
	if (unlikely(IS_ERR(epit->base))) {
		return PTR_ERR(epit->base);
	}
	epit->base_phys = pdev->resource->start;

	/* get clock */
	epit->clk = of_clk_get(np, 0);
	if (IS_ERR(epit->clk)) {
		return -EINVAL;
	}
	clk_prepare_enable(epit->clk);

	/* get SDMA event */
	if (unlikely(of_property_read_u32(np, "sdma-event",
		&epit->sdma_event) != 0)) {
		epit->sdma_event = -1;
	}
	/* event may need to be explicitly selected */
	if (of_find_property(np, "sdma-event-select", NULL)) {
		struct of_phandle_args args;
		if (of_parse_phandle_with_fixed_args(np,
		  "sdma-event-select", 3, 0, &args) == 0) {
			struct regmap *gpr = syscon_node_to_regmap(args.np);
			if (!IS_ERR(gpr)) {
				regmap_update_bits(gpr,
					args.args[0],
					args.args[1],
					args.args[2]);
			} else {
				dev_err(&pdev->dev, "regmap not found, "
					"cannot enable SDMA event\n");
			}
			of_node_put(args.np);
		} else {
			dev_err(&pdev->dev, "invalid sdma-event-select params");
		}
	}

	/* zero out control register and clear previous interrupt status */
	__raw_writel(0, epit->base+EPITCR);
	__raw_writel(EPITSR_OCIF, epit->base+EPITSR);

	epit->rate = clk_get_rate(epit->clk);
	dev_info(&pdev->dev, "rate=%ld, sdma_event=%d\n",
		epit->rate, epit->sdma_event);

	/* Create SYSFS entry for debugging purposes */
	if (device_create_file(&pdev->dev, &dev_attr_status))
		dev_warn(&pdev->dev, "epit: no status attribute\n");

	return 0;
}

static void epit_remove(struct platform_device *pdev)
{
	/* all resources released by devm */
	struct epit *epit = platform_get_drvdata(pdev);
	epit_stop(epit);
	clk_disable_unprepare(epit->clk);
}

static const struct of_device_id epit_dt_ids[] = {
	{ .compatible = "fsl,imx6qdl-epit" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, epit_dt_ids);

/*
 * No unbind through sysfs: glowforge.ko keeps the struct epit that
 * epit_get() returns, and an unbind would free it under the module.
 */
static struct platform_driver epit_driver = {
	.driver = {
		.name = "epit",
		.owner = THIS_MODULE,
		.of_match_table = epit_dt_ids,
		.suppress_bind_attrs = true
	},
	.probe = epit_probe,
	.remove = epit_remove
};
module_platform_driver(epit_driver);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Scott Wiederhold <s.e.wiederhold@gmail.com>");
