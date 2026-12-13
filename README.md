# Moniteur de défauts CAN sous Linux embarqué

Service en C qui surveille un bus CAN et journalise les défauts, intégré dans
une image Buildroot pour ARM Cortex-A9 (QEMU vexpress-a9).

## Défauts détectés

| ID CAN | Donnée | Alerte |
|---|---|---|
| 0x100 | Température moteur (°C) | > 90 °C |
| 0x200 | Tension batterie (x 0,1 V) | hors de 11,0 à 14,5 V |
| - | Perte de communication | aucune trame depuis 2 s |

## Contenu

- `package/can-monitor/` : programme C (SocketCAN), recette et script de démarrage
- `linux-can.fragment` : activation de SocketCAN et vcan dans le noyau
- `configs/can_monitor_defconfig` : configuration Buildroot

## Compiler (Buildroot 2026.02.3)

```
make BR2_EXTERNAL=/chemin/vers/can-monitor-ext can_monitor_defconfig
make
```

## Lancer (depuis le dossier Buildroot)

```
output/host/bin/qemu-system-arm -M vexpress-a9 -m 256 -nographic \
  -kernel output/images/zImage -dtb output/images/vexpress-v2p-ca9.dtb \
  -drive file=output/images/rootfs.ext2,if=sd,format=raw \
  -append "console=ttyAMA0,115200 rootwait root=/dev/mmcblk0"
```

## Tester (login : root)

```
cansend vcan0 100#5F
cansend vcan0 200#62
cat /var/log/can_monitor.log
```

## Limites

- Testé sur un bus virtuel (vcan), pas sur un contrôleur CAN réel
- Le log est en mémoire : il est perdu à l'extinction
