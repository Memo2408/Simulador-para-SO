# Simulador de memoria y procesos

Proyecto final de Sistemas Operativos, equipo 5. Ingeniería en Sistemas Computacionales, UAA.

Simulador en C++ que coloca procesos en memoria con Primer Ajuste o Buddy System y los atiende con Round Robin. Tiene dos versiones: la de texto (simulador.exe) y la gráfica (simulador-grafico.exe). Las dos usan el mismo código de src.

## Integrantes

- Guillermo: Primer Ajuste e integración
- Germán: menú y generador de procesos
- Leonardo: Buddy System
- Héctor: ciclo y Round Robin

## Compilar

Con g++ (WinLibs), en Windows:

```
.\compilar.bat
```

Eso genera simulador.exe y simulador-grafico.exe. Con Visual C++ también se puede compilar con `.\compilar-msvc.bat`.

En Linux solo compila la versión de texto:

```
g++ -std=c++17 -O2 -Wall -o simulador src/*.cpp
./simulador
```

Las pruebas están en la carpeta pruebas y cada una tiene su propio main().

## Cómo se usa

Se elige el algoritmo, la memoria (1, 4 u 8 MB), el cuanto del sistema, el tamaño máximo de proceso, el cuanto máximo por proceso y la velocidad. Si falta un dato no arranca.

Los procesos salen al azar. La velocidad se puede cambiar mientras corre y con la tecla S se termina (en Linux se para con Ctrl+C). Al terminar se muestran dos estadísticas: procesos atendidos y porcentaje de ocupación de memoria.

En la versión gráfica:

- MEMORIA AL INICIAR CICLO es la memoria ya con el proceso que entró, y MEMORIA AL TERMINAR CICLO es como queda al final.
- Los bloques miden según su tamaño. Cada proceso trae su número y su tamaño, y los huecos dicen HUECO y su tamaño. En Buddy el tamaño es el del bloque.
- Si un bloque es muy angosto, el texto va vertical o abajo de la barra.
- La ventana Principales indicadores va mostrando los procesos atendidos y la memoria ocupada mientras corre.

## Ramas

Cada quien trabajó en su rama (primer-ajuste, buddy, ciclo-rr y menu) y todo se juntó en main con pull requests.
