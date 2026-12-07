# GoldenPE 1.5.0 - Classic Era Beta 2 (basado en MCPE 0.8.1)

**Estado:** código modificado y comprobado con `g++ -fsyntax-only` (con stubs de GL, RakNet y JsonCpp), pero **el APK todavía no está compilado**.
Falta `Compilation Sources.zip` (NDK r16b, CMake 3.22.1, JDK 17.0.12, SDK Platforms 34 y Build-Tools 34).

## Compilar

Un solo APK universal con las arquitecturas `arm64-v8a`, `armeabi-v7a`, `x86_64` y `x86` (armeabi queda fuera).
minSdk 24, targetSdk 34, paquete `com.oldmcpecommunity.goldenpe`, versión `1.5.0 - Classic Era Beta 2` (código 1050002).

    ./gradlew assembleRelease

No hay workflows de GitHub: el APK se compila en local. Si el build falla, el log indica archivo y línea.

## Novedades

**Terrain Settings** (botón arriba a la derecha de Create World, 100 x 18, igual de alto que Back)
- *Terrain Generation*: `[<] [RD-132211] [>]`. Las flechas son `goldenpe/gui/select_arrow_*.png`. Generadores, en orden: MCPE 0.8.1, RD-132211, RD-161348, Classic 0.0.3a, Classic 0.0.12a, Classic 0.0.13a, Classic 0.0.13a_03, Classic 0.0.14a_08, Classic 0.0.15a, Classic 0.0.19a y Classic 0.24 Survival Test.
  - *Classic 0.0.3a*: port 1:1 de `LevelGen.java` y `NoiseMap.java` de Classic 0.0.3a. Mundo de 256 x 64 x 256 con vacío alrededor, igual que RD. Tiene roca, césped y tierra con cuevas.
    Como el resto de generadores, usa la semilla del mundo. El original usa `new Random()` sin semilla, así que cada partida daría un mapa distinto.
  - *Classic 0.0.12a*: port 1:1 de `Level.generateLevel()` y de `NoiseMap.java` de Classic 0.0.12a. Mundo de 256 x 64 x 256 con vacío alrededor, igual que RD.
    Tiene roca, césped, tierra y cuevas, y además agua y lava quietas: el agua llena el aire del nivel del mar (y = 31) que llega a los bordes del mundo, y la lava parte de 400 puntos aleatorios de la mitad inferior que sean aire. No tiene árboles ni minerales, como el original.
    Usa la semilla del mundo para sus dos `Random`, el del terreno y el de la lava. El original usa `new Random()` sin semilla, así que cada partida daría un mundo distinto.
  - *Classic 0.0.13a*: port 1:1 de `LevelGen.generateLevel()` de `LevelGen.java` de Classic 0.0.13a. Tiene roca, césped, tierra y cuevas, y lava quieta en los huecos de las cuevas.
    No genera agua: el nivel del mar (y = 31) es tierra y no aire, así que el agua no tiene dónde fluir, igual que en el original.
    Tiene un sub-botón bajo el selector, que solo aparece con este generador, para elegir el tamaño del mundo. Los dos tienen 64 de altura y vacío alrededor:
    - *256x256x64* (predeterminado): 256 x 256 bloques de superficie, como `generateLevel(256, 256, 64)` de Minecraft.java.
    - *32x512x64* (largo): 32 x 512 bloques de superficie, como `generateNewLevel()` de Minecraft.java.
    El tamaño se guarda en el `level.dat` del mundo como `TerrainSize`. Usa la semilla del mundo para su `Random`, que el original no tiene sin semilla.
  - *Classic 0.0.13a_03*: port 1:1 de `LevelGen.java` de Classic 0.0.13a_03, con su ruido Perlin (`Distort`, `PerlinNoise` e `ImprovedNoise` de `level/levelgen/synth`). Mundo fijo de 256 x 256 x 64 con vacío alrededor, sin opción de tamaño, como en el original, que siempre genera 256 x 256 x 64.
    Tiene roca, césped, tierra, cuevas, agua quieta en el nivel del mar (y = 31) y lava quieta. La lava que queda encima del agua convierte esa agua en roca, como en el original.
    Usa la semilla del mundo para su `Random`, que el original no tiene sin semilla.
  - *Classic 0.0.14a_08*: port 1:1 de `LevelGen.generateLevel()` de `LevelGen.java` de Classic 0.0.14a_08, con su ruido Perlin (`Distort`, `PerlinNoise` e `ImprovedNoise`), sus minerales (carbón, hierro y oro), su arena y su grava. Tiene roca, césped, tierra, cuevas, agua y lava quietas (no fluyen, como en el original).
    Sus árboles son los de Classic 0.0.14a_08 (tronco y hojas de Classic, plantados como en `plantTrees()`), no los de MCPE 0.8.1.
    Tiene un sub-botón bajo el selector, como el de Classic 0.0.13a, para elegir el tamaño del mundo. Cada pulsación pasa al tamaño siguiente de la lista (*Small* → *Normal* → *Huge* → *Small*), y el predeterminado es *Normal*. Tamaños de Classic 0.0.14a_08: *Small* (128x128x64), *Normal* (256x256x64, predeterminado) y *Huge* (512x512x64). Los tres tienen 64 de altura y vacío alrededor, como en el original, que los crea con `generateLevel(name, 128 << n, 128 << n, 64)` de Minecraft.java.
    El tamaño se guarda en el `level.dat` del mundo como `TerrainSize`. Usa la semilla del mundo para su `Random`, que el original no tiene sin semilla.
  - *Classic 0.0.15a*: port 1:1 de `LevelGen.generateLevel()` de `LevelGen.java` de Classic 0.0.15a, con su ruido Perlin (`Distort`, `PerlinNoise` e `ImprovedNoise` de `level/levelgen/synth`), sus minerales (carbón, hierro y oro), su arena y su grava. Tiene roca, césped, tierra, cuevas, agua y lava quietas (no fluyen, como en el original).
    Sus árboles son los de Classic 0.0.15a (`plantTrees()`): tronco de 4 a 6 bloques y cuatro capas de hojas, dos de 5 x 5 y dos de 3 x 3. No son los de MCPE 0.8.1 ni los de Classic 0.0.14a_08. Bajo el agua, la superficie se convierte en grava, como en el original.
    Tiene un sub-botón bajo el selector, como el de Classic 0.0.13a y el de Classic 0.0.14a_08, para elegir el tamaño del mundo. Cada pulsación pasa al tamaño siguiente de la lista (*Small* → *Normal* → *Huge* → *Small*), que son los botones de la pantalla Generate new level del original: *Small* (128x128x64), *Normal* (256x256x64, predeterminado) y *Huge* (512x512x64). Los tres tienen 64 de altura y vacío alrededor, como `generateLevel(name, 128 << n, 128 << n, 64)` de Minecraft.java.
    El tamaño se guarda en el `level.dat` del mundo como `TerrainSize`. Usa la semilla del mundo para su `Random`, que el original no tiene sin semilla.
  - *Classic 0.0.19a*: port 1:1 de `LevelGen.generateLevel()` de `LevelGen.java` de Classic 0.0.19a, con su ruido Perlin (`Distort`, `PerlinNoise` e `ImprovedNoise` de `level/levelgen/synth`), sus cuevas, sus minerales (carbón, hierro y oro), su arena y su grava. Tiene roca, césped, tierra, cuevas, agua y lava quietas (no fluyen, como en el original). Bajo el agua, la superficie se convierte en grava, como en el original.
    Frente al generador de Classic 0.0.15a del proyecto cambia dos pasos del terreno: en la elevación, las alturas negativas se multiplican por 0.8, y en las cuevas cada paso de un gusano excava solo con un 70 % de probabilidad, con tres desplazamientos aleatorios más. Por eso no reutiliza el de 0.0.15a.
    Sus árboles son los de Classic 0.0.19a (`plantTrees()`): tronco de 4 a 6 bloques y cuatro capas de hojas, dos de 5 x 5 y dos de 3 x 3. Son los mismos que los de Classic 0.0.15a, y no los de MCPE 0.8.1.
    Tiene un sub-botón bajo el selector, como el de Classic 0.0.13a, 0.0.14a_08 y 0.0.15a, para elegir el tamaño del mundo entre los de la pantalla Generate new level del original: *Small* (128x128x64), *Normal* (256x256x64, predeterminado) y *Huge* (512x512x64). Cada pulsación pasa al tamaño siguiente de esa lista: *Small* → *Normal* → *Huge* → *Small*. Los tres tienen 64 de altura y vacío alrededor, como `generateLevel(name, 128 << n, 128 << n, 64)` de Minecraft.java.
    El tamaño se guarda en el `level.dat` del mundo como `TerrainSize`. Usa la semilla del mundo para su `Random`, que el original no tiene sin semilla.
  - *Classic 0.24 Survival Test*: port 1:1 de `LevelGen.generateLevel()` de `LevelGen.java` de Classic 0.24 Survival Test, con su ruido Perlin (`Distort`, `PerlinNoise` e `ImprovedNoise` de `level/levelgen/synth`, con 8 y 6 octavas), sus cuevas, sus minerales (carbón, hierro y oro), su arena y su grava. Tiene roca, césped, tierra, cuevas, agua y lava quietas, y una capa de lava en movimiento en el fondo (y = 0), como en el original.
    Frente al generador de Classic 0.0.19a cambia la elevación (dos mapas de desplazamiento, con las alturas negativas multiplicadas por 0.8) y el nivel del agua, que es 32: el agua llena el aire del nivel del mar (y = 31). Las llamadas a `setTile` de los árboles actualizan a sus vecinos como en el original: la arena y la grava caen si quedan sin apoyo, y el agua y la lava quietas se convierten en líquido en movimiento si tienen aire al oeste, al este, al norte, al sur o debajo.
    Sus árboles son los de Classic 0.24 Survival Test (`Level.maybeGrowTree()`): tronco de 4 a 6 bloques y una copa de dos capas de 5 x 5, con las esquinas a veces quitadas, y dos capas de 3 x 3 arriba. También tiene flores, rosas y hongos, plantados como en `plantTrees()` y `addMushrooms()`.
    Tiene un sub-botón bajo el selector, como el de Classic 0.0.13a y los siguientes, para elegir el tamaño del mundo: *Small* (128x128x64), *Normal* (256x256x64, predeterminado) y *Huge* (512x512x64). Cada pulsación pasa al tamaño siguiente de la lista: *Small* → *Normal* → *Huge* → *Small*. El tamaño se guarda en el `level.dat` del mundo como `TerrainSize`.
    Los `Random` del original no tienen semilla: aquí el del terreno y el de la forma de los árboles se siembran con la semilla del mundo, con la misma fórmula que los demás generadores. Los mobs no se generan con el terreno; aparecen con el spawn natural, como en los otros generadores.

**GoldenPE Features** (botón con icono junto al de ajustes del menú principal)
- *Textures*: un botón que abre la pantalla **Textures**. Cada bloque tiene su versión, que cambia al pulsar su botón: MCPE 0.8.1, después las demás y de nuevo MCPE 0.8.1.
  En la pantalla hay un botón por bloque, con el nombre encima (cuadrícula de cuatro columnas):
  - **Oak Planks**: MCPE 0.8.1 / RD-20090515 / RD-161348
  - **Grass Block**: MCPE 0.8.1 / RD-132211 (una textura en todas las caras, la de nieve si hay nieve encima) / RD-20090515
  - **Cobblestone** y **Mossy Cobblestone**: MCPE 0.8.1 / RD-132211 / RD-20090515
  - **Grass** (tallgrass, con su render de ítem tallgrass_3) y **Fern** (tallgrass_2, con tallgrass_4): MCPE 0.8.1 / RD-132211 / RD-20090515
  - **Oak Sapling**: MCPE 0.8.1 / RD-161348 (solo cambia el sapling de roble; los de abeto, abedul y jungla siguen igual)
  Añadidos en Beta 2 (cada bloque con su versión, MCPE 0.8.1 siempre la primera):
  - **Oak Planks**: + Classic 0.0.14a. **Cobblestone**: + Classic 0.0.14a. **Mossy Cobblestone**: + Classic 0.26. **Oak Sapling**: RD-161348 / Classic 0.0.13a.
  - **Lava**: Classic 0.0.12a. La animación (`LavaTexture`, `LavaSideTexture`) da los 5 colores y los alfas (201 / 148) de `still_lava.tga` y `flowing_lava.tga` (`LavaPalette.hpp`); con esta versión la lava se dibuja en la capa translúcida.
  - **Gold Ore**, **Sand**, **Oak Wood** (log y log_1), **Rose**, **Bricks**: Classic 0.0.14a (Rose 0.0.20a, Bricks 0.26). **Gravel**: 0.0.14a / 0.0.15a. **Glass**: 0.0.19a / 0.0.19a_01.
  - **Oak Leaves**: Classic 0.0.14a / 0.0.15a (leaves, leaves_4, leaves_opaque); solo la hoja de roble, con tint #FFFFFF.
  - **Block of Iron**: Classic 0.26. **Block of Gold**: Classic 0.0.20a (una textura) / Classic 0.26. Con 0.26 usan textura lateral, superior (`_1`) e inferior (`_2`), en tiles nuevos del atlas (10-13, fila 8).
  - **TNT**: Classic 0.26 cambia solo las caras laterales.
  - La pantalla Textures se desliza como GoldenPE Features, con 4 columnas (3 si los textos no caben).
  Con RD-132211 o RD-20090515 el color del césped es #FFFFFF; Grass y Fern tienen cada uno su versión y su tint (#FFFFFF con RD-132211 / RD-20090515).
  La música `complex.ogg` suena en bucle mientras la pantalla Textures está abierta.
  Los bloques que solo tienen MCPE 0.8.1 no aparecen en la pantalla.
  Un archivo de versión que falta para un bloque usa la textura de MCPE 0.8.1 de ese bloque (por ejemplo, Grass Block RD-20090515 usa los lados y la nieve de MCPE 0.8.1).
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

## Barrera invisible, océano y muros (Classic 0.0.12a y posteriores)

- **Barrera invisible**: fuera del mundo hay Invisible Bedrock, como en MCPE 0.8.1 original (`ChunkCache`, `EmptyLevelChunk` y `Tile::shouldRenderFace`). No se puede pasar de los bordes en X ni en Z, ni bajar de y = 0 (la barrera del suelo es la de `Entity` de Classic).
  Los bordes dependen del tamaño del mundo: 256 x 256, 512 x 512, 128 x 128 o 32 x 512 (Classic 0.0.13a). Antes los chunks estaban fijados a 256 bloques por lado: los mundos de 512 se cortaban a 256 bloques y el de 32 x 512 a 256 de largo.
- **Sin techo**: como en Classic, no hay barrera en y = 64. Se puede subir por encima de la altura del mundo.
- **Océano y muros**: fuera del mundo se dibujan el suelo de roca (y = 30), el océano (y = 32, con `ocean/water.tga`) y los muros de roca (`walls/rock.tga`) desde el suelo hasta y = 0, como en `compileSurroundingGround()` y `compileSurroundingWater()` de Classic 0.0.14a_08. Las texturas están en `assets/images/goldenpe/textures/walls` y `ocean`, con sus mipmaps.
- Solo tienen barrera, océano y muros los generadores de Classic 0.0.12a y posteriores. RubyDung, Classic 0.0.3a y MCPE 0.8.1 siguen como estaban.
- Sin probar en dispositivo: la sintaxis se comprobó con `g++ -fsyntax-only` contra las cabeceras de OpenGL, y la tabla de generadores y la geometría de los bordes con pruebas propias. El APK no se ha compilado ni jugado.

## Correcciones

- **Cuadro negro alrededor del sol**: `GameRenderer` dejaba el blend apagado al terminar el océano (un `EnableState` lo apaga
  al salir), y el sol usa blend aditivo, así que su fondo negro se veía. Ahora el blend queda encendido, como lo deja el bloque de agua.
- **Bloque seleccionado completamente blanco**: la selección usa `DST_COLOR/SRC_COLOR` (un destello blanco, como en MCPE 0.8.1) y
  necesita el blend encendido. Las nubes de los cielos "fancy" lo apagan, así que `GameRenderer` lo enciende antes de dibujar la selección.
- **Crash al crear un mundo de 32 x 512 (0.0.13a) o de 128 x 128**: `ChunkCache::saveAll` y `ExternalFileLevelStorage::tick` recorrían
  16 x 16 chunks y guardaban el `emptyChunk` de fuera del mundo, que no tiene bloques (SIGSEGV en `RakNet::BitStream::Write`). Ahora solo
  se recorren y se guardan los chunks cargados del mundo, con su tamaño real.
- **No se podían romper ni colocar bloques fuera de 256 x 256**: `Level::clip` (el bloque apuntado) y `Level::inRange` tenían 255 fijo.
  Ahora usan el tamaño del mundo. `validateSpawn` también busca el punto de aparición dentro de los bordes de su mundo, no de 256.
- **La posición del jugador se redirigía a 255.5**: `readPlayerData` la limitaba a ese valor en X y Z. Ahora el límite es el tamaño de
  su mundo menos 0.5. En 256 x 256 no cambia nada.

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
- **Agua animada**: `WaterTexture` ignoraba el UV que recibía y usaba el de `Tile::water`. Ahora usa el que recibe; como ambos son `still_water`, el resultado no cambia.
- **Fuga de memoria al descargar texturas**: `Textures::clear(1)` y `unloadTerrainAtlas` liberaban la imagen base pero no los mipmaps. Ahora también los liberan.
- **Texturas de bloques completamente blancas**: el atlas del terreno llevaba mipmaps aunque `GL_TEXTURE_MAX_LEVEL` no estaba disponible. En Android esa constante es siempre 0, porque `AppPlatform` la lee al construirse (un objeto global, antes de que exista el contexto GL), así que la cadena de mipmaps quedaba incompleta y los bloques se veían blancos. Ahora, sin esa constante, el atlas solo tiene el nivel base, como hacía `AppPlatform::loadTexture`.

## Archivos

- `app/src/main/assets/images/goldenpe/blocks/{base,mip0,mip1,mip2,mip3}/<bloque>/<versión>/<bloque>.tga`: una textura por archivo (16 x 16, y sus mipmaps de 8 x 8, 4 x 4, 2 x 2 y 1 x 1). Las versiones son `mcpe_0.8.1`, `rd-132211`, `rd-20090515` y `rd-161348`. Los nombres son los del antiguo `terrain.meta` (ya borrado; sus datos están en `rendering/BlockTextureTable.cpp`); las variantes de un mismo bloque son `<bloque>_1`, `<bloque>_2`... (la primera es el nombre sin número).
  El atlas del terreno (`terrain-atlas.tga`) se construye al cargar la textura, con los archivos de MCPE 0.8.1 o los de la versión elegida de cada bloque. Se han borrado `terrain.meta`, los `terrain-atlas*.tga` de `images/` y el atlas del pack Pre-Classic (`goldenpe/textures/preclassic/`): ya no los lee nada. Las posiciones de los tiles están en la tabla `rendering/BlockTextureTable.cpp`, generada una vez desde `terrain.meta`.
- `app/src/main/assets/sound/goldenpe/textures_screen/complex.ogg`: música de la pantalla Textures.
- `app/src/main/assets/images/goldenpe/mob/steve_mob.png`: skin de Steve.
- `app/src/main/assets/images/goldenpe/gui/`: flechas, botón de Steve e icono de GoldenPE Features.
- `app/src/main/assets/sound/goldenpe/goldenpe_features_screen/menu_options.ogg`: música (sin comprimir en el APK).
- `app/src/main/assets/images/gui/gui.png` y `touchgui.png`: los originales de MCPE 0.8.1.

Código nuevo: `level/gen/{TerrainGenerator,RD132211LevelSource,RD161348LevelSource,Classic003ALevelSource,ClassicLevelGen,Classic0012ALevelSource,Classic0012ALevelGen,Classic0013ALevelSource,Classic0013ALevelGen,Classic0013A03LevelSource,Classic0013A03LevelGen,Classic0014A08LevelSource,Classic0014A08LevelGen,Classic0015ALevelSource,Classic0015ALevelGen,Classic0019ALevelSource,Classic0019ALevelGen,NoiseMap}`, `util/JavaRandom.hpp`, `entity/Steve`,
`rendering/model/SteveModel`, `rendering/entity/SteveRenderer`, `rendering/TexturePack`, `GoldenPESettings`,
`gui/screens/{TerrainSettingsScreen,GoldenPEFeaturesScreen,TexturesScreen}`, `gui/buttons/TerrainSelectorButton`, `rendering/BlockTextureTable`.

## Limitaciones conocidas

- El límite de Steves cuenta los que están cargados en memoria. Los de chunks que aún no están cargados no cuentan
  hasta que se cargan, y entonces se descartan si ya hay tantos como el máximo.
- Con los Steves desactivados, sus datos se eliminan al cargar cada chunk y al guardarlo otra vez. Los mundos que no se
  abren conservan sus datos hasta entonces.
- Mossy Cobblestone también cambia la textura de los muros de piedra musgosa (comparten el mismo tile).
- Cambiar la textura de un bloque no reconstruye los chunks ya cargados (igual que antes).
- Classic 0.0.12a, Classic 0.0.13a_03, Classic 0.0.14a_08, Classic 0.0.15a y Classic 0.0.19a: el agua y la lava son quietas, como en el original, así que no fluyen.
- Classic 0.24 Survival Test: el agua y la lava del terreno son quietas, salvo la capa de lava del fondo (y = 0), que es en movimiento como en el original, y los líquidos que los árboles convierten al colocarse, que son raros (ningún mundo de prueba tuvo agua en movimiento). Las ticks programadas del original, que hacen fluir esos líquidos justo después de crearse, no se reproducen.
- Multijugador: `StartGamePacket` envía el generador y el tamaño como campos extra al final del paquete. El cliente crea el mundo con los dos, así que el terreno que genera coincide con el del servidor (con la misma semilla, el terreno depende del tamaño). Un paquete sin el tamaño, como el de una versión anterior de GoldenPE o el de MCPE 0.8.1 original, se lee como tamaño Normal.
- Sin probar en dispositivo: el multijugador con tamaños distintos de Normal (dos teléfonos o un servidor real), el scroll de GoldenPE Features, el render de Steve, el icono del menú principal, el mundo de Classic 0.0.12a, el sub-botón de tamaño con los mundos de Classic 0.0.13a, el mundo de Classic 0.0.13a_03, el mundo de Classic 0.0.14a_08, con sus árboles y sus tres tamaños, y el mundo de Classic 0.0.15a, con sus árboles, su grava bajo el agua y sus tres tamaños, y el mundo de Classic 0.0.19a, con sus árboles, sus cuevas y sus tres tamaños. Y el mundo de Classic 0.24 Survival Test, con sus árboles, sus flores, sus hongos, sus cuevas y sus tres tamaños.

- La aparición de animales (`MobSpawner`) sigue revisando solo 16 x 16 chunks, los primeros 256 x 256 bloques. En los mundos de
  512 x 512 o de 32 x 512 no aparecen animales en el resto del mundo.
- Sin probar en dispositivo, con las correcciones de esta versión: el sol y la selección, el guardado de los mundos de 512 x 512,
  32 x 512 y 128 x 128, la posición del jugador al volver a entrar, y colocar o romper bloques fuera de 256 x 256.

## Verificación

Todos los archivos C++ modificados, y los que incluyen cabeceras modificadas, pasan `g++ -fsyntax-only` con stubs de GL y de SDL.
El generador de Classic 0.0.3a se comprobó contra el `LevelGen.java` original, con sus `new Random()` sustituidos por las semillas del mundo: 12 semillas dan los mismos bloques byte a byte, compilando con clang y con g++ (fuera del proyecto).
El generador de Classic 0.0.12a se comprobó contra `Level.java` y `NoiseMap.java` originales, compilados con Java 21. Solo se sustituyeron sus dos `new Random()` por semillas del mundo; Minecraft, LWJGL y `Tile` se sustituyeron por stubs que conservan los ids. 47 semillas, incluidas `2147483647` y `-2147483648`, dan los mismos bloques byte a byte con -O0, -O2, -O3, -O3 con FMA y -march=native. Con la pila del flood fill reducida a 64 entradas, que activa el apilado de arrays del original, el resultado también coincide.
Con FMA, GCC fusiona `a * b + c` y el terreno cambia, así que el generador desactiva esa fusión con `#pragma clang fp contract(off)` y `#pragma GCC optimize("fp-contract=off")`.
Los archivos del generador de Classic 0.0.12a, `Dimension.cpp` y `TerrainGenerator.cpp` pasan `g++ -fsyntax-only -Wall` con las rutas de includes del proyecto, sin errores ni avisos.
Los arrays de cliente de Steve se comprobaron compilando el `Tesselator`, `MeshBuffer` y `SteveModel.cpp` reales contra una
GL simulada que registra el estado de los arrays (fuera del proyecto).

Texturas por bloque (pantalla Textures): la tabla `BLOCK_TEXTURE_TABLE` se generó desde `terrain.meta`, y sus 270 tiles se leen de los TGA individuales (base y mip0-mip3). Con la misma orientación que `stb_image`, los 1350 tiles (270 x 5 niveles) reconstruyen byte a byte el `terrain-atlas.tga` original y sus cuatro mipmaps (comprobado antes de borrarlos), así que con MCPE 0.8.1 el atlas no cambia. Todos los archivos de versión a los que apunta `TexturePack.cpp` existen en los cuatro niveles, con el formato y el tamaño correctos.
Los archivos de texturas pasan `g++ -fsyntax-only` con stubs de GL sin errores nuevos respecto al ZIP original (los stubs no comprueban los tipos de las llamadas a GL).
El generador de Classic 0.0.13a se comprobó contra `LevelGen.java` original compilado con Java 21, sustituyendo solo su `new Random()` por la semilla del mundo: 40 semillas, incluidas `2147483647` y `-2147483648`, dan los mismos bloques byte a byte en 256x256x64 y en 32x512x64 con -O0, -O2, -O3 y -O3 con `-march=native`. Con la pila del flood fill reducida a 1, 2, 3, 4 y 8 entradas, que activa el apilado de arrays del original, el resultado también coincide.
El generador de Classic 0.0.13a_03 se comprobó contra el `LevelGen.java` original de 0.0.13a_03 compilado con Java 21. Solo se cambió su `new Random()` por un `Random` con la semilla del mundo, para que el resultado sea comparable, y se hizo configurable el tamaño de su pila; `Minecraft`, `Level` y `Tile` se sustituyeron por stubs con los mismos ids. 42 semillas, incluidas `2147483647`, `-2147483648` y `-1`, dan los mismos bloques byte a byte con -O0. Con -O2, -O3, -O3 con `-march=native` y `-ffp-contract=fast`, esas comparaciones se repitieron con 8 de ellas, incluidas `2147483647` y `-2147483648`, y dan lo mismo. Con la pila del flood fill de 1, 2, 3, 8 y 64 entradas en el original, el resultado también coincide. Sin el pragma de contracción de FMA, compilando con `-O3 -march=native -ffp-contract=fast`, la semilla 1 sí cambia. No hay errores con AddressSanitizer ni con UBSan. `Classic0013A03LevelGen.cpp` y `TerrainGenerator.cpp` pasan `g++ -fsyntax-only -Wall -Wextra`. `Classic0013A03LevelSource.cpp` y `Dimension.cpp` no se pudieron compilar aquí porque faltan RakNet y Json en el entorno; `Classic0013A03LevelSource.cpp` se revisó línea a línea contra `Classic0012ALevelSource.cpp`, que sí compila en el proyecto.
Las clases de Classic 0.0.13a, `TerrainGenerator`, `LevelData`, `Dimension`, `Level`, `Steve` y las pantallas de creación pasan `g++ -fsyntax-only` y enlazan sus símbolos nuevos, con stubs de GLES.
El generador de Classic 0.0.14a_08 se comprobó contra el `LevelGen.java` original de 0.0.14a_08 compilado con Java 21. Solo se sustituyeron su `new Random()` por un `Random` con la semilla del mundo, y `Minecraft`, `Level` y `Tile` por stubs con los mismos ids. 20 semillas, incluidas `2147483647`, `-2147483648` y `-1`, dan los mismos bloques byte a byte en 128x128x64 y en 256x256x64 (40 comparaciones), y 3 de ellas en 512x512x64. Con la pila del flood fill reducida a 1, 2, 3, 8, 64 y 1000 entradas, que activa el apilado de arrays del original (con el tamaño real no llega a usarlo), el resultado también coincide (72 comparaciones). En esas pruebas hay árboles, minerales, arena, grava, agua y lava.
El generador de Classic 0.0.15a se comprobó contra el `LevelGen.java` original de 0.0.15a compilado con Java 21. Solo se sustituyó su `new Random()` por un `Random` con la semilla del mundo, y su `new int[1048576]` de la pila del flood fill por un tamaño configurable, sin tocar el ruido ni el resto del algoritmo. `Minecraft`, `Level` y `Tile` se sustituyeron por stubs con los mismos ids. 12 semillas, incluidas `2147483647`, `-2147483648` y `-1`, dan los mismos bloques byte a byte en 128x128x64 y en 256x256x64, y 4 de ellas en 512x512x64. Con la pila del flood fill de 1, 2, 3, 8 y 64 entradas, que activa el apilado de arrays del original, el resultado también coincide. Con -O0, -O2, -O3, -O3 con `-march=native` y `-ffp-contract=fast` también coincide. En esas pruebas hay árboles, agua, lava, arena, grava y los tres minerales.
La lista de generadores, los tamaños y las dimensiones se probaron con un programa aparte. Ese programa también prueba el generador de Classic 0.0.15a: su posición en la lista, sus tres tamaños, el ciclo del sub-botón y que los generadores anteriores no cambian. `Classic0015ALevelGen.cpp`, `Classic0015ALevelSource.cpp` y `Dimension.cpp` pasan `g++ -fsyntax-only -Wall` sin avisos nuevos (los que quedan son de `Random.hpp`, que ya existían). El generador compila con `-Wall -Wextra` sin avisos, y `Classic0014A08LevelSource.cpp` y `Dimension.cpp` pasan `g++ -fsyntax-only`. `TerrainSettingsScreen.cpp` no se pudo compilar aquí porque faltan las cabeceras de OpenGL: su cambio es solo la llamada a `cycleSelectedSize()`, que existe en `TerrainGenerator.hpp`.
El generador de Classic 0.0.19a se comprobó contra el `LevelGen.java` original de 0.0.19a compilado con Java 21. Solo se sustituyó su `new Random()` por un `Random` con la semilla del mundo, y su pila de coordenadas por un tamaño configurable; `Minecraft`, `Level` y `Tile` se sustituyeron por stubs con los mismos ids. 25 mundos (de 128, 256 y 512 de lado, con semillas normales y extremas como `2147483647`, `-2147483648` y `0`) dan el mismo hash que el original, y 5 de ellos dan los mismos bloques byte a byte. 10 de esos mundos dan lo mismo con -O0, -O2, -O3, -O3 con `-march=native` y `-ffp-contract=fast`, y 4 con la pila del flood fill de 1, 2, 3, 8, 64 y 1000 entradas, que activa el apilado de arrays del original. Las alturas de las columnas de los mundos de 512 están entre 23 y 46 en las semillas probadas, así que la guarda de `addBeaches()` (que en el original provocaría un acceso fuera del array por encima de 63) no se activa. Los árboles de Classic 0.0.15a y de Classic 0.0.19a dan la misma salida en 36 terrenos aleatorios. `TerrainGenerator.cpp` responde igual que antes para los tamaños y las dimensiones de los generadores 0 a 8. El ciclo del sub-botón solo cambia de sentido en Classic 0.0.14a_08 y Classic 0.0.15a; en Classic 0.0.13a no cambia, porque solo tiene dos tamaños. El paquete `StartGamePacket` se comprobó con el `BitStream` de RakNet del proyecto: 40 combinaciones de generador (0 a 9) y tamaño (0 a 3) hacen ida y vuelta, y los paquetes de una versión anterior de GoldenPE y de MCPE 0.8.1 original se leen con tamaño 0. `Classic0019ALevelGen.cpp`, `Classic0019ALevelSource.cpp` y `Dimension.cpp` pasan `g++ -fsyntax-only` con las rutas de includes del proyecto, sin avisos propios (los de `Dimension.cpp` y `Classic0019ALevelSource.cpp` vienen de headers ya existentes).
El generador de Classic 0.24 Survival Test se comprobó contra el `LevelGen.java` y el `Level.java` originales de 0.24, compilados con Java 21. Solo se sustituyeron sus `new Random()` por semillas del mundo, `Minecraft`, LWJGL, el sonido y el render por stubs, y `spawnEntities()` por un método vacío, porque los mobs no cambian los bloques. Con 25 semillas de 256 x 256, 69 de 128 x 128 y 2 de 512 x 512 (entre ellas `2147483647`, `-2147483648`, `-7` y `0`), los bloques coinciden byte a byte, compilados con -O2. Con -O3, `-march=native` y `-ffp-contract=fast`, también coinciden en 3 de ellas. Un primer fallo, que el original consume un número del `Random` del Level antes de los árboles (su `randValue`), se encontró y se corrigió con esta comparación.
Las operaciones de `setTile` (los vecinos, la arena y la grava que caen, el agua y la lava que se convierten, y la regla de la frontera) se comprobaron por separado con 400 escenarios aleatorios contra el `Level.setTile` original: todos coinciden. Con los vecinos desactivados en el port, los 400 cambian, así que la prueba sí detecta un fallo. En los mundos de prueba casi no aparecen esos efectos (ninguna de 60 semillas los activa), por eso se verifican con esta prueba y no con los mundos.
`TerrainGenerator.cpp`, `Classic0024LevelGen.cpp`, `Classic0024LevelSource.cpp`, `Dimension.cpp`, `LevelData.cpp` y `TerrainSettingsScreen.cpp` pasan `g++ -fsyntax-only -Wall -Wextra` con stubs de RakNet, JsonCpp y GL, sin avisos propios. Los archivos `Level.cpp`, `CreateWorldScreen.cpp`, `ServerSideNetworkHandler.cpp` y `ClientSideNetworkHandler.cpp` no se pudieron comprobar completos, porque les faltan cabeceras de RakNet que no están en el zip; en el zip original dan el mismo número de errores que en el modificado. El paquete `StartGamePacket` no se ha vuelto a probar con el id 10: pasa el entero sin límite, y `LevelData` lo valida con `isValid()`.
No se ha ejecutado el juego ni compilado el APK en este entorno.
