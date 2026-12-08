# ESP32 MQTT Relay Controller

A Wi-Fi relay prototype built around an ESP32 and MQTT. The bench firmware controls two active-low relay outputs. The editable KiCad project explores a four-channel relay board based on the ESP32-WROOM-32.

![3D view of the ESP32 four-channel relay PCB](https://github.com/user-attachments/assets/cd3fd605-c4e3-47ab-8abd-e30e9a45df7e)

## Bench demo

The browser controls toggle two relays on the perfboard prototype. The relay LEDs show each output state.

https://github.com/user-attachments/assets/921e743b-ac62-43ed-83d3-2abc93919bd2

## Hardware design

### PCB layout

![Routed KiCad PCB layout for the four-channel relay controller](https://github.com/user-attachments/assets/16b3adda-3bec-4f26-b626-939dd05d9f2b)

### Schematic

![KiCad schematic for the ESP32 relay controller and power supply](https://github.com/user-attachments/assets/6d712bfd-144a-442f-997f-ce93d17fd089)

The KiCad board routes channels 1–4 to active-high drivers on GPIO12, GPIO14, GPIO27, and GPIO26. The two active-low bench outputs use GPIO21 and GPIO19. The four-channel PCB needs its own firmware pin map and polarity settings. [KiCad project](hardware/smartRelay.kicad_pro)

> **PCB status.** This archived layout has unresolved electrical and design-rule errors. The AC input fuse footprint references a 16 V-rated PTC. Review the input protection and PCB layout before fabrication or connection to mains. [Bourns MF-RHT datasheet](https://www.bourns.com/docs/product-datasheets/mf-rht.pdf#page=1)

## Bench firmware

The ESP-IDF 5.4 project controls the two-relay bench setup. It accepts commands on one configured MQTT topic and checks the payload before changing an output. Network control starts disabled. [Firmware source](firmware/main/main.c)

```sh
cd firmware
idf.py set-target esp32
idf.py menuconfig
idf.py build
```

In **Bench relay configuration**, enter local Wi-Fi settings and the address and credentials of an authenticated MQTT broker on an isolated bench network. Enable Wi-Fi and MQTT control when those settings are ready.

## Node-RED bench log

This terminal capture records an earlier Node-RED MQTT connection test, including its TLS configuration messages.

![Node-RED terminal log from the relay prototype bench test](https://github.com/user-attachments/assets/5eaf36fc-1f05-44d8-99cf-c362f36a3b52)
