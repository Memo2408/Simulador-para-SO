# Simulador de memoria y procesos

Proyecto final de Sistemas Operativos del equipo 5. Ingeniería en Sistemas Computacionales, Universidad Autónoma de Aguascalientes.

Simulador hecho en C++. Coloca los procesos en memoria con Primer Ajuste o con Buddy System y los atiende con Round Robin. Tiene una interfaz de texto (simulador.exe) y una interfaz gráfica (simulador-grafico.exe); las dos usan el mismo código de la carpeta src.

## Integrantes

- Guillermo: Primer Ajuste e integración
- Germán: menú y generador de procesos
- Leonardo: Buddy System
- Héctor: ciclo y Round Robin

## Compilar y ejecutar

Se necesita g++ (WinLibs). En Windows:

```
.\compilar.bat
.\simulador.exe
.\simulador-grafico.exe
```

Con las Build Tools de Microsoft (Visual C++) se compila con `.\compilar-msvc.bat`.

En Linux solo se compila la interfaz de texto:

```
g++ -std=c++17 -O2 -Wall -o simulador src/*.cpp
./simulador
```

Las pruebas van en la carpeta pruebas, cada una con su propio main().

## Uso

En las dos interfaces se elige el algoritmo, el tamaño de la memoria (1, 4 u 8 MB), el cuanto del sistema, el tamaño máximo de memoria de proceso, el tamaño máximo del cuanto por proceso y la velocidad. La simulación no inicia si falta algún dato.

Los procesos se generan al azar y siempre hay uno listo para entrar. La velocidad se puede cambiar durante la simulación y la simulación termina con la tecla S.

En la interfaz gráfica, mientras corre la simulación, la ventana «Principales indicadores» muestra los procesos atendidos hasta ese momento y la memoria ocupada. Al terminar se muestran dos estadísticas, en la ventana «Estadísticas» de la interfaz gráfica y al final de la salida en la de texto: el número total de procesos atendidos (los que terminaron) y el porcentaje de ocupación de memoria (el promedio de todos los ciclos). La memoria ocupada se mide en cada ciclo mientras se atiende, después de que entra el proceso del ciclo.

La barra «MEMORIA AL INICIAR CICLO» muestra la memoria después de que entra el proceso del ciclo y «MEMORIA AL TERMINAR CICLO», la memoria al cierre. En las dos, cada bloque mide en proporción a su tamaño (en Buddy, cada mitad por separado). Cada proceso muestra su número y su tamaño, y cada hueco su tamaño, si caben (la letra se hace más chica si hace falta); si no caben, su rótulo va debajo de la barra mientras haya lugar.

## Ramas

Cada integrante trabaja en su rama: primer-ajuste, buddy, ciclo-rr y menu. Cada parte se integra a main con un pull request.
