# Squelette

## Ordre d'appel

```cpp
std::ostringstream messages;
core::Config config;
DeviceModuleCore core{config};
ConsoleModule module{core, messages};
module.Start();
```

[`src/core/console/main.cpp`](src/core/console/main.cpp) construit ainsi l'application. [`src/test/gen/example1_test.cpp`](src/test/gen/example1_test.cpp) fait la même chose avec `TestModuleWrapper`, puis appelle `wrapper.Start()` dans `SetUp`.

1. Constructeur de `IModuleCore`. `DeviceModuleCore core{config}` construit d'abord cette base.
2. Constructeur de `IModuleWrapper`. `ConsoleModule` et `TestModuleWrapper` en héritent : cette base est construite avant les membres du module.
3. `IModuleCore::SetWrapper`. Le corps du constructeur du module appelle `core_.SetWrapper(*this)`, dans [`src/core/gen/console_module.cpp`](src/core/gen/console_module.cpp) et [`src/test/gen/test_module_wrapper.cpp`](src/test/gen/test_module_wrapper.cpp).
4. `IModuleWrapper::Start`. L'appelant l'invoque une fois l'objet construit. La méthode s'écrit `Start`.

## Fichiers à générer

- [`src/core/gen/IModule.gen.hpp`](src/core/gen/IModule.gen.hpp)
- [`src/core/gen/console_module.hpp`](src/core/gen/console_module.hpp), [`src/core/gen/console_module.cpp`](src/core/gen/console_module.cpp)
- [`src/core/console/main.cpp`](src/core/console/main.cpp)
- [`src/test/gen/TestWrapperImpl.hpp`](src/test/gen/TestWrapperImpl.hpp), [`src/test/gen/test_module_wrapper.cpp`](src/test/gen/test_module_wrapper.cpp)
- [`src/test/gen/example1_test.cpp`](src/test/gen/example1_test.cpp)

## Fichiers à copier

- [`libs/timer/Timer.hpp`](libs/timer/Timer.hpp), [`libs/timer/Timer.cpp`](libs/timer/Timer.cpp)
- [`libs/async_call/async_call.hpp`](libs/async_call/async_call.hpp)
- [`libs/variant_map/variant_map.hpp`](libs/variant_map/variant_map.hpp)
- [`libs/enum_ostream/enum_ostream.hpp`](libs/enum_ostream/enum_ostream.hpp)

## Fichiers à implémenter

- [`src/core/device_module_core.hpp`](src/core/device_module_core.hpp)
- [`src/core/device_module_core.cpp`](src/core/device_module_core.cpp)
