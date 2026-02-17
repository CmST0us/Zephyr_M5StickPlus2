#!/bin/bash
source ~/Project/zephyr_base/.venv/bin/activate
cd ~/Project/zephyr_base/zephyr
west build -p always -b m5stickc_plus2/esp32/procpu ~/Project/Embedded_Project/Zephyr_M5StickPlus2 
