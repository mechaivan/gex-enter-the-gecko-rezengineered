![Gex: Enter the Gecko — REZengineered](assets/logo02.png)

# Gex: Enter the Gecko — REZengineered

[English](README.md) | [Español](README_ES.md)

**Un port nativo para PC, reconstruido mediante ingeniería inversa y Direct3D 11.**

Nuestro objetivo es preservar y modernizar la versión original de *Gex: Enter the Gecko* para PC. Primero queremos comprender cómo funciona y después construir una implementación nativa que conserve su comportamiento y personalidad originales.

No es un remake creado sobre un motor ajeno ni una simple modificación del ejecutable original. Estamos desarrollando **nuestro propio port nativo**, guiado por el análisis de la versión de PC y por evidencias técnicas verificables.

> **Estado actual:** la base nativa ya está implementada, incluyendo audio, ventana, bucle principal y renderer Direct3D 11. La escena del menú carga geometría y texturas reales; la cámara original, los elementos principales, el cielo de 16 paneles, el chromakey y la topología 7×5 están integrados y verificados. Los actores dinámicos se dibujan en DX11 (anfitrión `tuxgex2_`, cuatro farolas, dos antorchas y OVNI `dork____`), con las correcciones visuales de S-19. La investigación posterior ha precisado la ruta gráfica original: S-20 descartó integrar pcrecomp; S-21 auditó los materiales; y S-22 reconstruyó la fórmula de iluminación por vértice en punto fijo Q12 e identificó el campo del vértice como índice de normal. S-25 resolvió el color base de los actores (el `payload` del polígono es `0x00BBGGRR`) y S-26 aplicó la corrección del orden de canales, de modo que los grupos del actor ya muestran los colores del motor; S-27 auditó la fidelidad visual del anfitrión y S-28 corrigió la errata que quedaba en el tinte de la camisa, que ahora sale rosa `(198,114,132)` como en el original. **S-31 integró esa iluminación Q12 por vértice en el port, solo para el anfitrión `tuxgex2_`:** las normales salen de la tabla `0x558800` de 244 entradas (byte `+6` de cada vértice), las luces y la matriz de color se reconstruyen del registro del `.DFX`, cada triángulo produce tres colores independientes por vértice y `geometry.c` salta la tabla antigua `min(2c,255)` para el anfitrión iluminado; el resto de actores y el nivel conservan la ruta anterior, con 31 bloques de pruebas, 219 150 comprobaciones y 0 fallos. El anfitrión ya recibe sombreado Q12 en capturas DX11 reales, pero la fidelidad visual no se declara aceptada todavía (el port sale más oscuro que el original; D4–D6 siguen abiertos). S-32 es una auditoría de solo lectura que separa las causas: la pose estática del port es la de los fotogramas 410/443 del original (que anima por subpartes; `orig_ref.png` corresponde al fotograma 1458 del segmento 1440–1468), la escala 3/4 no está justificada, la luz es constante y los texturados del anfitrión fallan porque el port usa el tinte S-28 `(198,114,132)` en lugar de la base real `0x808080` y salta la tabla `min(2c,255)` que el original aplica a los texturados (los planos ya son correctos). Las reconstrucciones con base real y tabla reproducen la camisa brillante original `(193,113,140)`; las correcciones están propuestas pero no implementadas y no se declara aceptada la fidelidad visual hasta revisión del usuario. **S-33 implementó esas tres correcciones solo para el anfitrión `tuxgex2_`:** los 109 polígonos texturados usan ya la base real `[UV+0xC] = 0x808080` y conservan la tabla `min(2c,255)` tras la iluminación Q12, los 506 planos mantienen payload crudo y bypass, y el tinte S-28 se retira de la ruta visible —una captura DX11 real da camisa brillante `(191,113,140)` frente a `(193,113,140)` del original—; se elimina la escala 3/4 no justificada (caja del anfitrión de 446–451 px de alto, +3/+4 % sobre ~433 px del original); y se reproduce la animación original por subpartes con datos reales de `MAP7.DFX` (8 clips idle, 40 padres, tabla de seno real, matemática Q12 con escala redondeada a la baja, planificación BP 0–3224 y extrapolación documentada del bucle idle desde 3225). La suite completa pasa con 31 bloques, 219 637 comprobaciones y 0 fallos; capturas DX11 reales de los fotogramas 443, 416, 428, 429, 480, 724, 850, 875, 935, 1030 y 1458 cubren los ocho slots idle —443 es idéntico píxel a píxel a la antigua pose estática, 428 frente a 429 solo cambia el anfitrión y el flipbook de llamas, y 1458 reproduce la pose de `orig_ref.png`. La fidelidad visual sigue sin declararse aceptada hasta revisión del usuario: la camisa se ve más magenta en zonas sombreadas del fotograma 1458 y la compuerta de actores BP<414 (S-18) no cambia. **S-34 es una auditoría de solo lectura de la integridad geométrica y la reconstrucción del modelo original del anfitrión `tuxgex2_`:** la geometría original está íntegra y coincide con la que carga el port (334 vértices, 615 polígonos = 506 planos + 109 texturados, 40 subpartes, 18 registros UV, 6 texturas, 0 índices inválidos; anomalías originales conservadas); los defectos visuales de S-32/S-33 son de render, no de geometría, UV, materiales ni animación: el emisor original `0x425010` descarta caras traseras con `det2d` y ordena por una tabla de buckets de profundidad de `0xC00` entradas (LIFO, lejos→cerca), mientras el port emite los 615 polígonos en orden de modelo tras el sort del nivel y no tiene z-buffer. La simulación A–F (D, el emisor original, sale limpia con IoU de máscara rosa 0,605 frente al original real; A, el port, reproduce los defectos con 0,159; solo culling o buckets ascendentes no bastan) muestra un 36,9 % de píxeles de silueta con ganador trasero en A y una región HOLE de 1 977 px con 91,5 % rosa en el original real frente a 2,4 % rosa / 95,7 % oscuro en el port real. Sin cambios de código ni porcentajes; diagnóstico pendiente de revisión del usuario antes de autorizar cualquier corrección, y la fidelidad visual de S-33 sigue pendiente de revisión. **S-35 implementa esa corrección de render solo para el anfitrión `tuxgex2_`:** la emisión del anfitrión descarta ya caras traseras con `det2d` (`det < 0` emite, `det >= 0` descarta, incluidas las degeneradas) y ordena por buckets de profundidad `(z0+z1+z2)/12 + layer*2` (`flags & 0x200`, tabla de `0xC00` entradas, LIFO intra-bucket, lejos→cerca), con variantes de diagnóstico A–D mediante `--actor-host-mode` (por defecto D). Sin z-buffer global ni cambios en el pipeline; nivel, menú, lámparas, antorchas, OVNI, geometría, UV, materiales, iluminación, escala y animación no se tocan. En la pose 1458 con la cámara real congelada, D emite 315 polígonos y descarta 300 (290 traseras + 10 degeneradas), buckets 153–207; la simulación de S-34 (316/299) solo difería en el polígono 360 (floor frente a proyección truncante). Capturas DX11 reales en 10 poses que cubren los 8 clips idle muestran D idéntico a la variante por defecto anterior (0 px) y el pecho limpio del original (HOLE 100 % rosa frente a 98,2 % del original; IoU de máscara rosa 0,699 frente a 0,222 de A, 0,407 de B y 0,699 de C); solo descarte (B) deja aún un agujero oscuro y solo orden (C) conserva caras traseras en la silueta. La suite completa pasa con 31 bloques, 231 727 comprobaciones y 0 fallos; quedan residuales de fondo/encuadre y de entonación sombreada heredados de S-33, y la fidelidad visual sigue pendiente de revisión del usuario. **El proyecto todavía no es jugable:** faltan el encuadre exacto del menú, la interacción completa y los sistemas de gameplay.

[![Progreso en ByteMatch](https://bytematch.dev/mechaivan/gex-enter-the-gecko-rezengineered.svg?label=Code&measure=matched_code_percent)](https://bytematch.dev/mechaivan/gex-enter-the-gecko-rezengineered)

## Progreso del proyecto

<img src="docs/PROJECT_STATUS.svg" alt="Panel de progreso de Gex REZengineered" width="100%" />

La barra principal muestra el camino hacia la primera build jugable DX11: **10 hitos definidos, 1 completado (10%)**. Debajo aparecen los porcentajes independientes de cada subsistema. Los hitos parciales no cuentan hasta que están verificados. Consulta los [criterios y el desglose del progreso](docs/PROJECT_STATUS.md).

## ¿Qué queremos conseguir?

### 1. Recuperar el juego original

- Comprender el ejecutable de PC, sus formatos, subsistemas y comportamiento.
- Reconstruir la carga de niveles, geometría, cámaras, materiales, audio y lógica.
- Contrastar los hallazgos con el ejecutable original y con ports históricos de PC cuando aporten evidencias útiles.
- Documentar descubrimientos, decisiones, limitaciones y pruebas.

### 2. Construir un port nativo

- Sustituir la ruta gráfica heredada por un renderer moderno basado en Direct3D 11.
- Recrear los escenarios, modelos, texturas, efectos y presentación originales.
- Integrar audio, entrada, controles, cámaras y sistemas de juego.
- Mantener una arquitectura reutilizable para los distintos niveles.

### 3. Modernizar la experiencia

Una vez recuperada la base original del juego, queremos ofrecer mejoras opcionales sin perder la experiencia clásica:

| Área | Mejoras previstas |
|---|---|
| Pantalla | Resoluciones modernas, 16:9, ultrawide y ajustes de cámara |
| Controles | Mandos actuales, reasignación de botones, zonas muertas y vibración |
| Opciones | Configuración accesible y modos Original / Modern |
| Experiencia | Alt-tab, multimonitor, DPI y ajustes de presentación |
| Contenido | Localización, voces opcionales e introducción que se pueda omitir |
| Gráficos | Recursos HD opcionales y mejoras visuales configurables |

Estas mejoras son objetivos futuros, no funciones que afirmemos tener ya implementadas. El catálogo completo está en [MODERNIZATION_GOALS.md](MODERNIZATION_GOALS.md).

## Estado de las funcionalidades

| Subsistema | Estado actual |
|---|---|
| Fundamentos del port nativo | ✓ Implementados y probados |
| Renderer Direct3D 11 | ✓ Base y pipeline funcionando en GPU real |
| Escena del menú | ◐ Escena, cámara, geometría, texturas y el cielo original de 16 paneles integrados; queda pulido visual |
| Menú principal | ◐ Escena, botones y cielo real visibles; faltan el encuadre exacto, la navegación y la interacción |
| Audio | ◐ Ruta base implementada; falta integrarla con el contenido y la lógica del juego |
| Entrada | ◐ Ventana y teclado capturados; falta el control completo del personaje |
| Jugabilidad | ○ Pendiente de integración |
| Modernización | ○ Planificada |

**Leyenda:** ✓ implementado y verificado · ◐ parcial/en desarrollo · ○ planificado o pendiente · Ⅱ aplazado.

## Hoja de ruta

1. **Fundamentos nativos** — proceso, audio, entrada, bucle de ejecución y renderer.
2. **Primer escenario y menú** — geometría, texturas, cámara, cielo, composición 2D y presentación del menú.
3. **Integración del juego** — menú funcional, personaje, controles, animaciones, físicas, colisiones, objetos y lógica.
4. **Contenido y niveles** — reutilizar los sistemas comunes y validar las particularidades de cada nivel.
5. **Primera versión jugable** — completar una experiencia jugable de principio a fin y someterla a pruebas.
6. **Modernización y pulido** — opciones, mandos, resoluciones, mejoras visuales y compatibilidad.

El orden puede cambiar si la ingeniería inversa descubre nuevas dependencias. No anunciamos fechas hasta disponer de hitos verificables.

Consulta la [hoja de ruta detallada](ROADMAP.md) y el [estado técnico actual](PROJECT_STATE.md).

## Cómo trabajamos

- **Primero evidencia, después implementación.** Las hipótesis se identifican claramente.
- **Fidelidad a la versión original de PC.** Otras versiones son referencias secundarias, no sustitutos del comportamiento de PC.
- **Pruebas antes de cerrar.** Los cambios se validan con tests y, cuando corresponde, ejecución real y GPU.
- **Documentación continua.** Conservamos los hallazgos técnicos para que el trabajo sea reproducible.
- **Respeto por el contenido original.** No distribuimos ejecutables, assets ni otros archivos propietarios del juego.

## Documentación

| Documento | Para qué sirve |
|---|---|
| [PROJECT_STATE.md](PROJECT_STATE.md) | Registro técnico detallado y estado actual |
| [Índice de documentación técnica](docs/TECHNICAL_DOCUMENTATION_INDEX.md) | Informes de investigación, resultados de fases y auditorías organizados por tema |
| [ROADMAP.md](ROADMAP.md) | Etapas del proyecto y próximos hitos |
| [PROJECT_STATUS.svg](docs/PROJECT_STATUS.svg) | Panel visual de progreso |
| [PROJECT_STATUS.md](docs/PROJECT_STATUS.md) | Criterios, inventarios y cálculo de porcentajes |
| [MODERNIZATION_GOALS.md](MODERNIZATION_GOALS.md) | Catálogo completo de mejoras futuras |
| [CHANGELOG.md](CHANGELOG.md) | Historial de cambios |
| [D3D11_FIRST_SCENE_PLAN.md](docs/D3D11_FIRST_SCENE_PLAN.md) | Investigación e implementación del primer escenario |
| [port/README.md](port/README.md) | Arquitectura y componentes del port nativo |
| [BUILD.md](BUILD.md) · [TESTING.md](TESTING.md) | Compilación y pruebas |
| [LICENSE.md](LICENSE.md) | Licencia y límites de distribución |

## Repositorio y contenido

Los informes de investigación y resultados de fases se organizan bajo `docs/reports/` y las auditorías bajo `docs/audits/`; consulta el [índice de documentación técnica](docs/TECHNICAL_DOCUMENTATION_INDEX.md).

El repositorio contiene código nuevo, herramientas propias y documentación. Los archivos originales del juego y otros materiales propietarios no se publican aquí. Consulta [LICENSE.md](LICENSE.md).

---

*Proyecto independiente de preservación y desarrollo, sin afiliación con Crystal Dynamics, Eidos, Square Enix, Midway, Ubisoft o Limited Run Games. Gex es marca de sus respectivos propietarios.*
