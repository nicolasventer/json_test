# Timer

## Description

Timer est une **bibliothèque C++** qui **planifie des callbacks** en temps virtuel ou en temps réel. Les callbacks s'exécutent seulement depuis `sleep`, sur le thread appelant. `Timer` ne possède aucun thread : tant que personne n'appelle `sleep`, rien ne part. Copie et déplacement sont interdits.

## Fonctionnalités

- Temps virtuel : `sleep` avance l'horloge sans attendre
- Temps réel : `sleep` bloque avec `std::this_thread::sleep_for`, à partir de `steady_clock`
- Tâches répétées avec `executeAt` et `executeAtEx`
- Tâches uniques avec `executeOnceAt` et `executeOnceAtEx`
- Handles internes, ou un `std::unique_ptr<TaskHandle>` possédé par l'appelant
- `bImmediateExecute` pour placer la première échéance à `now()`
- Annuler une tâche en détruisant ou en libérant son handle
- Mettre en pause et reprendre une tâche ; le temps passé en pause ne part pas en rafale
- Interrompre `sleep` avec `CancellationToken`
- Rattrapage des périodes manquées en rafale
- Aucun thread possédé ; les callbacks s'exécutent sur le thread qui a appelé `sleep`

## Prérequis

- **C++17** ou plus récent, et **C++20** sous MSVC parce que [`Timer.cpp`](Timer.cpp) utilise des initialiseurs désignés
- Bibliothèque standard seulement (`chrono`, `thread`, `functional`, `memory`, `vector`)
- Inclure [`Timer.hpp`](Timer.hpp) et compiler [`Timer.cpp`](Timer.cpp)

## Exemple

```cpp
#include "Timer.hpp"

#include <chrono>
#include <iostream>

int main()
{
	Timer timer;
	timer.startVirtual();

	int ticks = 0;
	timer.executeAt(std::chrono::milliseconds{100}, [&] {
		++ticks;
		std::cout << "tick " << ticks << " at " << timer.now().count() << " ms\n";
	});

	timer.sleep(std::chrono::milliseconds{350});
	std::cout << "now " << timer.now().count() << " ms\n";
}
```

**Sortie :**

```
tick 1 at 100 ms
tick 2 at 200 ms
tick 3 at 300 ms
now 350 ms
```

`startVirtual` remet le temps à 0. La tâche répétée est due à 100 ms, puis 200 ms, puis 300 ms. `sleep(350)` avance le temps virtuel et exécute ces trois callbacks. La prochaine échéance serait 400 ms, donc `sleep` s'arrête à 350 ms.

## Utilisation

### Informations importantes

- Les callbacks s'exécutent seulement pendant `sleep`. `executeAt` et les autres appels de planification enregistrent une tâche ; ils ne l'invoquent pas.
- Les callbacks s'exécutent sur le thread qui a appelé `sleep`. `Timer` ne possède aucun thread.
- En temps réel, `sleep` bloque ce thread avec `std::this_thread::sleep_for`. En temps virtuel, `sleep` avance l'horloge sans attendre.
- `sleep(duration, token)` peut revenir plus tôt lorsque `token.cancel()` est appelé. `cancel()` et `cancelled()` s'exécutent sur le même thread que `sleep`, en général depuis une callback. Déjà annulé à l'entrée, `sleep` revient tout de suite. Sans tâche planifiée, l'annulation en temps réel n'est vue qu'après la tranche `sleep_for` en cours.
- Les périodes en retard se rattrapent en rafale. À 10 Hz, si une callback dure 1 s, le poll suivant exécute la callback environ 10 fois.

Sans `startVirtual` ni `startReal`, le minuteur reste inactif et `sleep` revient tout de suite. Une durée négative ne fait rien. Une période nulle ou négative devient 1 ms.

`std::this_thread::sleep_for` ne garantit pas un réveil exact. Sous Windows, la cadence réelle oscille autour de la période demandée.

Détruire `Timer` n'appelle aucune callback. Le destructeur détache chaque `TaskHandle` encore lié, puis détruit ses tâches. Un `unique_ptr<TaskHandle>` qui survit au `Timer` ne fait plus rien.

### API

```cpp
// Passe en temps virtuel et le remet à 0. sleep avance ce temps sans attendre.
void timer.startVirtual();

// Passe en temps réel. L'origine est steady_clock::now(). sleep bloque le thread appelant.
void timer.startReal();

// Temps virtuel, ou temps écoulé depuis startReal, en millisecondes. Reste à 0 tant que le minuteur est inactif.
std::chrono::milliseconds timer.now() const;

// Avance le temps virtuel, ou bloque, jusqu'à ce que duration soit écoulée, en déclenchant les tâches dues.
// Sans effet si le minuteur est inactif ou si duration est négative.
void timer.sleep(std::chrono::milliseconds duration);

// Comme sleep(duration). Revient plus tôt lorsque token est annulé, consulté entre les étapes existantes.
// Déjà annulé à l'entrée : revient tout de suite. Le temps virtuel reste à la dernière étape terminée.
void timer.sleep(std::chrono::milliseconds duration, const Timer::CancellationToken& token);

// Tâche répétée possédée par le minuteur. Première échéance à now() + period, ou à now() si bImmediateExecute est vrai.
// Les suivantes restent espacées d'une période. La callback s'exécute depuis sleep, pas depuis cet appel.
// Une période nulle ou négative devient 1 ms.
void timer.executeAt(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Même tâche répétée. La callback reçoit le handle et peut appeler release().
void timer.executeAt(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);

// L'appelant possède le handle. La tâche vit jusqu'à la destruction de ce handle.
// Première échéance à now() + period, ou à now() si bImmediateExecute est vrai. Les suivantes restent espacées d'une période.
// Ignorer le retour détruit le temporaire à la fin de l'instruction, donc retire la callback tout de suite.
std::unique_ptr<Timer::TaskHandle> timer.executeAtEx(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Même tâche répétée possédée par l'appelant. La callback reçoit le handle et peut appeler release().
std::unique_ptr<Timer::TaskHandle> timer.executeAtEx(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);

// Tâche unique possédée par le minuteur. Due une fois à now() + period, ou à now() si bImmediateExecute est vrai, puis release().
// La callback s'exécute depuis sleep, pas depuis cet appel. Une période nulle ou négative devient 1 ms.
void timer.executeOnceAt(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Même tâche unique. La callback reçoit le handle et peut appeler release().
void timer.executeOnceAt(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);

// L'appelant possède le handle. La tâche part une fois à now() + period, ou à now() si bImmediateExecute est vrai, puis release().
// Détruire le handle avant cette échéance annule la tâche.
// Ignorer le retour détruit le temporaire à la fin de l'instruction, donc retire la callback tout de suite.
std::unique_ptr<Timer::TaskHandle> timer.executeOnceAtEx(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Même tâche unique possédée par l'appelant. La callback reçoit le handle et peut appeler release().
std::unique_ptr<Timer::TaskHandle> timer.executeOnceAtEx(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);
```

Sur chaque fonction de planification, la surcharge `void()` ignore le handle. La surcharge `void(TaskHandle&)` le reçoit. Une lambda à un argument, comme `[](const auto&) {}`, choisit la surcharge avec handle. Un callable qui convient aux deux surcharges est ambigu.

`bImmediateExecute` à `true` place la première échéance à `now()`. La callback s'exécute toujours seulement depuis `sleep`, et les suivantes d'une tâche répétée restent espacées d'une période.

### TaskHandle

`executeAt` et `executeOnceAt` gardent le handle en interne. `executeAtEx` et `executeOnceAtEx` renvoient `std::unique_ptr<TaskHandle>`. Détruire ce pointeur, ou appeler `release()`, retire la callback. Un second `release()` ne fait rien. Le destructeur appelle `release()`. Copie et déplacement sont interdits.

```cpp
auto handle = timer.executeAtEx(std::chrono::milliseconds{100}, [] {
	// toutes les 100 ms, tant que handle est vivant
});

timer.sleep(std::chrono::milliseconds{500});
handle->release(); // ou laisser handle sortir de portée
```

`executeOnceAt` part une fois, puis `release()`. Après le retour de la callback, ou si elle lance une exception, la tâche n'est plus planifiée. Un saut d'horloge ne déclenche pas de rafale supplémentaire. Conserver le pointeur `executeOnceAtEx` jusqu'à l'échéance ; le détruire plus tôt annule la tâche. Après cette unique exécution, détruire un handle restant ne fait rien.

```cpp
timer.executeOnceAt(std::chrono::milliseconds{100}, [] {
	// une fois, à t = 100 ms
});
```

```cpp
// Retire cette tâche. Un second appel ne fait rien.
void handle.release();

// Fige cette tâche. Le temps passé en pause ne compte pas pour son échéance.
// Un second appel ne fait rien. Un handle libéré ne fait rien.
void handle.pause();

// Reprend une tâche en pause. Son échéance avance du temps passé en pause.
// Ne fait rien si la tâche n'est pas en pause, ou si le handle est libéré.
void handle.resume();

// Vrai seulement pendant la pause de cette tâche.
bool handle.paused() const;
```

### CancellationToken

L'appelant possède le jeton. Celui-ci doit survivre à ce `sleep`. Copie et déplacement sont interdits. `cancel()` marque le jeton comme annulé. Un second appel ne fait rien. Le drapeau reste levé. `cancel()` et `cancelled()` s'exécutent sur le même thread que `sleep`.

```cpp
Timer::CancellationToken stop;
timer.executeOnceAt(std::chrono::milliseconds{100}, [&stop] {
	stop.cancel();
});
timer.sleep(std::chrono::milliseconds{500}, stop);
```

`sleep` consulte le jeton entre les étapes existantes. Déjà annulé à l'entrée, il revient tout de suite : le temps virtuel n'avance pas, et le temps réel n'attend pas. En temps virtuel, l'horloge reste à la dernière étape terminée. Une callback qui appelle `cancel()` termine d'abord le poll en cours. Les tâches déjà dues à l'instant courant partent encore avant la consultation suivante. En temps réel, l'annulation est vue après la tranche `sleep_for` en cours. Sans tâche planifiée, cette tranche peut durer le reste de la durée demandée.

```cpp
// Marque le jeton comme annulé. Un second appel ne fait rien. Le drapeau reste levé.
void stop.cancel();

// Vrai après cancel().
bool stop.cancelled() const;
```

### Pause/Reprise

`pause()` fige le compte à rebours de cette tâche. `sleep` continue les autres tâches et n'attend pas une tâche en pause. Un second `pause()` ne fait rien, donc l'instant figé ne bouge pas. `resume()` avance l'échéance du temps passé en pause, puis la tâche reprend avec le même temps restant. Le temps passé en pause ne part pas en rafale. `resume()` alors que la tâche tourne ne fait rien. Mettre en pause depuis la callback fige l'échéance suivante, car cette échéance a déjà été avancée d'une période. `paused()` n'est vrai que pendant la pause. Un handle libéré ignore `pause()` et `resume()`.

```cpp
auto handle = timer.executeAtEx(std::chrono::milliseconds{100}, [] {
	// toutes les 100 ms tant que cette tâche tourne
});

timer.sleep(std::chrono::milliseconds{250});
handle->pause();
timer.sleep(std::chrono::milliseconds{400}); // cette tâche reste silencieuse
handle->resume();
timer.sleep(std::chrono::milliseconds{100});
```
