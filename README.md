# json_test

Projet C++17 qui simule un dispositif et vérifie les messages qu'il émet.

`DeviceModuleCore` implémente la logique du dispositif derrière `IModuleWrapper`. À la réception d'une `config` puis d'une commande `START`, chaque tick du minuteur envoie des messages `state`, `measure` ou `alarm`. `TestModuleWrapper` enregistre le dernier message de chaque nom dans une `VariantMap`. Son usage est décrit dans [`libs/variant_map/README_fr.md`](libs/variant_map/README_fr.md). `Timer` fait avancer un temps virtuel, sans attendre le temps réel. Son usage est décrit dans [`libs/timer/README_fr.md`](libs/timer/README_fr.md). `AsyncCall` lit le clavier de `json_test_app`. Son usage est décrit dans [`libs/async_call/README_fr.md`](libs/async_call/README_fr.md). `ENUM_OSTREAM` écrit le nom d'un énumérateur sur un flux. Son usage est décrit dans [`libs/enum_ostream/README_fr.md`](libs/enum_ostream/README_fr.md). L'ordre d'appel et le classement des fichiers sont décrits dans [`squelette.md`](squelette.md).

[`specification_dsl_suite.md`](specification_dsl_suite.md) décrit un DSL de tests au format JSON. [`example1.json`](example1.json) est une suite d'exemple pour ce DSL. Les tests du dépôt sont écrits en C++ avec GoogleTest et rejouent ce scénario : aucun programme ne charge le fichier JSON.

## Prérequis

- CMake 3.16 ou plus récent
- un compilateur C++17

GoogleTest 1.15.2 est téléchargé par CMake (FetchContent) lors de la première configuration. Cette étape a besoin d'un accès réseau.

## Compiler

Depuis la racine du dépôt, avec le générateur Visual Studio :

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

Cela produit la bibliothèque `json_test`, l'exécutable `json_test_app` et le binaire de tests `json_test_tests`.

## Lancer

```powershell
.\build\Debug\json_test_app.exe
```

Le programme tourne en temps réel. Au démarrage, il affiche les commandes, chacune validée par Entrée :

- `a` envoie la commande `START`
- `b` envoie la config (`interval_ms` 100, `threshold` 30.5)
- Entrée seul réaffiche ces commandes
- `q`, ou la fin du flux, quitte

Toute autre ligne affiche `receive unknown line` suivi du texte saisi.

Les messages `state`, `measure` et `alarm` du dispositif s'affichent sur la sortie standard.

## Tester

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

On peut aussi lancer le binaire directement :

```powershell
.\build\src\test\Debug\json_test_tests.exe
```

Trois tests de `SuiteDispositif` (`DemarrageDuDispositif`, `MesureSousLeSeuil`, `SeuilDepasse`) doivent passer. `ArretDuDispositif` échoue volontairement : le traitement de la commande `STOP` est laissé inactif dans [`src/core/device_module_core.cpp`](src/core/device_module_core.cpp).
