# TP Threads

Sistema cliente-servidor multihilos para un juego inspirado en Stardew Valley

## Compilacion

```bash
make -f MakefileSockets
```

Para eliminar los binarios y archivos .o:
```bash
make -f MakefileSockets clean
```
---

## Ejecucion

#### Servidor
Se inicia indicando el puerto de escucha:
```bash
./server puerto
```

#### Cliente
Se conecta al server indicando el hostname del servidor y el puerto:
```bash
./client hostname puerto
```
---
El TDA Socket (y los archivos que este utiliza, resolvererror.cpp/.h, liberror.cpp/.h y resolver.cpp/h)
son del [repositorio provisto por la cátedra.](https://github.com/eldipa/hands-on-sockets-in-cpp)
El TDA Thread y Queue son de [otro repositorio provisto por la catedra](https://github.com/eldipa/hands-on-threads)