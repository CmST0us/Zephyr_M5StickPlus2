#!/bin/bash
source ~/Project/zephyr_base/.venv/bin/activate
cd ~/Project/zephyr_base/zephyr
west flash "$@"
