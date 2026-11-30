# Notflix nativa

**Notflix nativa** es una versión de [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy) con una interfaz al estilo Netflix, hecha para teles Samsung con Tizen.

Por dentro es la misma app nativa en C (SDL2 + OpenGL ES) que usa el reproductor de la tele, con la misma cuenta, add-ons y ajustes de Nuvio. Lo que cambia es la cara: inicio, ficha de títulos, búsqueda, Mi lista, calendario, colecciones, perfiles y reproductor rediseñados para parecerse a Netflix.

Es un fork no oficial. No tiene relación con NuvioMedia ni con Netflix; todo el crédito de Nuvio es de sus autores.

<p align="center">
  <a href="https://github.com/Esmequiinn/Notflix-Native/releases/latest"><strong>Descargar la última versión</strong></a>
</p>

## Capturas

<p align="center">
  <img src="docs/screenshots/inicio-destacado.jpg" alt="Inicio con título destacado" width="49%">
  <img src="docs/screenshots/inicio.jpg" alt="Inicio" width="49%">
</p>
<p align="center">
  <img src="docs/screenshots/ficha.jpg" alt="Ficha de un título" width="49%">
  <img src="docs/screenshots/menu-titulo.jpg" alt="Menú de un título" width="49%">
</p>
<p align="center">
  <img src="docs/screenshots/buscar.jpg" alt="Búsqueda" width="49%">
  <img src="docs/screenshots/configuracion.jpg" alt="Configuración" width="49%">
</p>

## Qué cambia frente a Nuvio Legacy

- **Barra superior** con Buscar, Inicio, Mi lista, Calendario y Configuración, y el perfil a la izquierda.
- **Inicio** con un título destacado a pantalla completa, filas de pósters y vista previa al pasar por los títulos.
- **Ficha** del título con fondo grande, logo, datos, reparto, temporadas y episodios en tarjetas, y "También te podría gustar".
- **Búsqueda** con teclado en pantalla, búsquedas recientes y soporte para teclado físico.
- **Mi lista, calendario y colecciones** en cuadrícula, con pestañas centradas.
- **Menú de título** (mantener OK) para guardar, marcar como visto y más.
- **Selector de perfiles** y **reproductor** con controles e indicaciones al estilo Netflix.
- **Configuración** con las mismas opciones de Nuvio, organizada en paneles.

## Instalar

Cada versión publica dos paquetes `.tpk`. Elige el de tu tele:

| Tele (año) | Tizen | Archivo |
| --- | --- | --- |
| 2018–2020 | 4.0 – 5.5 | `Notflix-X.Y.Z-NuvioTpk40.tpk` |
| 2024 en adelante | 8 – 9 | `Notflix-X.Y.Z-NuvioTpk.tpk` |

La primera vez se instala con [Apps2Samsung](https://github.com/Apps2Samsung/Apps2Samsung). Después la app avisa cuando hay una versión nueva y se actualiza sola desde la tele.

Probada principalmente en una Samsung UN32T4300 (Tizen 5.5).

## Basada en

- [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy), el cliente nativo de Nuvio para teles.
- [Nuvio](https://github.com/NuvioMedia), el proyecto original.

## Licencia

[GNU General Public License v3.0](LICENSE), igual que el proyecto del que viene.

"Nuvio" y su logo pertenecen a sus autores originales. "Netflix" es una marca de Netflix, Inc.; este proyecto solo imita el estilo de su interfaz y no está relacionado con ella. Las imágenes que se descargan al usar la app (TMDB, Trakt, add-ons) pertenecen a sus dueños.
