SUMMARY = "A small collection of utilities to aid in firmware development for the Glowforge laser cutter."

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=4625c3414a4bdf4a9d0b1388ae1be565"

# gfutilities install_requires: requests, urllib3, websocket-client.
# gfutilities imports its WSS service, which uses websocket-client, at
# package load, so anything that imports it (python3-gfhardware among
# them) fails with ModuleNotFoundError: 'websocket' unless websocket-client
# is installed.
RDEPENDS:${PN} += "\
    ${PYTHON_PN}-requests \
    ${PYTHON_PN}-urllib3 \
    ${PYTHON_PN}-websocket-client \
    "
# The standard-library packages the modules import.
RDEPENDS:${PN} += " \
    ${PYTHON_PN}-core \
    ${PYTHON_PN}-datetime \
    ${PYTHON_PN}-io \
    ${PYTHON_PN}-json \
    ${PYTHON_PN}-logging \
    ${PYTHON_PN}-threading \
"
