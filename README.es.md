# pico-intellivision

[In English](README.md)

La Mattel Intellivision en un RP2350, para pico-bootLoader, con la voz del Intellivoice y el ECS. Se han probado 28 cartuchos.

<img src="docs/intellivision.png" width="400"> 

## Placa

Una **Waveshare RP2350-PiZero** (HW_CONFIG 7) con 8 MB de PSRAM soldados, con [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader). Es la unica placa en la que se ha probado. El codigo tambien compila para las placas HSTX de Frank, pero ahi no lo ha probado nadie todavia.

La imagen sale por HDMI, o por una pantalla ILI9341 si esta conectada: [cableado y tactil](https://github.com/SolverTwins/pico-bootLoader-extra/blob/main/docs/SCREEN.es.md).

**Overclock:** 504 MHz a 1,70 V, muy por encima de los limites oficiales del RP2350. No todos los chips lo aguantan. Lo usas bajo tu responsabilidad.

## Instalar

1. Prepara la tarjeta con [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader).
2. Lo mas facil es el paquete completo de [pico-bootLoader-extra](https://github.com/SolverTwins/pico-bootLoader-extra/releases): lleva este programa, su dibujo en el menu y un script de Windows que copia tus juegos a su carpeta.
3. A mano: copia el `.uf2` en `/emu/7` de la tarjeta y anade su linea a `/emu/console.txt`:

```
picoIntellivision;intv;Intellivision
```

## Archivos en la tarjeta

| Archivo | Donde |
|---|---|
| `exec.bin` y `grom.bin`, las ROM de la consola | `/BIOS` |
| `sp0256-012.bin`: la voz, solo para los juegos de Intellivoice | `/BIOS` |
| `ecs.bin`, o `ecs_rom.20`, `.70` y `.e0`: solo para los pocos juegos del ECS | `/BIOS` |
| Cartuchos: `.int`, `.bin`, `.rom`, `.itv`, o un `.zip` con uno | `/roms/INTV` |

## Mandos

| Mando | Intellivision |
|---|---|
| Cruceta | Disco |
| A | Boton de accion de arriba |
| B, X | Botones de abajo a la izquierda y a la derecha |
| START | Enter |
| L | 1 |
| SELECT | Ensena el teclado numerico: la cruceta mueve y A pulsa |
| SELECT + START | Ajustes, y salir del juego |
| START + A | Imagenes por segundo |

## Estado

Probado en la RP2350-PiZero por Jose el 31 de diciembre de 2026. En el PC arrancan 28 de 29 cartuchos; el otro, *Dreadnaught Factor [a1]*, es una copia danada y sus otras versiones van. Casi todos los juegos preguntan algo al empezar: 1 y Enter. Si un juego no te hace caso, cambia *Controller* en los ajustes: algunos usan el mando derecho.

## Algo va mal?

[Abre una incidencia](https://github.com/SolverTwins/pico-intellivision/issues/new/choose) y di que juego es, que pasa y que numero sale con START + A. Cada programa tiene su propia lista, para ir arreglando los juegos uno a uno.

Como se compila, los creditos y la licencia: en el [README en ingles](README.md#building).
