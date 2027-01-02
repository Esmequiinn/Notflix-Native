# Notflix Samsung Nativa

[English](README.md)

**Notflix nativa** es una versión de [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy) con una interfaz inspirada en [Notflix](https://github.com/DaoeZ/notflix) (el fork de Nuvio hecho por DaoeZ), para teles Samsung con Tizen.

Por dentro es la misma app nativa en C (SDL2 + OpenGL ES) que usa el reproductor de la tele, con la misma cuenta, add-ons y ajustes de Nuvio. Lo que cambia es la cara: inicio, ficha de títulos, búsqueda, Mi lista, calendario, colecciones, perfiles y reproductor rediseñados tomando como inspiración la interfaz de Notflix.

Es un **proyecto personal y no oficial**, hecho para uso propio en teles Samsung con Tizen. Se inspira en el proyecto [Notflix](https://github.com/DaoeZ/notflix) (DaoeZ) y usa [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy) como base, que a su vez viene de [Nuvio](https://github.com/NuvioMedia). No está afiliado, asociado ni respaldado por ninguno de ellos; todo el crédito es de sus autores.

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
  <img src="docs/screenshots/buscar.jpg" alt="Búsqueda" width="49%">
</p>


## Qué cambia frente a Nuvio Legacy

- **Barra superior** con Buscar, Inicio, Mi lista, Calendario y Configuración, y el perfil a la izquierda.
- **Inicio** con un título destacado a pantalla completa, filas de pósters y vista previa al pasar por los títulos.
- **Ficha** del título con fondo grande, logo, datos, reparto, temporadas y episodios en tarjetas, y "También te podría gustar".
- **Búsqueda** con teclado en pantalla, búsquedas recientes y soporte para teclado físico.
- **Mi lista, calendario y colecciones** en cuadrícula, con pestañas centradas.
- **Menú de título** (mantener OK) para guardar, marcar como visto y más.
- **Selector de perfiles** y **reproductor** con controles e indicaciones rediseñados.
- **Configuración** con las mismas opciones de Nuvio, organizada en paneles.

## Instalar

Cada versión publica dos paquetes `.tpk`. Elige el de tu tele:

| Tele (año) | Tizen | Archivo |
| --- | --- | --- |
| 2018–2020 | 4.0 – 5.5 | `Notflix-X.Y.Z-NuvioTpk40.tpk` |
| 2024 en adelante | 8 – 9 | `Notflix-X.Y.Z-NuvioTpk.tpk` |

La primera vez se instala con [Apps2Samsung](https://github.com/Apps2Samsung/Apps2Samsung). Después la app avisa cuando hay una versión nueva y se actualiza sola desde la tele.

Probada principalmente en una Samsung UN32T4300 (Tizen 5.5).

## Aviso

Notflix nativa es un proyecto personal, sin fines de lucro, hecho por afición para usarlo en teles Samsung propias. No es un producto oficial ni tiene respaldo, afiliación o asociación con Notflix (DaoeZ), con NuvioMedia, con Nuvio ni con los autores de Nuvio Native Legacy. Toma inspiración del proyecto Notflix y se basa en Nuvio Native Legacy, y el crédito de cada uno es de sus autores. No distribuye ningún contenido: solo es una interfaz que usa la cuenta, los add-ons y los ajustes que cada persona configure. Las marcas, logos y contenidos que aparezcan pertenecen a sus dueños.

## Basada en e inspirada por

- [Notflix](https://github.com/DaoeZ/notflix) (DaoeZ), el fork de Nuvio cuya interfaz sirvió de inspiración para esta versión.
- [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy), el cliente nativo de Nuvio para teles y la base de este proyecto.
- [Nuvio](https://github.com/NuvioMedia), el proyecto original.

## Licencia

[GNU General Public License v3.0](LICENSE), igual que el proyecto del que viene.

"Nuvio" y su logo pertenecen a sus autores originales, y "Notflix" al suyo. Las imágenes que se descargan al usar la app (TMDB, Trakt, add-ons) pertenecen a sus dueños.
