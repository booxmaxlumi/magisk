#!/system/bin/sh
# Magisk runs this at every boot. The front button of the Onyx Boox Max Lumi is key code 158 (KEY_BACK) of the input
# device qpnp_pon; held for 0.4 s it wakes the device.
MODDIR=${0%/*}
"$MODDIR/boox-frontbutton-wake" qpnp_pon 158 0.4 > "$MODDIR/boox-frontbutton-wake.log" 2>&1 &
