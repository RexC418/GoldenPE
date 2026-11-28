# GoldenPE 1.4.1 - Pre-Classic Era (basado en MCPE 0.8.1)

**Estado:** código modificado y comprobado con `g++ -fsyntax-only` (con stubs de GL), pero **el APK todavía no está compilado**.
Falta `Compilation Sources.zip` (NDK r16b, CMake 3.22.1, JDK 17.0.12, SDK Platforms 34 y Build-Tools 34).

## Compilar

Un solo APK universal con las arquitecturas `arm64-v8a`, `armeabi-v7a`, `x86_64` y `x86` (armeabi queda fuera).
minSdk 24, targetSdk 34, paquete `com.oldmcpecommunity.goldenpe`, versión `1.4.1 Pre-Classic Era` (código 10401).

    ./gradlew assembleRelease

No hay workflows de GitHub: el APK se compila en local. Si el build falla, el log indica archivo y línea.

## Novedades

**Terrain Settings** (botón arriba a la derecha de Create World, 100 x 18, igual de alto que Back)
- *Terrain Generation*: `[<] [RD-132211] [>]`. Las flechas son `goldenpe/gui/select_arrow_*.png`. Solo hay un generador por ahora.

**GoldenPE Features** (botón con icono junto al de ajustes del menú principal)
- *Texture pack*: `[<] [MCPE 0.8.1 Textures | Minecraft Pre-Classic Textures] [>]`.
  Con Pre-Classic aparecen cuatro botones en fila:
  - **Oak Planks**: RD-20090515 / RD-161348
  - **Cobblestone**: RD-132211 / RD-20090515
  - **Grass Block**: RD-132211 (una textura en todas las caras, la de nieve si hay nieve encima) / RD-20090515
  - **Mossy Cobblestone**: RD-132211 / RD-20090515
  Con Pre-Classic el color del césped es #FFFFFF.
- *Steves*: cuatro partes.
  - Parte 0: el mob Steve on / off.
  - Parte 1: spawn natural on / off.
  - Parte 2: botón de Steve de la pantalla del jugador on / off.
  - Parte 3: cantidad máxima (10 a 100), solo con el spawn natural activado.
- La pantalla se desliza con el dedo. Encabezado y Back quedan fijos.
- La música `menu_options` suena en bucle mientras la pantalla está abierta.

**Steve** (el Zombie de RD-161348): misma IA, física, modelo y animación, con 20 de vida. Usa `goldenpe/mob/steve_mob.png`.
- Se guarda en el mundo como cualquier mob.
- El límite es la cantidad máxima de la parte 3: cuenta todos los Steves del mundo (naturales y manuales). Al alcanzarlo, no se
  crean más, ni con el spawn natural ni con el botón.
- El spawn natural solo ocurre al entrar al mundo y crea solo los que faltan para llegar al máximo.

## Correcciones

- **Crash al arrancar** en armeabi-v7a, armeabi, x86 y x86_64: `SoundDesc` leía cabeceras `int32_t` directamente de los arrays
  de `pcm_data.c`, que no están alineados. Ahora se leen con `memcpy`.
- **Entidades negras o grises después de Steve**: `Tesselator::draw(1)` desactiva al terminar los arrays de cliente que activa
  (coordenadas de textura y normales). `LevelRenderer::renderEntities` los deja activos para todas las entidades, así que las
  entidades dibujadas después de Steve se quedaban sin ellos. Steve dibuja con `draw(0)`, que no cambia esos arrays.
- **Animación de muerte de Steve**: igual que la del jugador. Steve gira con su ángulo en `SteveRenderer::setupRotations`,
  antes de la inclinación de muerte (antes lo hacía el modelo, y la inclinación caía en el eje del mundo). Un Steve que
  está muriendo ya no camina ni salta.
- **Oak Planks no cambiaba**: `TextureAtlasTextureItem::getUV(0)` devuelve `uvCoords`, y `TexturePack` escribía en `uv[0]`.
- **Texturas en la mano**: `ItemInHandRenderer` guarda los modelos de los ítems en mano (`field_90`). Se descartan al cambiar
  de variante o de pack, así que la mano usa la textura nueva sin reiniciar el juego.
- **Panel de GoldenPE Features**: el panel se desplaza con el contenido (su borde superior sube bajo la cabecera).
- **Chunks repetidos al reabrir un mundo**: `RegionFile::writeChunk` (reescrito).
- **Bloques sin render fuera del mundo**: `Tile::shouldRenderFace` (ya no descarta caras con el vecino fuera de 0-255).

## Archivos

- `app/src/main/assets/images/goldenpe/textures/preclassic/terrain-atlas*.tga`: atlas del pack Pre-Classic.
- `app/src/main/assets/images/goldenpe/mob/steve_mob.png`: skin de Steve.
- `app/src/main/assets/images/goldenpe/gui/`: flechas, botón de Steve e icono de GoldenPE Features.
- `app/src/main/assets/sound/goldenpe/goldenpe_features_screen/menu_options.ogg`: música (sin comprimir en el APK).
- `app/src/main/assets/images/gui/gui.png` y `touchgui.png`: los originales de MCPE 0.8.1.

Código nuevo: `level/gen/{TerrainGenerator,RD132211LevelSource,RD161348LevelSource}`, `util/JavaRandom.hpp`, `entity/Steve`,
`rendering/model/SteveModel`, `rendering/entity/SteveRenderer`, `rendering/TexturePack`, `GoldenPESettings`,
`gui/screens/{TerrainSettingsScreen,GoldenPEFeaturesScreen}`, `gui/buttons/TerrainSelectorButton`.

## Limitaciones conocidas

- El límite de Steves cuenta los que están cargados en memoria. Los de chunks que aún no están cargados no cuentan
  hasta que se cargan, y entonces se descartan si ya hay tantos como el máximo.
- Con los Steves desactivados, sus datos se eliminan al cargar cada chunk y al guardarlo otra vez. Los mundos que no se
  abren conservan sus datos hasta entonces.
- Mossy Cobblestone también cambia la textura de los muros de piedra musgosa (comparten el mismo tile).
- Cambiar la textura de un bloque no reconstruye los chunks ya cargados (igual que antes).
- Sin probar en dispositivo: el scroll de GoldenPE Features, el render de Steve y el icono del menú principal.

## Verificación

Todos los archivos C++ modificados, y los que incluyen cabeceras modificadas, pasan `g++ -fsyntax-only` con stubs de GL y de SDL.
Los arrays de cliente de Steve se comprobaron compilando el `Tesselator`, `MeshBuffer` y `SteveModel.cpp` reales contra una
GL simulada que registra el estado de los arrays (fuera del proyecto).
No se ha ejecutado el juego ni compilado el APK en este entorno.
