PUNTO DE VENTA PARA WINDOWS 11 - GUÍA PARA OBTENER EL EXE
=========================================================

No necesitas instalar Qt, Qt Creator, C++, CMake ni ningún compilador en tu PC.
GitHub compilará el programa en la nube y te permitirá descargar el paquete.

PARTE 1. Crear tu cuenta gratuita
---------------------------------
1. Entra a https://github.com/signup
2. Crea tu cuenta y confirma tu correo.
3. Inicia sesión en https://github.com

PARTE 2. Crear un repositorio
-----------------------------
1. Abre https://github.com/new
2. En Repository name escribe: PuntoVentaAbarrotes
3. Selecciona Public (así puedes usar los minutos gratuitos de GitHub Actions
   para repositorios públicos sin consumir minutos de tu cuota privada).
4. No marques la opción para agregar README, .gitignore ni licencia.
5. Pulsa Create repository.

PARTE 3. Subir los archivos del proyecto
----------------------------------------
1. En el repositorio nuevo, pulsa Add file > Upload files.
2. Abre la carpeta PuntoVentaAbarrotes que viene en este paquete.
3. Sube TODO su contenido, conservando las carpetas src, include y
   .github/workflows. Es importante que el archivo
   .github/workflows/build-windows.yml quede exactamente en esa ruta.
4. Escribe como mensaje: Primer proyecto del punto de venta.
5. Pulsa Commit changes.

NOTA: .github es una carpeta oculta en algunos equipos. En el Explorador de
Windows activa Vista > Mostrar > Elementos ocultos para verla. Si el navegador
no permite subir esa carpeta, crea la ruta desde GitHub con Add file > Create
new file y nombra el archivo exactamente:
.github/workflows/build-windows.yml
Después pega el contenido del archivo build-windows.yml incluido en este paquete.

PARTE 4. Esperar la compilación automática
------------------------------------------
1. En tu repositorio abre la pestaña Actions.
2. Verás el flujo "Compilar Punto de Venta para Windows".
3. Si no comienza automáticamente, abre ese flujo, pulsa Run workflow y
   después el botón verde Run workflow.
4. Espera a que termine. Debe aparecer un indicador verde de éxito.

PARTE 5. Descargar el programa
------------------------------
1. Abre la ejecución que terminó correctamente.
2. Baja hasta Artifacts.
3. Descarga PuntoVenta-Windows11-Portable.
4. Extrae el ZIP en tu PC.
5. Abre la carpeta extraída y ejecuta PuntoVenta.exe.

IMPORTANTE
----------
- El PIN inicial es 1234. Cámbialo desde Configuración al iniciar.
- Conserva la carpeta data junto al ejecutable; ahí se guardará la base de datos.
- Haz copias de seguridad periódicas del archivo data/punto_venta.db.
- La primera compilación puede tardar varios minutos.
- El artefacto de GitHub Actions se conserva 30 días; descárgalo y guárdalo.
- Este proyecto es una base de punto de venta y debe probarse con datos de
  ejemplo y con tu impresora antes de usarlo en operaciones reales.
- No compartas públicamente datos reales de ventas ni la base de datos.
