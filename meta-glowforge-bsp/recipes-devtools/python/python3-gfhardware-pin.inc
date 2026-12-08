# Copyright 2026 514 LLC d/b/a OpenGlow
# Written by Scott Wiederhold
# SPDX-License-Identifier: MIT

# python3-gfhardware pin. Bump deliberately (AUTOREV is not reproducible);
# keep only SRCREV and PV here - the ForgeFIRM image manifest leaves
# *-pin.inc out of the layer content hash because the component entry
# already identifies the pinned source. The forgefirm-app recipes in
# meta-forgefirm pin the same repository; move both together, SRCREV and
# PV alike.
SRCREV = "c50c01b5457af626b6fa9bcc48831d42b9d0eca4"

# Bump PV with every SRCREV move: the hash-derived package version is not
# monotonic on its own and buildhistory QA fails the build when it sorts
# backwards. PV is forgefirm-app's (forgefirm-app-pin.inc).
PV = "0.1.38+git"
