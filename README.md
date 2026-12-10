# Punto de Venta para Abarrotes (C++ / Qt 6 / SQLite)

Aplicación de escritorio para Windows con:
- Punto de venta con seis pestañas independientes.
- Ventas pendientes persistentes por pestaña.
- Catálogo de productos: alta, edición, búsqueda y desactivación.
- Control de existencias.
- Ventas del día e historial mensual.
- Apertura, entradas/retiros y corte de caja.
- Ticket imprimible para impresora térmica de 80 mm.
- Acceso de administrador mediante PIN local.

## Requisitos para compilar

- Windows 10/11 de 64 bits.
- Qt 6 (componentes: Qt Widgets, Qt SQL y Qt Print Support).
- CMake 3.21 o superior.
- Visual Studio 2022 (MSVC 64-bit) o MinGW compatible con tu instalación de Qt.

## Compilación con Qt Creator

1. Abre Qt Creator.
2. Selecciona `File > Open File or Project`.
3. Abre `CMakeLists.txt`.
4. Selecciona un kit Qt 6 de 64 bits.
5. Configura y compila el proyecto.
6. Ejecuta `PuntoVenta`.

## Compilación desde terminal (ejemplo MSVC)

Abre "Developer Command Prompt for VS 2022" y configura el entorno de Qt:

```bat
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2022_64
cmake --build build --config Release
```

Ajusta la ruta `C:\Qt\6.x.x\msvc2022_64` a la versión y ubicación real de Qt instalada.

## Crear carpeta portable con DLL

Después de compilar en Release, copia el ejecutable a una carpeta, por ejemplo `dist`, y ejecuta desde una terminal de Qt:

```bat
mkdir dist
copy build\Release\PuntoVenta.exe dist\
windeployqt dist\PuntoVenta.exe
```

Asegúrate de que `windeployqt` corresponda al mismo kit (MSVC o MinGW) con el que compilaste. Comprueba que se copie el plugin SQL SQLite (`sqldrivers/qsqlite.dll`). Mantén la carpeta `data` junto al EXE; el programa la crea automáticamente.

## Acceso inicial

PIN de administrador: `1234`.

Cámbialo desde la pestaña Configuración. El nuevo PIN se solicita al reiniciar la aplicación.

## Base de datos y respaldos

La base de datos se crea en `data/punto_venta.db`, junto al ejecutable. Para respaldar, cierra el programa y copia ese archivo a un lugar seguro.

## Uso básico

1. Inicia el programa e introduce el PIN.
2. En Corte de caja, abre caja e indica el fondo inicial.
3. Registra productos en Productos.
4. En Punto de venta, escanea el código o busca por nombre.
5. Cambia de pestaña para mantener hasta seis carritos independientes.
6. Usa Guardar pendiente para persistir el carrito; Recuperar pendiente lo carga en su pestaña.
7. Cobra la venta. El stock se descuenta dentro de una transacción.
8. Consulta Ventas del día e Historial mensual.
9. Realiza el corte y captura el efectivo contado.

## Alcance y consideraciones

Esta entrega es una base funcional para compilar y probar, no un sistema fiscal certificado. Antes de operar comercialmente, valida el comportamiento con tu impresora concreta, revisa el tratamiento de devoluciones/cancelaciones, protege el PIN, implementa respaldos automáticos y prueba el cierre de caja con escenarios reales. El historial mensual consulta el mes calendario actual; puede ampliarse con selectores de mes/año en la siguiente iteración.
