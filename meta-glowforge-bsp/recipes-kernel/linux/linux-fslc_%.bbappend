# ForgeFIRM: the Glowforge factory board on linux-fslc 6.12 (mainline).
#
# The factory board runs an NXP vendor kernel (linux-imx 4.14.98) with a set of
# out-of-tree changes. Each one the board needs is re-derived against mainline
# 6.12 as a patch below, never applied as the old 4.14 patch; the ones mainline
# already covers (the OV5648 sensor, the LIS2HH12 accelerometer) bind to in-tree
# drivers, and the bus-frequency scaling disable has no mainline counterpart to
# disable. The config fragment names the board's kernel; the device tree and
# its patches are described in place.
#
# Scoped to MACHINE=glowforge so other boards building linux-fslc are unaffected.

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

# Config fragment + the device tree (overlaid into arch/arm/boot/dts/nxp/imx via
# file://git/) + the Makefile hook that registers glowforge.dtb, the EPIT/SDMA
# motion-path exposes, the spi-imx PIC inter-word delay (0004, re-derived from
# the factory 4.14 "Add delay to SPI"), the SDMA live-feed hardening (0008),
# the laser-PWM extra prescaler (0009, factory 1001: the ~40 kHz laser
# carrier; not audio-scoped), the capture-queue cache-hint opt-in (0010,
# lets forgectrl request CPU-cached capture buffers), and the three OV8856
# changes the 8 MP "HD" camera modules need (0011 get_mbus_config, the same
# gap 0006 closes for ov5648, 0012 the 24 MHz xvclk the board's sensor
# oscillator runs at, and 0013 the 2-lane RAW8 modes that put full resolution
# inside this SoC's 1 Gbps/lane CSI-2 receiver), and the spi-imx quiet
# fallback to PIO when a controller describes no DMA channels (0014; the PIC's
# ecspi2 has none on purpose), wlcore asking for its optional NVS file
# without a loader warning (0015; the rootfs ships none, the MAC is fused),
# and kernel TLS keeping each record it sends in cache lines of its own
# (0016; the CAAM writes AES-GCM ciphertext by DMA without snooping the
# caches, and a line shared with the next record would lose the
# ciphertext's last bytes), and the SDMA driver holding channel 0 after a
# timed-out transfer until it reads stopped (0017; the transfer is not
# stopped and can still land, and the next one shares its descriptor), and
# two more camera changes: ov5648 identifying its sensor at probe (0018; a
# camera node lists both sensors and binds the driver whose chip answers)
# and the OV8856 red and blue balance controls (0019; white balance in the
# sensor, as on ov5648).
# The factory audio buzzer driver is not part of ForgeFIRM.
SRC_URI:append:glowforge = " \
    file://glowforge.cfg \
    file://git/ \
    file://0001-arm-dts-imx-register-glowforge-dtb.patch \
    file://0002-mach-imx-add-glowforge-epit-api.patch \
    file://0003-imx-sdma-expose-glowforge-api.patch \
    file://0004-spi-imx-glowforge-pic-periodreg-delay.patch \
    file://0005-media-video-mux-forward-get_mbus_config.patch \
    file://0006-media-ov5648-implement-get_mbus_config.patch \
    file://0007-media-imx6-mipi-csi2-link-freq-behind-mux.patch \
    file://0008-imx-sdma-preallocate-glowforge-datamem-bounce.patch \
    file://0009-pwm-imx27-glowforge-extra-prescale.patch \
    file://0010-media-imx-capture-allow-cache-hints.patch \
    file://0011-media-ov8856-implement-get_mbus_config.patch \
    file://0012-media-ov8856-24mhz-xvclk.patch \
    file://0013-media-ov8856-2-lane-raw8-modes.patch \
    file://0014-spi-imx-no-dma-described-is-not-an-error.patch \
    file://0015-wlcore-nvs-is-optional-request-it-without-a-warning.patch \
    file://0016-net-tls-keep-each-tx-record-in-cache-lines-of-its-own.patch \
    file://0017-imx-sdma-hold-channel-0-after-a-timeout.patch \
    file://0018-media-ov5648-identify-the-sensor-at-probe.patch \
    file://0019-media-ov8856-red-and-blue-balance-controls.patch \
"

# Debug kernel (item: debug-kernel checks). The lock-correctness fragment
# is added only when FORGEFIRM_KERNEL_DEBUG = "1" (the kas debug variant),
# so a release or a normal dev build carries none of its runtime cost. A
# one-time drill image boots this to run the module load/unload and
# forced-defer drills, then the real image is flashed.
SRC_URI:append:glowforge = "${@' file://glowforge-debug.cfg' if d.getVar('FORGEFIRM_KERNEL_DEBUG') == '1' else ''}"

# (KERNEL_DEVICETREE = nxp/imx/glowforge.dtb is set in conf/machine/glowforge.conf.)

# Every CONFIG_ line of the configuration fragments in SRC_URI must be in the
# built .config as written, a "# CONFIG_X is not set" line included: a line
# that did not land fails the build. kernel-yocto's own audit only warns at
# KCONF_AUDIT_LEVEL 1, and its error level also fails on the
# defconfig's own invalid symbols, so the check is this one.
python do_kernel_configcheck:append:glowforge() {
    import re
    line_re = re.compile(r'^(CONFIG_[A-Za-z0-9_]+=.*|# CONFIG_[A-Za-z0-9_]+ is not set)$')
    with open(os.path.join(d.getVar('B'), '.config')) as f:
        built = set(l.rstrip('\n') for l in f)
    missed = []
    for url in (d.getVar('SRC_URI') or '').split():
        if not url.startswith('file://'):
            continue
        name = bb.fetch2.decodeurl(url)[2]
        if not name.endswith('.cfg'):
            continue
        with open(os.path.join(d.getVar('WORKDIR'), name)) as f:
            for n, l in enumerate(f, 1):
                l = l.rstrip('\n')
                if line_re.match(l) and l not in built:
                    missed.append('%s:%d: %s' % (name, n, l))
    if missed:
        bb.fatal('[kernel config]: fragment lines that did not land in .config:\n' + '\n'.join(missed))
}
