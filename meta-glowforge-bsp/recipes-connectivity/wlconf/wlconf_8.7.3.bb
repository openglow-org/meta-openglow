DESCRIPTION = "The board's WL18xx configuration file, written by TI's wlconf"
HOMEPAGE = "https://github.com/TI-OpenLink/ti-utils"

# The vendored tarball is TI's WiLink8 utilities release R8.7 SP3
# (18xx-ti-utils-R8.7_SP3; its README names github.com/TI-OpenLink/ti-utils
# as the project repository), sha256
# 5189a76aeeefb34e7efc5ef8199e259ec394a6276d0f1b36ce0c0adf6884ad8e.
# It carries three license regimes:
#   - wlconf/ (this recipe's whole build set: the wlconf tool, its
#     struct/dictionary data, and default.conf with the wl18xx-conf binary
#     generated from it): GPL-2.0-only, notice in wlconf/README.
#   - the calibrator and other utilities at the tarball root: BSD-3-Clause
#     (COPYING). Not built, not installed.
#   - hw/firmware/: TI wl12xx firmware images under the TI TSPA license
#     (hw/firmware/LICENCE, binary-only, no reverse engineering). Not
#     installed; nothing from that directory reaches the image.
# LICENSE lists everything the unpacked source contains so the license
# manifest and the source archive are honest; the packaged output, the
# configuration file written from default.conf, is GPL-2.0-only.
LICENSE = "GPL-2.0-only & BSD-3-Clause & TI-TSPA"
LICENSE:${PN} = "GPL-2.0-only"
LIC_FILES_CHKSUM = " 	file://README;beginline=1;endline=21;md5=adc05a1903d3f107f85c90328e3a9438 	file://../COPYING;md5=4725015cb0be7be389cf06deeae3683d 	file://../hw/firmware/LICENCE;md5=ba590e1d103f891d0151609046aef9e8 "

SRC_URI = "file://18xx-ti-utils-R8.7_SP3.tar.gz \
           file://glowforge-wl18xx.conf"

S = "${WORKDIR}/18xx-ti-utils-R8.7_SP3/wlconf"

# wlconf runs at build time only, so it is built for the build host; the
# image gets the file it writes, not the tool.
EXTRA_OEMAKE = "CC='${BUILD_CC}' CFLAGS='${BUILD_CFLAGS}' LDFLAGS='${BUILD_LDFLAGS}'"

# The board's file: TI's default with the board's values
# (glowforge-wl18xx.conf). default.conf is the default's source: -D writes
# it to wl18xx-conf-default.bin, and -C applies the board's values to that.
# -D computes the header checksum over a field it never initialized, so -X
# reads past that checksum, and -C writes the correct one. wlconf's exit
# status is not reliable either (a successful write returns an
# uninitialized value), so the file is judged by its content: its sha256
# names exactly the default plus the board's values, and a file that
# differs in any byte fails the build. The driver loads only a file of its
# own configuration size, 1229 bytes, with the header's magic and version.
WL18XX_CONF_SHA256 = "19dea2ad00ec058c25b9031938e4f5be9064e83b0865236d1735172680a9d420"

do_compile() {
	oe_runmake
	rm -f wl18xx-conf.bin
	./wlconf -D || true
	./wlconf -X -i wl18xx-conf-default.bin -o wl18xx-conf.bin \
		-C ${WORKDIR}/glowforge-wl18xx.conf || true
	[ -f wl18xx-conf.bin ] || bbfatal "wlconf wrote no wl18xx-conf.bin"
	sum=$(sha256sum wl18xx-conf.bin | cut -d' ' -f1)
	[ "$sum" = "${WL18XX_CONF_SHA256}" ] || \
		bbfatal "wl18xx-conf.bin is not the board's configuration: sha256 $sum, expected ${WL18XX_CONF_SHA256}"
}

do_install() {
	install -d ${D}${nonarch_base_libdir}/firmware/ti-connectivity
	install -m 0644 wl18xx-conf.bin ${D}${nonarch_base_libdir}/firmware/ti-connectivity/wl18xx-conf.bin
}

FILES:${PN} = "${nonarch_base_libdir}/firmware/ti-connectivity/wl18xx-conf.bin"

# The board's own configuration: a machine-specific data file.
PACKAGE_ARCH = "${MACHINE_ARCH}"
COMPATIBLE_MACHINE = "glowforge"
