# Cartones digitales de bingo

Web estática para generar y marcar tres cartones de bingo español de 90 bolillas. No requiere servidor ni dependencias.

## Uso

- Cada cartón tiene 3 filas, 9 columnas y 15 números (5 por fila).
- Las columnas respetan los rangos 1–9, 10–19, ..., 80–90.
- Los números de cada columna quedan ordenados de arriba hacia abajo.
- Tocá un número para marcarlo o desmarcarlo.
- Los cartones y sus marcas se guardan en LocalStorage.
- Cada cartón se puede compartir con un enlace individual.
- Se puede imprimir la tanda de tres cartones.

## Publicación en GitHub Pages

El workflow de .github/workflows/cartones-pages.yml publica únicamente esta carpeta. En el repositorio, entrá a Settings → Pages y seleccioná GitHub Actions como método de publicación. Después de habilitarlo, cada push a main que toque esta carpeta ejecuta el despliegue.

El repositorio se mantiene privado. La publicación de Pages desde un repositorio privado depende del plan de GitHub.
