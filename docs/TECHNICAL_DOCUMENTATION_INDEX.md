# Índice de documentación técnica

La raíz del repositorio está reservada para la presentación del proyecto y las guías generales. Los informes de trabajo detallados se agrupan aquí para que no interfieran con la lectura del README.

## Informes por línea de trabajo

### U1 — Investigación y consolidación DFX
- [U1E — Resultados](reports/u1/U1E_RESULTADOS.md)
- [U1F — Resultados](reports/u1/U1F_RESULTADOS.md)
- [U1G — Resultados](reports/u1/U1G_RESULTADOS.md)
- [U1H — Resultados](reports/u1/U1H_RESULTADOS.md)
- [Consolidación U1](reports/u1/U1_CONSOLIDACION.md)
- [Auditoría de relocalización DFX](reports/u1/U1_DFX_RELOCATION_AUDIT.md)

### Escenario, BSP y cámara
- [S1 — Parser DFX](reports/scene/S1_DFX_PARSER.md)
- [S2 — Recorrido BSP](reports/scene/S2_BSP_TRAVERSAL.md)
- [S2 — Visibilidad de cámara](reports/scene/S2_CAMERA_VISIBILITY.md)
- [S3 — Secuencia de cámara del menú](reports/scene/S3_MENU_CAMERA_SEQUENCE.md)
- [S14 — Fondo del menú de MAP7: anillo de 16 paneles de cielo y emisor original](reports/scene/S14_MAP7_MENU_BACKGROUND.md)
- [S15 — Cielo original de MAP7 implementado y validado en el renderer DX11](reports/scene/S15_MAP7_SKY_IMPLEMENTATION.md)
- [S16 — Fidelidad visual de MAP7: chromakey, topología y límites demostrables](reports/scene/S16_MAP7_VISUAL_FIDELITY.md)
- [S17 - Comportamiento dinámico de MAP7: llamas, Gex y el supuesto UFO](reports/scene/S17_MAP7_DYNAMIC_ACTORS.md)
- [S18 - Actores dinámicos de MAP7 en DX11: el Gex de esmoquin y el OVNI](reports/scene/S18_MAP7_ACTORS.md)
- [S19 - Fidelidad visual de los actores dinámicos de MAP7: anfitrión, antorchas y farolas](reports/scene/S19_MAP7_ACTOR_FIDELITY.md)
- [S21 - Fidelidad de material, color e iluminación del actor de MAP7: la tabla de 256 entradas descartada como paleta](reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md)
- [S22 - Color por vértice y papel del `shade` del actor de MAP7: fórmula Q12, normales `0x558800` y constructor pendiente](reports/scene/S22_VERTEX_COLOR_LIGHTING.md)
- [S23 - Constructor de la lista expandida de polígonos del actor: métodos `+0x4C98`/`+0x4C9C`, descriptor de comandos, `payload → color base` y orden `AARRGGBB`](reports/scene/S23_ACTOR_EXPANDED_POLYGON_CONSTRUCTOR.md)
- [S24 - Matriz del nodo del actor, descriptor de comandos y medición de la ruta de color: escritores `+0xE0`/`obj+0x24`, alfa `0x30` descartado y grupo `0x301FBAE1` acotado](reports/scene/S24_ACTOR_NODE_MATRIX_AND_RUNTIME_MEASUREMENT.md)
- [S25 - Cargador y expansor de `tuxgex2_` y origen del color base efectivo: relocalización, `payload` intacto, orden `0x00BBGGRR` y grupo `0x301FBAE1` naranja](reports/scene/S25_MODEL_LOADER_EFFECTIVE_COLOR_TRACE.md)
- [S26 - Corrección del orden de canales del `payload` de los actores: decodificación `0x00BBGGRR`, división entre 2 y tabla `min(2c,255)`, regresiones de los siete grupos y capturas DX11](reports/scene/S26_ACTOR_PAYLOAD_CHANNEL_ORDER_FIX.md)
- [S27 - Auditoría de fidelidad visual del anfitrión `tuxgex2_`: errata del tinte de la camisa, ausencia de color por vértice, escala 3/4, mapa de subpartes y capturas por región](reports/scene/S27_HOST_ACTOR_VISUAL_FIDELITY_AUDIT.md)
- [S28 - Corrección D1 del tinte de la camisa del anfitrión: constante `0xFF633942`, color `(198,114,132)`, 759 píxeles aislados y comparativa con el original](reports/scene/S28_HOST_ACTOR_SHIRT_TINT_FIX.md)
- [S29 - Traza completa de la iluminación por vértice del anfitrión `tuxgex2_`: fórmula Q12, tabla `0x558800`, luces del nivel en `+0x748`, ambiente `(1856,1760,0)`, atmósfera `(20,20,90)`, `fade` nulo en el fotograma 428, tabla `0x555158` no aplicada al actor y veredicto B](reports/scene/S29_VERTEX_LIGHTING_TRACE.md)
- [S30 - Captura dinámica de la iluminación del anfitrión `tuxgex2_`: luces y matriz reales en ejecución, atmósfera del paso de actores `(8,6,36)`, ambiente `(80,80,80)`, verificación de la fórmula al 100 % y veredicto A](reports/scene/S30_RUNTIME_LIGHTING_CAPTURE.md)
- [S31 - Implementación D2/D3: iluminación Q12 y color por vértice del anfitrión `tuxgex2_`: tabla `0x558800` de 244 normales, reconstrucción del registro de luz, tres colores independientes por triángulo, bypass de `min(2c,255)`, pruebas (31 bloques, 219 150 comprobaciones, 0 fallos) y capturas DX11 reales](reports/scene/S31_VERTEX_LIGHTING_IMPLEMENTATION.md)
- [S32 - Auditoría de pose, iluminación y materiales del anfitrión `tuxgex2_` (solo investigación): pose estática 410/443 frente a la animación por subpartes del original, `orig_ref.png` en el segmento 1440–1468 (pose 1458), escala 3/4 no justificada, luz constante y fórmula Q12 correcta, base texturada real `0x808080` frente al tinte S-28 y tabla `min(2c,255)` saltada en los texturados (prueba controlada base × tabla, reconstrucción analítica, capturas DX11 nuevas y correcciones P1–P4 propuestas)](reports/scene/S32_HOST_ACTOR_POSE_LIGHTING_MATERIALS_AUDIT.md)
- [S33 - Implementación en el anfitrión `tuxgex2_` de MAP7: materiales texturizados originales (base real `0x808080` y tabla `min(2c,255)` solo en los 109 texturados), escala 1,0 (retirada la escala 3/4) y animación original por subpartes con datos reales de `MAP7.DFX` (reproductor `host_anim_*`, 8 clips idle, 40 padres, seno real, Q12 con redondeo floor, planificación BP 0–3224), pruebas (31 bloques, 219 637 comprobaciones, 0 fallos) y validación en capturas DX11 reales](reports/scene/S33_HOST_ACTOR_MATERIALS_SCALE_ANIM.md)
- [S34 - Auditoría de integridad geométrica y reconstrucción del modelo original del anfitrión `tuxgex2_` (solo investigación): geometría original íntegra y coincidente con el port (334 vértices, 615 polígonos = 506 planos + 109 texturados, 40 subpartes, 18 registros UV, 6 texturas); defectos visuales de S-32/S-33 causados por el render de actores (el emisor original `0x425010` descarta caras traseras con `det2d` y ordena por buckets de profundidad `(z0+z1+z2)/12 + layer*2` en tabla de `0xC00` entradas LIFO; el port emite los 615 en orden de modelo tras el sort del nivel y no tiene z-buffer); comparativa cuantitativa, simulación A–F, causas por defecto, hipótesis descartadas, limitaciones y pendientes](reports/scene/S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md)
- [S36 - Auditoría de solo lectura de la fidelidad facial del anfitrión `tuxgex2_` de MAP7 en DX11 (boca y hocico) con recaptura real del original: `orig_ref.png` = fotograma real n=307 = pose 1456 (no 1458), mapeo n303..n311 → 1444..1468, barrido de 245 poses (1456 `acc 0,882`; 1458 `acc 0,766`), boca = 37 polígonos planos sin textura ni UV, línea oscura por darkred/pink superpuestos, mandíbula rígida 14–19, 6 texturas ajenas a boca/hocico, capturas DX11 reales D 1456/1458 y variantes A–D, emulación del filtrado/upscale/dithering del original, hipótesis confirmadas/descartadas, limitaciones; sin cambios de código y corrección mínima propuesta sin implementar (referencia 1456 y comparación a 512×384), pendiente de revisión y aprobación](reports/scene/S36_HOST_ACTOR_FACIAL_MOUTH_FIDELITY_AUDIT.md)
- [S35 - Implementación en DX11 del descarte de caras traseras (`det2d < 0` emite, `>= 0` descarta) y del orden por buckets de profundidad `(z0+z1+z2)/12 + layer*2` (tabla `0xC00`, LIFO, lejos→cerca) solo para el anfitrión `tuxgex2_`, variantes A–D (`--actor-host-mode`), capturas DX11 reales en 10 poses, métricas frente al original, recuentos por pose (315/300 en 1458), corrección de la simulación S-34 (polígono 360), pruebas (31 bloques, 231 727 comprobaciones, 0 fallos), residuales y limitaciones](reports/scene/S35_HOST_ACTOR_CULLING_BUCKETS.md)

### R4 — Renderer y estabilidad D3D11
- [Auditoría final R4](reports/r4/R4_AUDITORIA_FINAL.md)
- [Correcciones R4](reports/r4/R4_CORRECCIONES.md)
- [Informe de implementación R4](reports/r4/R4_IMPLEMENTATION_REPORT.md)

## Auditorías generales
- [S20 - Auditoría de compatibilidad con pcrecomp: ¿puede acelerar el port DX11? (solo investigación)](reports/S20_PCRECOMP_COMPATIBILITY_AUDIT.md)
- [Auditoría documental](audits/AUDITORIA_DOCUMENTAL.md)
- [Análisis de parches](audits/PATCH_ANALYSIS.md)

> `docs/archive/` guarda instantáneas históricas (README, hoja de ruta técnico
> y panel v3.6). Se conservan tal cual, con sus enlaces originales, como
> registro de lo publicado en cada fecha; no se editan retrospectivamente.

## Documentación principal
- [README](../README.md)
- [Hoja de ruta](../ROADMAP.md)
- [Estado cronológico del proyecto](../PROJECT_STATE.md)
- [Estado y progreso visual](PROJECT_STATUS.md)
- [Plan del primer escenario D3D11](D3D11_FIRST_SCENE_PLAN.md)
- [REA + Ghidra: habilitación y uso](REA_WINDOWS_ENABLEMENT.md)
- [Metas de modernización](../MODERNIZATION_GOALS.md)
- [Compilación](../BUILD.md) · [Pruebas](../TESTING.md)
