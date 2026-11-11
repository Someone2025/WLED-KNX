# Host tests (PC, no ESP32 needed)

Logic tests for the per-segment objects, start/stop dimming, the GA plan from the guide and the
central switching GAs / bus clock (`test_central_clock`).
They compile the usermod against minimal stub headers (`stub/`) – no network, no hardware.

```sh
cd usermods/KNX_IP
for t in test_seg test_dim test_plan test_mem test_central_clock; do
  g++ -std=gnu++17 -I test_host/stub -I . test_host/$t.cpp \
      usermod_knx_ip_segments.cpp usermod_knx_ip_dimming.cpp usermod_knx_ip_central_clock.cpp esp-knx-ip.cpp \
      esp-knx-ip-conversion.cpp usermod_knx_ip.cpp knx-ip-secure.cpp -lmbedcrypto -o /tmp/$t && /tmp/$t | grep -v '^\[KNX'
done
```

KNX IP Secure (needs mbedTLS, e.g. `apt install libmbedtls-dev`):

```sh
g++ -std=gnu++17 -I . test_host/test_secure.cpp knx-ip-secure.cpp -lmbedcrypto -o /tmp/test_secure && /tmp/test_secure
g++ -std=gnu++17 -I test_host/stub -I . test_host/test_secure_core.cpp esp-knx-ip.cpp \
    esp-knx-ip-conversion.cpp knx-ip-secure.cpp -lmbedcrypto -o /tmp/test_secure_core && /tmp/test_secure_core | grep -v '^\[KNX'
```
